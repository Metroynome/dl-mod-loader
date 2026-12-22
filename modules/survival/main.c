#include "game.h"
#include "survival.h"
#include <libdl/dl.h>
#include <libdl/game.h>
#include <libdl/player.h>
#include <libdl/guber.h>
#include <libdl/net.h>
#include <libdl/spawnpoint.h>
#include <libdl/graphics.h>
#include <libdl/stdio.h>
#include <libdl/radar.h>
#include <libdl/team.h>
#include <libdl/time.h>
#include <libdl/math3d.h>
#include <libdl/random.h>
#include <libdl/hud.h>
#include <libdl/pad.h>

#define START_DELAY (180)
#define EVENT_TIMEOUT (120)

const moduleApi_t* loader;
static int probeEnabled, probeMaps, probeEnemy, probeTorval;
int infiniteBolts, infiniteDreadTokens;
int shopAlwaysOpen, prestigeAlwaysOpen;
int testWaves, debugBrightness, infiniteHealth, infiniteAmmo;
static int ticks;
static u32 packId;
static VECTOR spawn;

#define MAP_CODE (0x01b80000)
#define MAP_RETURN (0x00598ba0)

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
static int zombieIndex, voxIndex;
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
	moduleConfigField_t fields[] = {
		{"probeSpawn", &probeEnabled, 0, 1},
		{"probeMaps", &probeMaps, 0, 1},
		{"probeEnemy", &probeEnemy, 0, 1},
		{"probeTorval", &probeTorval, 0, 1},
		{"testWaves", &testWaves, 0, 1},
		{"shopAlwaysOpen", &shopAlwaysOpen, 0, 1},
		{"prestigeAlwaysOpen", &prestigeAlwaysOpen, 0, 1},
		{"debugBrightness", &debugBrightness, 0, 32},
		{"infiniteHealth", &infiniteHealth, 0, 1},
		{"infiniteAmmo", &infiniteAmmo, 0, 1},
		{"infiniteBolts", &infiniteBolts, 0, 1},
		{"infiniteDreadTokens", &infiniteDreadTokens, 0, 1}
	};
	loader = api;
	loader->loadConfig("survival", fields, sizeof(fields) / sizeof(fields[0]));
	if (probeMaps)
		loader->publishService(SURVIVAL_MAP_SERVICE, SURVIVAL_API_VERSION, &mapService);
	return 0;
}

/* Use a retail weapon pack to test native spawn dispatch without a custom map. */
static void probeSpawn(Player* player)
{
	GuberEvent* event = 0;
	VECTOR velocity = {0, 0, -1, 0};
	int mask = 4;
	int zero = 0;
	int host = gameAmIHost();
	int loaded = mobyClassIsLoaded(MOBY_ID_WEAPON_PACK);
	loader->print("survival: local host=%d pack=%d\n", host, loaded);
	if (!host || !loaded)
		return;

	for (int i = 0; i < 3; ++i)
		spawn[i] = player->PlayerPosition[i];
	spawn[0] += 3;
	spawn[2] += 1;
	int uid = guberMobyCreateSpawned(MOBY_ID_WEAPON_PACK, 0x40, &event, &player->Guber);
	if (!event || uid == -1) {
		loader->print("survival: no spawn event\n");
		return;
	}
	guberEventWrite(event, spawn, 12);
	guberEventWrite(event, velocity, 12);
	guberEventWrite(event, &mask, 4);
	guberEventWrite(event, &zero, 4);
	// The event targets the spawn manager. The return value identifies the new object.
	packId = (u32)uid;
	loader->print("survival: queued pack uid=%08x\n", packId);
}

static u32 scriptSize;
static int mapTicks;

static void clearBytes(void* dest, int size)
{
	u8* p = dest;
	while (size--)
		*p++ = 0;
}

Moby* spawnWaveMob(Player* player, const float* point, int idx);
void updateWaveMob(Moby* mob);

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

/* Both verified scripts register the same interop slots at startup. */
static u32 scriptCallback(int offset)
{
	u32 address = EE_WORD(MAP_CODE + offset);
	return (address & 3) || address < MAP_CODE || address >= MAP_CODE + scriptSize ? 0 : address;
}

static int mapClaimableItem(Moby* box, int item, void* def);

/* Forge fills the tables during its first gameplay update. Only accept
 * complete, aligned spans inside the verified linked image. */
