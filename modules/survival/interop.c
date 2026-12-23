#include "reload.h"
#include "include/game.h"
#include "include/utils.h"
#include "survival.h"
#include <libdl/dl.h>
#include <libdl/game.h>
#include <libdl/player.h>
#include <libdl/net.h>

const moduleApi_t* loader;

#define MAP_RETURN (0x00598ba0)
#define ITEM_STRIDE (0xc8)

typedef struct survivalScript {
	/* 0x00 */ const char* name;
	/* 0x04 */ u32 version;
	/* 0x08 */ u32 base;
	/* 0x0c */ int size;
	/* 0x10 */ u32 crc;
	/* 0x14 */ u32 entry;
} survivalScript_t;

/* Only trusted NTSC-U Local Play images. No per-map table addresses. */
static const survivalScript_t scripts[] = {
	{"Torval v35", 35, 50, 157608, 0xa1d406a9, 0x086e0198},
	{"Mountain Pass v51", 51, 51, 159048, 0x62d04d57, 0x086e01b1},
	{"Oozla v42", 42, 46, 161312, 0x261ed3f4, 0x086e01b1},
	{"Boldan v15", 15, 46, 189976, 0x7101eb1e, 0x086e019a},
	{"Orxon v52", 52, 48, 144928, 0xdfde2d89, 0x086e01ad},
	{"Veldin v45", 45, 48, 128952, 0x06437c28, 0x086e01ad},
	{"Valix v46", 46, 48, 170184, 0x85be03b9, 0x086e01af},
	{"Kavu Island v12", 12, 53, 168128, 0x45289d92, 0x086e01ad}
};
static int voxIndex;
static u32 claimItem;
static const survivalScript_t* script;

static int acceptMap(const u32* header, int size)
{
	if (loader->context != DL_CONTEXT_LOCAL || size < 32 || header[4] != 0xdeadbeef || header[7])
		return 0;
	for (int i = 0; i < (int)(sizeof(scripts) / sizeof(*scripts)); ++i)
		if (size == scripts[i].size && header[0] == scripts[i].entry)
			return 1;
	return 0;
}

static void loadScript(int fd, u32 version, u32 base);
static const survivalMapApi_t mapService = {acceptMap, loadScript, selectSurvivalRules, &rulesSelected};

int moduleInit(const moduleApi_t* api)
{
	loader = api;
	/* Script hooks live in the level overlay. Reload is menu-only. */
	const moduleReload_t* reload = moduleReloadFind(api);
	if (reload)
		reload->allow(0);
	loadSurvivalConfig();
	loader->publishService(SURVIVAL_MAP_SERVICE, SURVIVAL_API_VERSION, &mapService);
	return 0;
}

static u32 scriptSize;
static int mapTicks;

typedef char checkSpawnLayout[sizeof(mobSpawnParams_t) == 0xac ? 1 : -1];
typedef char checkMobLayout[sizeof(survivalMob_t) == 0x2f0 ? 1 : -1];
typedef char checkStateLayout[sizeof(survivalState_t) == 0x1000 ? 1 : -1];

#define MOBS_PLAY_SOUND_COOLDOWN (10)
#define MOBS_PLAY_SOUND_COOLDOWN_MAX_SOUNDIDS (20)

static u8 mobPlaySoundCooldownTicks[MAX_MOB_SPAWN_PARAMS][MOBS_PLAY_SOUND_COOLDOWN_MAX_SOUNDIDS];

static int onMobyPlayDesiredSound(int sound, int arg, Moby* mob)
{
	if (mob && mob->PUpdate == updateWaveMob && mob->PVar) {
		int idx = ((survivalMob_t*)mob->PVar)->spawnIndex;
		if ((u32)idx < MAX_MOB_SPAWN_PARAMS) {
			u8* ticks = &mobPlaySoundCooldownTicks[idx][(u32)sound % MOBS_PLAY_SOUND_COOLDOWN_MAX_SOUNDIDS];
			if (*ticks)
				return -1;
			*ticks = MOBS_PLAY_SOUND_COOLDOWN;
		}
	}
	return mobyPlaySound(sound, arg, mob);
}

static void mapItemAcquired(int playerId, int item);
static void mapItemConsumed(int playerId, int item);

