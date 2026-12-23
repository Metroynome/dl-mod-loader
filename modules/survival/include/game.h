#ifndef SURVIVAL_GAME_H
#define SURVIVAL_GAME_H

#include "module.h"
#include "interop.h"
#include "bubble.h"

#define EE_WORD(a) (*(volatile u32*)(a))

#define SURVIVAL_TPS (60)
#define SURVIVAL_START_DELAY (3 * SURVIVAL_TPS)
/* The map script indexes SurvivalPlayer at state + 0xa8 with stride 0x118. */
typedef struct survivalPlayer {
	/* 0x00 */ u8 distancesAndHealth[0x10];
	/* 0x10 */ u64 totalBolts;
	/* 0x18 */ u32 xp;
	/* 0x1c */ int bolts;
	/* 0x20 */ int kills;
	/* 0x24 */ int revives;
	/* 0x28 */ int timesRevived;
	/* 0x2c */ int timesRevivedSinceRoundStart;
	/* 0x30 */ int totalTokens;
	/* 0x34 */ int tokens;
	/* 0x38 */ int bestRound;
	/* 0x3c */ int timesRolledMysteryBox;
	/* 0x40 */ int timesActivatedDemonBell;
	/* 0x44 */ int tokensUsedOnGates;
	/* 0x48 */ short itemCounts[64];
	/* 0xc8 */ short alphaMods[8];
	/* 0xd8 */ u8 prestige[9];
	/* 0xe1 */ u8 bestWeaponLevel[9];
	/* 0xea */ u8 timers[0xfc - 0xea];
	/* 0xfc */ int revivingPlayerId;
	/* 0x100 */ u16 reviveCooldownTicks;
	/* 0x102 */ u16 revivingPlayerTicks;
	/* 0x104 */ u16 playerDeadForTicks;
	/* 0x106 */ u8 actionCooldown;
	/* 0x107 */ u8 messageCooldown;
	/* 0x108 */ u8 isLocal;
	/* 0x109 */ u8 isDead;
	/* 0x10a */ u8 weaponsMenu;
	/* 0x10b */ u8 tail[0x118 - 0x10b];
} survivalPlayer_t;

typedef char checkPlayerStride[sizeof(survivalPlayer_t) == 0x118 ? 1 : -1];
typedef char checkCooldownOffset[(u32)&((survivalPlayer_t*)0)->reviveCooldownTicks == 0x100 ? 1 : -1];

typedef struct survivalState {
	/* 0x00 */ int round;
	/* 0x04 */ int roundStart;
	/* 0x08 */ int roundComplete;
	/* 0x0c */ int roundEnd;
	/* 0x10 */ int roundMaxMobCount;
	/* 0x14 */ int roundMaxSpawnedAtOnce;
	/* 0x18 */ int roundSpawnTicker;
	/* 0x1c */ int roundSpawnTickerCounter;
	/* 0x20 */ int roundNextSpawnTickerCounter;
	/* 0x24 */ int roundDemonBellCount;
	/* 0x28 */ int roundIsSpecial;
	/* 0x2c */ int roundSpecialIdx;
	/* 0x30 */ int initializedTime;
	/* 0x34 */ int demonBellCount;
	/* 0x38 */ int baseComplexity;
	/* 0x3c */ int drawStats[3];
	/* 0x48 */ int totalSpawning;
	/* 0x4c */ int totalAlive;
	/* 0x50 */ int totalSpawnedThisRound;
	/* 0x54 */ int totalSpawned;
	/* 0x58 */ int numSpawnedThisRound[MAX_MOB_SPAWN_PARAMS];
	/* 0x98 */ u8 numAlive[MAX_MOB_SPAWN_PARAMS];
	/* 0xa8 */ survivalPlayer_t players[GAME_MAX_PLAYERS];
	/* 0xb98 */ u8 storeAndReady[0xda4 - 0xb98];
	/* 0xda4 */ int roundInitialized;
	/* 0xda8 */ Moby* bigAl;
	/* 0xdac */ Moby* prestigeMachine;
	/* 0xdb0 */ Moby* bank;
	/* 0xdb4 */ u8 mapData[8];
	/* 0xdbc */ int gameOver;
	/* 0xdc0 */ int winningTeam;
	/* 0xdc4 */ int activePlayerCount;
	/* 0xdc8 */ int localHost;
	/* 0xdcc */ float difficulty;
	/* 0xdd0 */ u8 reserved[4];
	/* 0xdd4 */ short dropCooldown;
	/* 0xdd6 */ u8 flags[2];
	/* 0xdd8 */ int round50Time;
	/* 0xddc */ Moby* bossMoby;
	/* 0xde0 */ Moby** allMobsSorted;
	/* 0xde4 */ u8 tail[0x1000 - 0xde4];
} survivalState_t;

typedef char checkGameOverOffset[(u32)&((survivalState_t*)0)->gameOver == 0xdbc ? 1 : -1];
typedef char checkBestRoundOffset[(u32)&((survivalState_t*)0)->players[0].bestRound == 0xe0 ? 1 : -1];

void populateSpawnArgsFromConfig(mobConfig_t* output, const mobConfig_t* config);
void removeWaveMob(Moby* mob);
void destroyWaveMob(Moby* mob, int killerId, int weaponId);
Moby* respawnWaveMob(Moby* mob, int idx);
void updateMobDrawOrder(void);
int roundDisablesDrops(void);

extern const moduleApi_t* loader;
extern survivalState_t state;
extern survivalMap_t map;
void loadSurvivalConfig(void);
void updateSpawnProbe(void);
void spawnProbeZombie(Player* player);
extern int probeEnabled, probeEnemy, probeTorval, testWaves;
extern int infiniteBolts, infiniteDreadTokens, infiniteHealth, infiniteAmmo;
void resetMountainPass(void);
void updateMountainPass(void);
extern int debugBrightness, shopAlwaysOpen, prestigeAlwaysOpen;
int updateStores(void);
void mapUpgradePlayerWeaponHandler(int playerId, int id);
void installVendorHooks(void);
void updateWeaponStations(Player* player);
void resetWeaponStations(void);
int damageWeapon(int oclass);
extern int rulesSelected;
int selectSurvivalRules(int enabled);
void installHealthBoxHooks(void);
extern int remaining, startTime;

void resetWaves(void);
void nukeMobs(int playerId);
void setDoubleBolts(int active);
void setDoubleXp(int active);
void setFreeze(int active);
int mobsFrozen(void);
int spawnWaveMinion(int idx, VECTOR point, float yaw, int source, int flags, void* config);
void waveTick(Player* player);
void updateSurvivalPlayer(Player* player);
void creditKill(Player* player, int weaponId, int bolts, int xp);
void updateMineHook(int activeMap);
void reviveKnockback(Player* helper, VECTOR position);
void installReviveHooks(void);
void playerRevive(Player* player, int fromPlayerId);
void respawnDeadPlayers(void);
int updateRevives(void);
void installCombatHooks(void);
void installHealthBars(void);
void updateFlailAmmo(Player* player);
void mobHandleDamage(Moby* mob, survivalMob_t* vars);
void markRadar(Moby* mob, int type, int team);
void updateStationRadar(void);
void pushSnack(const char* text, int ticks, int localPlayer);
void updateSurvivalResults(int activeMap);
void prepareSurvivalHud(void);
void drawSurvivalHud(int enabled);
#endif