static int scriptSpan(u32 address, u32 bytes)
{
	return !(address & 3) && address >= MAP_CODE && bytes <= scriptSize &&
	       address - MAP_CODE <= scriptSize - bytes;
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
	    !scriptSpan(items, itemCount * 0xc8) ||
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

	zombieIndex = -1;
	voxIndex = -1;
	for (u32 i = 0; i < enemyCount; ++i) {
		if (!scriptSpan((u32)params[i].callbacks, 88))
			return 0;
		if (params[i].oclass == MOBY_ID_ROBOT_ZOMBIE && !params[i].specialRoundOnly &&
		    (zombieIndex < 0 || params[i].minRound < params[zombieIndex].minRound))
			zombieIndex = i;
	}
	for (u32 i = 0; i < itemCount; ++i) {
		const char* name = (const char*)(items + i * 0xc8);
		if (name[0] == 'V' && name[1] == 'o' && name[2] == 'x' && !name[3])
			voxIndex = i;
	}

	map.defaultSpawnParams = params;
	map.defaultSpawnParamsCount = enemyCount;
	map.specialRoundParams = specialCount ? rounds : 0;
	map.specialRoundParamsCount = specialCount;
	map.items = (const u8*)items;
	map.itemCount = itemCount;
	map.itemStride = 0xc8;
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
	if (!player || !player->PlayerMoby || (mapTicks < START_DELAY && ++mapTicks < START_DELAY))
		return;
	if (probeEnemy && state.baseComplexity > 0 &&
	    EE_WORD(MAP_CODE + 0x1c) == (u32)map.defaultSpawnParams && EE_WORD(MAP_CODE + 0x20) == (u32)map.defaultSpawnParamsCount) {
		if (testWaves) {
			if (!updateRevives()) {
				dlPostUpdate();
				return;
			}
			for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
				Player* local = playerGetFromSlot(i);
				if (local && local->PlayerMoby && !playerIsDead(local) && local->Health > 0)
					updateWeaponStations(local);
			}
			waveTick(player);
			if (map.mountainPass)
				updateMountainPass();
			/* This module owns its libdl pad history. Sample after reading edges,
			 * including cooldown and menu frames, so holds never retrigger. */
			dlPostUpdate();
		} else if (mapTicks == START_DELAY) {
			++mapTicks;
			spawnWaveMob(player, 0, zombieIndex);
		}
	}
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
	voxIndex = zombieIndex = -1;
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
	map.spawn = spawnWaveMob;
	map.updateMob = updateWaveMob;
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

void updateMobDrawOrder(void)
{
	int budget = 7500 - state.baseComplexity - 500 * state.activePlayerCount;
	if (budget < 1000)
		budget = 1000;
	for (int i = 0; i < state.totalAlive; ++i) {
		Moby* mob = state.allMobsSorted[i];
		survivalMob_t* vars = mob->PVar;
		mobFlags(vars)->order = i;
		int cost = map.defaultSpawnParams[vars->spawnIndex].renderCost;
		if (state.activePlayerCount > 1)
			cost *= 2;
		budget -= vars->closestDist < 25 ? cost * 2 : cost;
		mob->DrawDist = budget < 0 && i > 0 ? 0 : 128;
	}
}

static void drawMobSprite(Moby* mob)
{
	if (!mob || mobyIsDestroyed(mob) || mob->PUpdate != updateWaveMob || !mob->PVar)
		return;
	survivalMob_t* vars = mob->PVar;
	((void (*)(Moby*))vars->callbacks[2])(mob);
}

void destroyWaveMob(Moby* mob, int killerId, int weaponId)
{
	survivalMob_t* vars = mob->PVar;
	if (!vars || mobFlags(vars)->destroyed)
		return;
	mobFlags(vars)->destroyed = 1;
	removeWaveMob(mob);
	((void (*)(Moby*, int, int))mobCallback(vars, 7))(mob, killerId, weaponId);
	if (testWaves && vars->health <= 0 && (u32)killerId < GAME_MAX_PLAYERS) {
		Player* killer = playerGetFromIndex(killerId);
		if (killer && killer->IsLocal) {
			creditKill(killer, weaponId, vars->config.bolts, vars->config.xp);
			if (map.onMobKilled && !roundDisablesDrops())
				map.onMobKilled(mob, killerId, weaponId);
		}
	}
	mobyDestroy(mob);
}