static void installEnemySoundHooks(void)
{
	clearBytes(mobPlaySoundCooldownTicks, sizeof(mobPlaySoundCooldownTicks));
	if (EE_WORD(0x004f790c) == 0x0c163db4 && EE_WORD(0x004fa800) == 0x08163db4) {
		EE_WORD(0x004f790c) = 0x0c000000 | ((u32)onMobyPlayDesiredSound >> 2);
		EE_WORD(0x004fa800) = 0x08000000 | ((u32)onMobyPlayDesiredSound >> 2);
	}
}

static void tickEnemySounds(void)
{
	for (int i = 0; i < map.defaultSpawnParamsCount; ++i)
		for (int j = 0; j < MOBS_PLAY_SOUND_COOLDOWN_MAX_SOUNDIDS; ++j)
			if (mobPlaySoundCooldownTicks[i][j])
				--mobPlaySoundCooldownTicks[i][j];
}

static int mapClaimableItem(Moby* box, int item, void* def);

/* Forge fills the tables during its first gameplay update. Only accept
 * complete, aligned spans inside the verified linked image. */
int scriptSpan(u32 address, u32 bytes)
{
	return !(address & 3) && address >= MAP_CODE && bytes <= scriptSize &&
	       address - MAP_CODE <= scriptSize - bytes;
}

static u32 scriptCallback(int offset)
{
	u32 address = EE_WORD(MAP_CODE + offset);
	return scriptSpan(address, sizeof(u32)) ? address : 0;
}

static int registerTables(void)
{
	u32 enemies = EE_WORD(MAP_CODE + 0x1c);
	u32 enemyCount = EE_WORD(MAP_CODE + 0x20);
	u32 special = EE_WORD(MAP_CODE + 0x24);
	u32 specialCount = EE_WORD(MAP_CODE + 0x28);
	u32 items = EE_WORD(MAP_CODE + 0x2c);
	u32 itemCount = EE_WORD(MAP_CODE + 0x30);
	if (!enemyCount || enemyCount > MAX_MOB_SPAWN_PARAMS || !itemCount || itemCount > 64 ||
	    !scriptSpan(enemies, enemyCount * sizeof(mobSpawnParams_t)) ||
	    !scriptSpan(items, itemCount * ITEM_STRIDE) ||
	    (specialCount && (specialCount > scriptSize / sizeof(survivalSpecialRoundParam_t) ||
	                      !scriptSpan(special, specialCount * sizeof(survivalSpecialRoundParam_t)))))
		return 0;

	const mobSpawnParams_t* params = (const mobSpawnParams_t*)enemies;
	const survivalSpecialRoundParam_t* rounds = (const survivalSpecialRoundParam_t*)special;
	for (u32 i = 0; i < specialCount; ++i) {
		if (rounds[i].spawnParamCount <= 0 || rounds[i].spawnParamCount > 4)
			return 0;
		for (int j = 0; j < rounds[i].spawnParamCount; ++j)
			if (rounds[i].spawnParamIds[j] >= enemyCount)
				return 0;
	}

	voxIndex = -1;
	for (u32 i = 0; i < enemyCount; ++i) {
		if (!scriptSpan((u32)params[i].callbacks, MOB_CALLBACK_BYTES))
			return 0;
	}
	for (u32 i = 0; i < itemCount; ++i) {
		const char* name = (const char*)(items + i * ITEM_STRIDE);
		if (name[0] == 'V' && name[1] == 'o' && name[2] == 'x' && !name[3])
			voxIndex = i;
	}

	map.defaultSpawnParams = params;
	map.defaultSpawnParamsCount = enemyCount;
	map.specialRoundParams = specialCount ? rounds : 0;
	map.specialRoundParamsCount = specialCount;
	map.items = (const u8*)items;
	map.itemCount = itemCount;
	map.itemStride = ITEM_STRIDE;
	loader->print("survival: %s registered %d enemies, %d special rounds, %d items\n",
	              script->name, enemyCount, specialCount, itemCount);
	return 1;
}

/* These three helpers aren't exported in Forge's interop table. Identify
 * their instruction sequences once, before modifying the verified image. */
