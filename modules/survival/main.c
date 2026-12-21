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
#include <libdl/hud.h>
#include <libdl/pad.h>

#define START_DELAY (180)
#define EVENT_TIMEOUT (120)

const moduleApi_t* loader;
static int probeEnabled, probeMaps, probeEnemy, probeTorval;
int infiniteBolts, infiniteDreadTokens;
int shopAlwaysOpen;
int testWaves, debugBrightness, infiniteHealth, infiniteAmmo;
static int ticks;
static u32 packId;
static VECTOR spawn;

/* Inspect the linked map image only. Never jump into uninitialized map code. */
static int acceptMap(const u32* header, int size)
{
	const u32 base = 0x01b80000;
	u32 entry = (header[0] & 0x03ffffff) << 2;
	u32 config = header[7];
	/* Torval Ruins v35 fills the configuration at runtime. */
	int torval = size == 157608 && entry == 0x01b80660 && !config;
	return loader->context == DL_CONTEXT_LOCAL && size >= 32 && (size <= 0x20000 || torval) &&
	       !(size & 3) && (header[0] >> 26) == 2 && header[4] == 0xdeadbeef &&
	       entry >= base + 32 && entry < base + size &&
	       (torval || (!(config & 3) && config >= base + 32 && config < base + size));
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

/* Mountain Pass v19 embeds the older Survival ABI in the WAD. */
#define MPASS_STATE EE_WORD(0x01ef0018)
#define NORMAL_ZOMBIE_INDEX (5)

typedef struct probeZombie {
	/* 0x000 */ struct TargetVars* targetVars;
	/* 0x004 */ u8 vars[0x48];
	/* 0x04c */ void* extra;
	/* 0x050 */ u8 data[0x120];
	/* 0x170 */ u8 config[0x44];
	/* 0x1b4 */ u8 knockback[12];
	/* 0x1c0 */ VECTOR lastPosition;
	/* 0x1d0 */ VECTOR nextPosition;
	/* 0x1e0 */ u8 movement[0x77];
	/* 0x257 */ u8 pathTimers[4];
	/* 0x25b */ u8 pathData[0x15];
	/* 0x270 */ int spawnIndex;
	/* 0x274 */ u8 flags[12];
	/* 0x280 */ VECTOR targetPosition;
	/* 0x290 */ int action;
	/* 0x294 */ int nextAction;
	/* 0x298 */ int lastAction;
	/* 0x29c */ float health;
	/* 0x2a0 */ float closestDist;
	/* 0x2a4 */ float lastSpeed;
	/* 0x2a8 */ Moby* target;
	/* 0x2ac */ u8 timers[0x0c];
	/* 0x2b8 */ u16 attackCooldown;
	/* 0x2ba */ u8 cooldowns[0x0c];
	/* 0x2c6 */ u16 actionTicks;
	/* 0x2c8 */ u8 hitTimers[6];
	/* 0x2ce */ u8 ids[5];
	/* 0x2d3 */ u8 animationLooped;
	/* 0x2d4 */ u8 flags2[12];
	/* 0x2e0 */ u32* callbacks;
	/* 0x2e4 */ u8 reserved[12];
} probeZombie_t;

static int mapTicks;

static void clearBytes(void* dest, int size)
{
	u8* p = dest;
	while (size--)
		*p++ = 0;
}

#define TORVAL_CODE (0x01b80000)
#define TORVAL_SIZE (157608)
#define MAP_RETURN (0x00598ba0)

static Moby* spawnZombie(Player* player, int torval, const float* point);

static void updateTorvalZombie(Moby* mob);

static Moby* spawnTorval(Player* player, const float* point)
{
	return spawnZombie(player, 1, point);
}

static void torvalTick(void)
{
	if (loader->context != DL_CONTEXT_LOCAL || EE_WORD(TORVAL_CODE) != 0x086e0198)
		return;
	((void (*)(int))TORVAL_CODE)(1);
	if (!isInGame() || !gameAmIHost() || netGetDmeServerConnection())
		return;
	Player* player = playerGetFromSlot(0);
	updateSurvivalPlayer(player);
	if (!player || !player->PlayerMoby || (mapTicks < START_DELAY && ++mapTicks < START_DELAY))
		return;
	if (probeEnemy && state.baseComplexity == 5000 && EE_WORD(0x01b8001c) == 0x01ba1f58 &&
	    EE_WORD(0x01b80020) == 7 && EE_WORD(0x01ba22b4) == 0x01ba6520 &&
	    EE_WORD(0x01ba22c0) == MOBY_ID_ROBOT_ZOMBIE && EE_WORD(0x01ba6538) == 0x01b9176c)
	{
		if (testWaves)
			waveTick(player);
		else if (mapTicks == START_DELAY) {
			++mapTicks;
			spawnZombie(player, 1, 0);
		}
	}
}

/* Match the exact linked Torval v35 image before calling either entry. */
static void loadScript(int fd, u32 version, u32 base)
{
	if (!probeTorval || version != 35 || base != 50 || netGetDmeServerConnection() ||
	    EE_WORD(MAP_RETURN) != 0x03e00008 || EE_WORD(MAP_RETURN + 4) != 0x27bd0030 ||
	    EE_WORD(0x000cffc0) || EE_WORD(0x000cffc4))
		return;
	u8* code = (u8*)TORVAL_CODE;
	int done = 0;
	while (done < TORVAL_SIZE) {
		int n = loader->read(fd, code + done, TORVAL_SIZE - done);
		if (n <= 0 || n > TORVAL_SIZE - done)
			return;
		done += n;
	}
	u8 tail;
	if (loader->read(fd, &tail, 1) != 0)
		return;
	u32 crc = ~0;
	for (int i = 0; i < TORVAL_SIZE; ++i) {
		crc ^= code[i];
		for (int j = 0; j < 8; ++j)
			crc = (crc >> 1) ^ ((0 - (crc & 1)) & 0xedb88320);
	}
	if (~crc != 0xa1d406a9)
		return;
	/* No Horizon game settings in Local Play. Both gambit getters
	 * dereference the online config unconditionally. Return ID 0 / NULL. */
	EE_WORD(0x01b897f4) = 0x03e00008;
	EE_WORD(0x01b897f8) = 0x0000102d;
	EE_WORD(0x01b89808) = 0x03e00008;
	EE_WORD(0x01b8980c) = 0x0000102d;
	clearBytes(&state, sizeof(state));
	resetWaves();
	mapTicks = 0;
	map.spawnPoints = (int (*)(int**))0x01b88de8;
	map.transitionTime = (int (*)(int))0x01b891fc;
	map.xpForToken = (u32 (*)(Player*, int))0x01b88ff8;
	map.playerUpdate = (void (*)(Player*))0x01b892b8;
	map.beforeDamage = (int (*)(Player*, Moby*, Moby*, survivalDamage_t*))0x01b89490;
	map.items = (const u8*)0x01ba2a28;
	map.itemCount = 38;
	map.itemStride = 0xc8;
	map.spawn = spawnTorval;
	map.updateMob = updateTorvalZombie;
	map.stores = (Moby**)0x01ba6008;
	map.storeCount = 16;
	map.drawStore = (void (*)(Moby*))0x01b8be58;
	EE_WORD(TORVAL_CODE + 0x18) = (u32)&state;
	loader->flushCache(0);
	loader->flushCache(2);
	((void (*)(int))TORVAL_CODE)(0);
	if (!EE_WORD(TORVAL_CODE + 0x38))
		EE_WORD(TORVAL_CODE + 0x38) = (u32)upgradePlayerWeapon;
	/* Without this callback the map sends both messages to uiShowPopup. */
	if (!EE_WORD(TORVAL_CODE + 0x3c))
		EE_WORD(TORVAL_CODE + 0x3c) = (u32)pushSnack;
	EE_WORD(MAP_RETURN) = 0x08000000 | ((u32)torvalTick >> 2);
	loader->flushCache(0);
	loader->flushCache(2);
	loader->print("survival: Torval v35 initialized\n");
}

/* Torval v35 supplies target selection, walk animation, pathing and physics.
 * The local game owns damage and state transitions. */
static void updateTorvalZombie(Moby* mob)
{
	probeZombie_t* vars = mob->PVar;
	if (!vars || loader->context != DL_CONTEXT_LOCAL || !isInGame() ||
	    EE_WORD(TORVAL_CODE + 0x18) != (u32)&state || (u32)vars->callbacks != 0x01ba6520)
		return;
	/* Torval v35 stores a signed radar type after SpecialRoundOnly. */
	if ((u32)vars->spawnIndex < 7)
		markRadar(mob, *(signed char*)(0x01ba2001 + vars->spawnIndex * 0xac), TEAM_RED);
	u32* callbacks = vars->callbacks;
	if (mob->CollDamage >= 0) {
		MobyColDamage* hit = mobyGetDamage(mob, 0x80481c40, 0);
		mob->CollDamage = -1;
		if (hit && hit->Damager && hit->Damager != mob && hit->DamageHp > 0) {
			vars->health -= survivalDamage(mob, hit);
			vars->targetVars->hitPoints = vars->health;
			loader->print("survival: zombie hp=%d\n", (int)vars->health);
			if (vars->health <= 0) {
				if (testWaves)
					creditKill(*(int*)vars->config, *(u16*)&vars->config[0x36]);
				mobyDestroy(mob);
				return;
			}
		}
	}
	if (vars->attackCooldown)
		--vars->attackCooldown;
	/* Torval's pre-update handles hit immunity. Its frozen branch also
	 * advances the path timers, so only tick those it left unchanged. */
	u8 previous[4];
	for (int i = 0; i < 4; ++i)
		previous[i] = vars->pathTimers[i];
	((void (*)(Moby*))callbacks[0])(mob);
	for (int i = 0; i < 4; ++i) {
		if (previous[i] && previous[i] == vars->pathTimers[i])
			--vars->pathTimers[i];
	}
	Moby* target = ((Moby* (*)(Moby*))callbacks[13])(mob);
	vars->target = target;
	int action = 1;
	if (target) {
		float dx = target->Position[0] - mob->Position[0];
		float dy = target->Position[1] - mob->Position[1];
		for (int i = 0; i < 3; ++i)
			vars->targetPosition[i] = target->Position[i];
		float dz = target->Position[2] - mob->Position[2];
		float radius = *(float*)&vars->config[0x28];
		if (dx * dx + dy * dy + dz * dz > radius * radius)
			action = 3;
		else if (!vars->attackCooldown)
			action = 8;
	}
	if (vars->action == 8 && !vars->animationLooped && vars->actionTicks < 120)
		action = 8;
	if (vars->action != action) {
		vars->lastAction = vars->action;
		((void (*)(Moby*, int))callbacks[15])(mob, action);
	}
	((void (*)(Moby*))callbacks[16])(mob);
	((void (*)(Moby*))callbacks[3])(mob);
}

static Moby* spawnZombie(Player* player, int torval, const float* point)
{
	if (!mobyClassIsLoaded(MOBY_ID_ROBOT_ZOMBIE))
		return 0;
	Moby* mob = mobySpawn(MOBY_ID_ROBOT_ZOMBIE, sizeof(probeZombie_t) + (torval ? 0x1c : 0));
	if (!mob)
		return 0;
	probeZombie_t* vars = (probeZombie_t*)mob->PVar;
	if (!vars) {
		mobyDestroy(mob);
		return 0;
	}
	clearBytes(vars, sizeof(*vars));
	vars->spawnIndex = NORMAL_ZOMBIE_INDEX;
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
	if (torval && player->CameraDir[0] * player->CameraDir[0] +
	    player->CameraDir[1] * player->CameraDir[1] < 0.25f)
		mob->Position[0] = player->PlayerPosition[0] + 5;
	if (point) {
		for (int i = 0; i < 3; ++i)
			mob->Position[i] = point[i];
		mob->Position[2] += 1;
	}
	mobySetAnimCache(mob, (void*)0x0036f980, 0);
	mob->ModeBits &= ~0x100;
	if (torval) {
		/* v35 stores the class vtable in its spawn parameters. */
		state.movementScale = 1;
		vars->extra = vars + 1;
		vars->callbacks = (u32*)0x01ba6520;
		for (u32 i = 0; i < sizeof(vars->config); ++i)
			vars->config[i] = ((u8*)0x01ba231c)[i];
		vars->health = *(float*)0x01ba2338;
		vars->targetVars = (struct TargetVars*)vars->data;
		vars->targetVars->hitPoints = vars->health;
		vars->targetVars->team = 10;
		mob->CollDamage = -1;
		mob->CollActive = 0;
		vars->nextAction = -1;
		for (int i = 0; i < 3; ++i)
			vars->lastPosition[i] = vars->nextPosition[i] = mob->Position[i];
		mob->PUpdate = updateTorvalZombie;
		((void (*)(Moby*))EE_WORD(0x01ba6538))(mob);
	} else {
		/* Map OnMobSpawned installs the class vtable. */
		((void (*)(Moby*))EE_WORD(0x01ef005c))(mob);
		if ((u32)vars->callbacks != 0x01f0a7e8 || vars->callbacks[4] != 0x01ef87e4) {
			mobyDestroy(mob);
			return 0;
		}
		((void (*)(Moby*, VECTOR, float, int, char, void*))vars->callbacks[4])(mob, mob->Position, 0, -1, 0, 0);
	}
	mobyAnimTransition(mob, 1, 0, 0);
	loader->print("survival: zombie %08x class=%x anim=%d\n", (u32)mob, mob->OClass, mob->AnimSeqId);
	return mob;
}

static void updateLegacyMap(void)
{
	volatile u32* tail = (volatile u32*)0x00598ba0;
	if (tail[0] != 0x087bc000 || tail[1] != 0x27bd0030 ||
	    EE_WORD(0x01ef0010) != 0xdeadbeef)
		return;
	if (probeEnemy && EE_WORD(0x01ef0000) == 0x087bc2d1 &&
	    EE_WORD(0x01ef001c) == 0x01f04d80 && !netGetDmeServerConnection()) {
		if (!MPASS_STATE) {
			clearBytes(&state, sizeof(state));
			mapTicks = 0;
			MPASS_STATE = (u32)&state;
			loader->print("survival: Mountain Pass state %08x\n", (u32)&state);
		}
		if (MPASS_STATE != (u32)&state || !isInGame())
			return;
		Player* player = playerGetFromSlot(0);
		if (player && player->PlayerMoby && gameAmIHost() && mapTicks < START_DELAY &&
		    ++mapTicks == START_DELAY) {
			loader->print("survival: map complexity=%d\n", state.baseComplexity);
			if (state.baseComplexity == 4000 && EE_WORD(0x01ef005c) == 0x01f0258c)
				spawnZombie(player, 0, 0);
		}
		return;
	}
	tail[0] = 0x03e00008;
	loader->flushCache(0);
	loader->flushCache(2);
	loader->print("survival: skipped embedded WAD script\n");
}

void moduleUpdate(void)
{
	int activeMap = probeTorval && loader->context == DL_CONTEXT_LOCAL && isInGame() &&
	                EE_WORD(MAP_RETURN) == (0x08000000 | ((u32)torvalTick >> 2)) &&
	                EE_WORD(TORVAL_CODE + 0x18) == (u32)&state;
	if (activeMap && EE_WORD(0x00541850) == 0x27bdffc0)
		installVendorHooks();
	if (rulesSelected && loader->context == DL_CONTEXT_LOCAL)
		installHealthBoxHooks();
	updateVendorReward(activeMap);
	drawSurvivalHud(activeMap);
	if (probeMaps && loader->context == DL_CONTEXT_LOCAL)
		updateLegacyMap();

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