/* Local Play uses the map's per-class behavior table without a DME owner. */
void updateWaveMob(Moby* mob)
{
	survivalMob_t* vars = mob->PVar;
	if (!vars || loader->context != DL_CONTEXT_LOCAL || !isInGame() ||
	    EE_WORD(MAP_CODE + 0x18) != (u32)&state ||
	    (u32)vars->spawnIndex >= (u32)map.defaultSpawnParamsCount)
		return;
	const mobSpawnParams_t* params = &map.defaultSpawnParams[vars->spawnIndex];
	if (vars->callbacks != params->callbacks || mob->OClass != params->oclass)
		return;
	markRadar(mob, params->blipType, TEAM_RED);
	if (vars->flashData.type)
		mobyUpdateFlash(mob, 0);
	if (vars->health > 0 && !mobFlags(vars)->destroy)
		mobHandleDamage(mob, vars);
	else
		mob->CollDamage = -1;
	if (!mob->DrawDist)
		gfxRegisterDrawFunction((void**)0x0022251c, (gfxDrawFuncDef*)drawMobSprite, mob);
	if (mobsFrozen() && vars->health > 0 && vars->config.attribute != 1)
		return;
	if (vars->checkDelay)
		--vars->checkDelay;
	if (vars->actionDelay)
		--vars->actionDelay;
	if (vars->actionCooldown)
		--vars->actionCooldown;
	if (vars->scoutCooldown)
		--vars->scoutCooldown;
	if (vars->flinchCooldown)
		--vars->flinchCooldown;
	if (vars->attackCooldown)
		--vars->attackCooldown;
	/* Torval's pre-update handles hit immunity. Its frozen branch also
	 * advances the path timers, so only tick those it left unchanged. */
	u8 previous[4];
	for (int i = 0; i < 4; ++i)
		previous[i] = vars->pathTimers[i];
	((void (*)(Moby*))mobCallback(vars, 0))(mob);
	for (int i = 0; i < 4; ++i) {
		if (previous[i] && previous[i] == vars->pathTimers[i])
			--vars->pathTimers[i];
	}
	((void (*)(Moby*))mobCallback(vars, 16))(mob);
	((void (*)(Moby*))mobCallback(vars, 3))(mob);
	if (vars->health > 0 && vars->nextAction >= 0 && !vars->actionDelay) {
		mobFlags(vars)->lastStateId = mobFlags(vars)->stateId++;
		vars->lastAction = vars->action;
		((void (*)(Moby*, int))mobCallback(vars, 15))(mob, vars->nextAction);
		vars->nextAction = -1;
	}
	if (vars->health > 0 && !vars->checkDelay) {
		int delay = 0;
		int next = ((int (*)(Moby*, int*))mobCallback(vars, 14))(mob, &delay);
		if (next >= 0 && next != vars->nextAction && next != vars->action) {
			float factor = state.round <= 50 ? 1 : state.round >= 100 ? .25f : 1 - .015f * (state.round - 50);
			vars->nextAction = next;
			vars->actionDelay = delay * factor;
		}
		if (!vars->scoutCooldown) {
			vars->target = ((Moby* (*)(Moby*))mobCallback(vars, 13))(mob);
			mobFlags(vars)->noTargetCounter = vars->target ? 0 : mobFlags(vars)->noTargetCounter + 1;
			vars->scoutCooldown = 60;
		}
		vars->checkDelay = 2;
	}
	if (vars->target && mobyIsDestroyed(vars->target))
		vars->target = 0;
	if (vars->target)
		for (int i = 0; i < 3; ++i)
			vars->targetPosition[i] = vars->target->Position[i];
	((void (*)(Moby*))mobCallback(vars, 1))(mob);
	if (vars->health <= 0) {
		/* Let the class finish its death animation before paying out. */
		if (mobFlags(vars)->destroy || ++vars->deathTicks >= 5 * SURVIVAL_TPS)
			destroyWaveMob(mob, vars->killerId, damageWeapon(vars->lastHitByClass));
		return;
	}
	if (mobFlags(vars)->destroy) {
		destroyWaveMob(mob, -1, -1);
		return;
	}
	vars->ungroundedTicks = vars->grounded ? 0 : vars->ungroundedTicks + 1;
	if (testWaves && (mobFlags(vars)->respawn || mob->Position[2] < gameGetDeathHeight() ||
	    vars->ungroundedTicks > 15 * SURVIVAL_TPS || vars->stuckCounter > 5 ||
	    (mobFlags(vars)->noTargetCounter > 5 && !rand(state.totalAlive + 1)))) {
		if (mobCallback(vars, 11) && !((int (*)(Moby*))mobCallback(vars, 11))(mob))
			return;
		Moby* replacement = respawnWaveMob(mob, vars->spawnIndex);
		if (replacement) {
			survivalMob_t* fresh = replacement->PVar;
			fresh->config = vars->config;
			fresh->health = vars->health;
			fresh->targetVars->hitPoints = fresh->health;
			destroyWaveMob(mob, -1, -1);
		}
	}
}