static int resolveHelpers(void)
{
	u32 gambits = 0, claimCall = 0, stores = 0, draw = 0;
	for (u32 pc = MAP_CODE; pc <= MAP_CODE + scriptSize - 0x98; pc += 4) {
		const u32* op = (const u32*)pc;
		if (op[0] == 0x3c02000d && op[1] == 0x8c42ffc0 && op[2] == 0x8c420004 &&
		    op[3] == 0x03e00008 && op[4] == 0x90420028 &&
		    op[5] == 0x3c02000d && op[6] == 0x8c42ffc0) {
			if (gambits)
				return 0;
			gambits = pc;
		}
		if ((op[0] >> 26) == 3 && op[1] == 0x0200302d && op[2] == 0x14400007 &&
		    op[3] == 0x26440010 && op[4] == 0x2aa21389 && op[0x94 / 4] == 0x3c014040) {
			if (claimCall)
				return 0;
			claimCall = pc;
		}
		if ((op[0] >> 16) == 0x3c03 && op[1] == 0x00101080 && (op[2] >> 16) == 0x2463 &&
		    op[3] == 0x26100001 && op[4] == 0x00431021 && op[5] == 0x8c420000 &&
		    op[6] == 0x14400008 && op[8] == 0x2e020010) {
			if (stores || pc < MAP_CODE + 0x940)
				return 0;
			stores = (op[0] << 16) + (short)op[2];
			draw = pc - 0x940;
		}
	}
	if (!gambits || !claimCall || !scriptSpan(stores, 16 * sizeof(Moby*)) ||
	    !scriptSpan(draw, 32) || EE_WORD(draw) != 0x27bdffb0 || EE_WORD(draw + 4) != 0xffbf0040)
		return 0;
	claimItem = (EE_WORD(claimCall) & 0x03ffffff) << 2;
	if (!scriptSpan(claimItem, 16) || EE_WORD(claimItem) != 0x27bdfff0 ||
	    EE_WORD(claimItem + 4) != 0x00a0182d)
		return 0;
	map.stores = (Moby**)stores;
	map.storeCount = 16;
	map.drawStore = (void (*)(Moby*))draw;
	/* Compare squared distance against 3 x 3. Bypass online gambit getters. */
	EE_WORD(claimCall) = 0x0c000000 | ((u32)mapClaimableItem >> 2);
	EE_WORD(claimCall + 0x94) = 0x3c014110;
	EE_WORD(gambits) = EE_WORD(gambits + 0x14) = 0x03e00008;
	EE_WORD(gambits + 4) = EE_WORD(gambits + 0x18) = 0x0000102d;
	return 1;
}

static void scriptTick(void)
{
	if (loader->context != DL_CONTEXT_LOCAL || !script || EE_WORD(MAP_CODE) != script->entry)
		return;
	((void (*)(int))MAP_CODE)(1);
	if (!isInGame() || !gameAmIHost() || netGetDmeServerConnection())
		return;
	Player* player = playerGetFromSlot(0);
	/* Map registration completes during its first gameplay updates. */
	if (!map.playerUpdate) {
		if (!scriptCallback(0x84) || !scriptCallback(0xdc) || !scriptCallback(0xd0) ||
		    !scriptCallback(0xec) || !scriptCallback(0xf8) || !registerTables())
			return;
		map.spawnPoints = (int (*)(int**))scriptCallback(0x84);
		map.transitionTime = (int (*)(int))scriptCallback(0xdc);
		map.xpForToken = (u32 (*)(Player*, int))scriptCallback(0xd0);
		map.playerUpdate = (void (*)(Player*))scriptCallback(0xec);
		map.beforeDamage = (int (*)(Player*, Moby*, Moby*, survivalDamage_t*))scriptCallback(0xf8);
		map.canPrestige = (int (*)(Player*, int, int, char**))scriptCallback(0xc0);
		map.prestigeCost = (u32 (*)(Player*, int, int))scriptCallback(0xc4);
	}
	if (testWaves && !map.onMobKilled && scriptCallback(0x7c) && scriptCallback(0x9c)) {
		installCombatHooks();
		installHealthBars();
		installReviveHooks();
		EE_WORD(MAP_CODE + 0x5c) = (u32)playerRevive;
		loader->flushCache(0);
		loader->flushCache(2);
		EE_WORD(MAP_CODE + 0x4c) = (u32)nukeMobs;
		EE_WORD(MAP_CODE + 0x50) = (u32)setDoubleBolts;
		EE_WORD(MAP_CODE + 0x54) = (u32)setDoubleXp;
		EE_WORD(MAP_CODE + 0x58) = (u32)setFreeze;
		EE_WORD(MAP_CODE + 0x6c) = (u32)mapItemAcquired;
		EE_WORD(MAP_CODE + 0x70) = (u32)mapItemConsumed;
		map.getBoltMultiplier = (float (*)(void))scriptCallback(0xa8);
		map.getXpMultiplier = (float (*)(void))scriptCallback(0xac);
		map.getSpawnDistanceMultiplier = (float (*)(void))scriptCallback(0xb4);
		map.getCurrentDifficulty = (float (*)(void))scriptCallback(0xd4);
		map.onMobKilled = (void (*)(Moby*, int, int))scriptCallback(0x7c);
		if (scriptCallback(0xa4))
			state.difficulty = ((float (*)(void))scriptCallback(0xa4))();
	}
	if (testWaves && !map.afterDamage && !EE_WORD(MAP_CODE + 0x40) && scriptCallback(0xfc)) {
		EE_WORD(MAP_CODE + 0x40) = (u32)bubblePush;
		map.afterDamage = (void (*)(Moby*, survivalDamage_t*, float))scriptCallback(0xfc);
	}
	state.activePlayerCount = 0;
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* local = playerGetFromSlot(i);
		if (local && local->PlayerMoby && local->IsLocal)
			++state.activePlayerCount;
	}
	for (int i = 0; i < GAME_MAX_LOCALS; ++i)
		updateSurvivalPlayer(playerGetFromSlot(i));
	if (!player || !player->PlayerMoby || (mapTicks < SURVIVAL_START_DELAY && ++mapTicks < SURVIVAL_START_DELAY))
		return;
	if (!probeEnemy || state.baseComplexity <= 0 || EE_WORD(MAP_CODE + 0x1c) != (u32)map.defaultSpawnParams ||
	    EE_WORD(MAP_CODE + 0x20) != (u32)map.defaultSpawnParamsCount)
		return;

	if (!testWaves) {
		if (mapTicks == SURVIVAL_START_DELAY) {
			++mapTicks;
			spawnProbeZombie(player);
		}
		return;
	}

	if (updateRevives()) {
		for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
			Player* local = playerGetFromSlot(i);
			if (local && local->PlayerMoby && !playerIsDead(local) && local->Health > 0)
				updateWeaponStations(local);
		}
		waveTick(player);
		if (map.mountainPass)
			updateMountainPass();
	}
	/* Advance pad history even while reviving or in a menu. */
	dlPostUpdate();
}

/* Let the map decide whether to store or immediately consume a reward.
 * The map has already incremented the item count before calling us. */
static void mapItemAcquired(int playerId, int item)
{
	if (item < 0 || item >= map.itemCount || (u32)playerId >= GAME_MAX_PLAYERS)
		return;
	Player* player = playerGetFromIndex(playerId);
	if (player && player->IsLocal) {
		loader->print("survival: acquired %s\n", map.items + item * map.itemStride);
		if (scriptCallback(0xe4))
			((void (*)(Player*, int))scriptCallback(0xe4))(player, item);
	}
}

static void mapItemConsumed(int playerId, int item)
{
	if (item < 0 || item >= map.itemCount || (u32)playerId >= GAME_MAX_PLAYERS)
		return;
	Player* player = playerGetFromIndex(playerId);
	if (player && player->IsLocal) {
		if (scriptCallback(0xe8))
			((void (*)(Player*, int))scriptCallback(0xe8))(player, item);
		loader->print("survival: consumed %s\n", map.items + item * map.itemStride);
	}
}

/* The map awards Vox on timeout without a claim prompt. */
static int mapClaimableItem(Moby* box, int item, void* def)
{
	if (item == voxIndex) // Vox head
		return 0;
	return ((int (*)(Moby*, int, void*))claimItem)(box, item, def);
}