Moby* spawnWaveMob(Player* player, const float* point, int idx)
{
	if ((u32)idx >= (u32)map.defaultSpawnParamsCount)
		return 0;
	const mobSpawnParams_t* params = &map.defaultSpawnParams[idx];
	int oclass = params->oclass;
	if (!mobyClassIsLoaded(oclass))
		return 0;
	int extra;
	{
		u32* table = params->callbacks;
		if ((u32)table < MAP_CODE || (u32)table > MAP_CODE + scriptSize - 88)
			return 0;
		for (int i = 0; i <= 16; ++i) {
			if (i == 11 || i == 12)
				continue;
			if ((table[i] & 3) || table[i] < MAP_CODE || table[i] >= MAP_CODE + scriptSize)
				return 0;
		}
		extra = ((int (*)(int))table[4])(idx);
		if ((u32)extra > 0x400)
			return 0;
	}
	Moby* mob = mobySpawn(oclass, sizeof(survivalMob_t) + extra);
	if (!mob)
		return 0;
	survivalMob_t* vars = (survivalMob_t*)mob->PVar;
	if (!vars) {
		mobyDestroy(mob);
		return 0;
	}
	clearBytes(vars, sizeof(*vars) + extra);
	vars->spawnIndex = idx;
	mob->PUpdate = 0;
	mob->ModeBits |= 0x1030;
	mob->Opacity = 0x80;
	mob->UpdateDist = -1;
	mob->DrawDist = 128;
	for (int i = 0; i < 3; ++i)
		mob->Position[i] = player->PlayerPosition[i];
	for (int i = 0; i < 2; ++i)
		mob->Position[i] += player->CameraDir[i] * 5;
	/* Camera direction can still be zero during the opening panorama. */
	if (player->CameraDir[0] * player->CameraDir[0] +
	    player->CameraDir[1] * player->CameraDir[1] < 0.25f)
		mob->Position[0] = player->PlayerPosition[0] + 5;
	if (point) {
		for (int i = 0; i < 3; ++i)
			mob->Position[i] = point[i];
		mob->Position[2] += 1;
	}
	mobySetAnimCache(mob, (void*)0x0036f980, 0);
	mob->ModeBits &= ~0x100;
	{
		vars->extra = vars + 1;
		vars->callbacks = params->callbacks;
		populateSpawnArgsFromConfig(&vars->config, &params->config);
		vars->health = vars->config.health;
		mob->Bangles = vars->config.bangles;
		vars->targetVars = &vars->targetData;
		vars->flashVars = &vars->flashData;
		vars->reactVars = vars->reaction;
		*(float*)&vars->reaction[0x0c] = 1;
		*(float*)&vars->reaction[0x3c] = 1;
		vars->killerId = -1;
		vars->targetVars->hitPoints = vars->health;
		vars->targetVars->team = 10;
		vars->targetVars->targetHeight = 1;
		mob->CollDamage = -1;
		mob->CollActive = 0;
		vars->pathNodes[0] = vars->pathNodes[1] = 0xff;
		mobFlags(vars)->order = -1;
		mobFlags(vars)->random = mobFlags(vars)->dynamicRandom = rand(256);
		vars->nextAction = -1;
		if (vars->config.attribute == 6 || (map.mountainPass && idx == 5))
			state.bossMoby = mob;
		for (int i = 0; i < 3; ++i)
			vars->lastPosition[i] = vars->nextPosition[i] = mob->Position[i];
		mob->PUpdate = updateWaveMob;
		((void (*)(Moby*, VECTOR, float, int, char, void*))mobCallback(vars, 6))(mob, mob->Position, 0, -1, 0, 0);
	}
	mobyAnimTransition(mob, 1, 0, 0);
	return mob;
}

void moduleUpdate(void)
{
	int activeMap = (probeTorval || probeMaps) && loader->context == DL_CONTEXT_LOCAL && isInGame() &&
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

	if (!probeEnabled || loader->context != DL_CONTEXT_LOCAL || !isInGame()) {
		ticks = 0;
		packId = 0;
		return;
	}
	if (ticks >= START_DELAY + EVENT_TIMEOUT || netGetDmeServerConnection())
		return;

	Player* player = playerGetFromSlot(0);
	if (!player || !player->PlayerMoby)
		return;

	++ticks;
	if (ticks == START_DELAY) {
		probeSpawn(player);
	} else if (ticks > START_DELAY && packId) {
		GuberMoby* object = (GuberMoby*)guberGetObjectByUID(packId);
		Moby* pack = object ? object->Moby : 0;
		if (pack && pack->OClass == MOBY_ID_WEAPON_PACK &&
			pack->Position[0] == spawn[0] && pack->Position[1] == spawn[1]) {
			loader->print("survival: pack received spawn position after %d updates\n", ticks - START_DELAY);
			packId = 0;
		} else if (ticks == START_DELAY + EVENT_TIMEOUT) {
			loader->print("survival: spawn timed out uid=%08x\n", packId);
		}
	}
}