/* Verify the exact linked image before installing map callbacks. */
static void loadScript(int fd, u32 version, u32 base)
{
	const survivalScript_t* candidate = 0;
	for (int i = 0; i < (int)(sizeof(scripts) / sizeof(*scripts)); ++i)
		if (scripts[i].version == version && scripts[i].base == base)
			candidate = &scripts[i];
	int mountain = base == 51;
	if (!candidate || (base == 50 && !probeTorval) || netGetDmeServerConnection())
		return;
	int size = candidate->size;
	if ((EE_WORD(MAP_RETURN) != 0x03e00008 && EE_WORD(MAP_RETURN) != 0x087bc000) || EE_WORD(MAP_RETURN + 4) != 0x27bd0030 ||
	    EE_WORD(0x000cffc0) || EE_WORD(0x000cffc4))
		return;
	u8* code = (u8*)MAP_CODE;
	int done = 0;
	while (done < size) {
		int n = loader->read(fd, code + done, size - done);
		if (n <= 0 || n > size - done)
			return;
		done += n;
	}
	u8 tail;
	if (loader->read(fd, &tail, 1) != 0)
		return;
	u32 crc = ~0;
	for (int i = 0; i < size; ++i) {
		crc ^= code[i];
		for (int j = 0; j < 8; ++j)
			crc = (crc >> 1) ^ ((0 - (crc & 1)) & 0xedb88320);
	}
	if (~crc != candidate->crc || EE_WORD(MAP_CODE) != candidate->entry)
		return;
	script = candidate;
	scriptSize = size;
	clearBytes(&map, sizeof(map));
	map.mountainPass = mountain;
	voxIndex = -1;
	if (!resolveHelpers()) {
		loader->print("survival: unresolved script helpers for %s\n", script->name);
		script = 0;
		return;
	}
	clearBytes(&state, sizeof(state));
	resetWaves();
	installEnemySoundHooks();
	mapTicks = 0;
	state.difficulty = 1;
	EE_WORD(MAP_CODE + 0x18) = (u32)&state;
	loader->flushCache(0);
	loader->flushCache(2);
	((void (*)(int))MAP_CODE)(0);
	if (mountain) {
		resetMountainPass();
		EE_WORD(MAP_CODE + 0x48) = (u32)spawnWaveMinion;
	}
	if (!EE_WORD(MAP_CODE + 0x38))
		EE_WORD(MAP_CODE + 0x38) = (u32)mapUpgradePlayerWeaponHandler;
	/* Without this callback the map sends both messages to uiShowPopup. */
	if (!EE_WORD(MAP_CODE + 0x3c))
		EE_WORD(MAP_CODE + 0x3c) = (u32)pushSnack;
	bubbleInit();
	resetWeaponStations();
	EE_WORD(MAP_RETURN) = 0x08000000 | ((u32)scriptTick >> 2);
	loader->flushCache(0);
	loader->flushCache(2);
	loader->print("survival: %s initialized\n", script->name);
}

void moduleUpdate(void)
{
	int activeMap = loader->context == DL_CONTEXT_LOCAL && isInGame() &&
	                EE_WORD(MAP_RETURN) == (0x08000000 | ((u32)scriptTick >> 2)) &&
	                EE_WORD(MAP_CODE + 0x18) == (u32)&state;
	/* The v51 WAD retains an obsolete embedded update. Never run it. */
	if (!activeMap && loader->context == DL_CONTEXT_LOCAL && EE_WORD(MAP_RETURN) == 0x087bc000 &&
	    EE_WORD(MAP_RETURN + 4) == 0x27bd0030 && EE_WORD(0x01ef0010) == 0xdeadbeef) {
		EE_WORD(MAP_RETURN) = 0x03e00008;
		loader->flushCache(0);
		loader->flushCache(2);
	}
	if (activeMap)
		tickEnemySounds();
	updateMineHook(activeMap);
	if (activeMap && EE_WORD(0x00541850) == 0x27bdffc0)
		installVendorHooks();
	if (rulesSelected && loader->context == DL_CONTEXT_LOCAL) {
		if (testWaves && activeMap)
			prepareSurvivalHud();
		installHealthBoxHooks();
	}
	updateSurvivalResults(activeMap);
	drawSurvivalHud(activeMap);
	updateSpawnProbe();
}
