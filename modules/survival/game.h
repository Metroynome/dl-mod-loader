#ifndef SURVIVAL_GAME_H
#define SURVIVAL_GAME_H

#include "module.h"
#include <libdl/player.h>

#define EE_WORD(a) (*(volatile u32*)(a))

typedef struct survivalState {
	/* 0x00 */ int round;
	/* 0x04 */ int roundStart;
	/* 0x08 */ int roundComplete;
	/* 0x0c */ int roundEnd;
	/* 0x10 */ u8 roundData[0x28];
	/* 0x38 */ int baseComplexity;
	/* 0x3c */ u8 stats[0xb8 - 0x3c];
	/* 0xb8 */ u64 totalBolts;
	/* 0xc0 */ u32 xp;
	/* 0xc4 */ int bolts;
	/* 0xc8 */ int kills;
	/* 0xcc */ int revives[3];
	/* 0xd8 */ int totalTokens;
	/* 0xdc */ int tokens;
	/* 0xe0 */ u8 playerStats[0x10];
	/* 0x0f0 */ short itemCounts[64];
	/* 0x170 */ u8 playerData[0x1ae - 0x170];
	/* 0x1ae */ u8 actionCooldown;
	/* 0x1af */ u8 messageCooldown;
	/* 0x1b0 */ u8 remaining[0xdcc - 0x1b0];
	/* 0xdcc */ float movementScale;
	/* 0xdd0 */ u8 tail[0x230];
} survivalState_t;

/* Horizon's map callbacks use the EE's 32-bit pointer ABI. */
typedef struct survivalDamage {
	/* 0x00 */ u8 knockback[8];
	/* 0x08 */ int sourceUid;
	/* 0x0c */ u32 flags;
	/* 0x10 */ u32 quarters;
	/* 0x14 */ u16 sourceClass;
} survivalDamage_t;

typedef struct survivalMap {
	/* 0x00 */ int (*spawnPoints)(int**);
	/* 0x04 */ int (*transitionTime)(int);
	/* 0x08 */ u32 (*xpForToken)(Player*, int);
	/* 0x0c */ void (*playerUpdate)(Player*);
	/* 0x10 */ int (*beforeDamage)(Player*, Moby*, Moby*, survivalDamage_t*);
	/* 0x14 */ const u8* items;
	/* 0x18 */ int itemCount;
	/* 0x1c */ int itemStride;
	/* 0x20 */ Moby* (*spawn)(Player*, const float*);
	/* 0x24 */ void (*updateMob)(Moby*);
	/* 0x28 */ Moby** stores;
	/* 0x2c */ int storeCount;
	/* 0x30 */ void (*drawStore)(Moby*);
} survivalMap_t;

extern const moduleApi_t* loader;
extern survivalState_t state;
extern survivalMap_t map;
extern int infiniteBolts, infiniteDreadTokens, infiniteHealth, infiniteAmmo;
extern int testWaves, debugBrightness, shopAlwaysOpen;
int updateStores(void);
void upgradePlayerWeapon(int playerId, int id);
void installVendorHooks(void);
void updateVendorReward(int active);
extern int rulesSelected;
int selectSurvivalRules(int enabled);
void installHealthBoxHooks(void);
extern int remaining, startTime;
extern u32 xpTarget;

void resetWaves(void);
void waveTick(Player* player);
void updateSurvivalPlayer(Player* player);
void creditKill(int bolts, int xp);
float survivalDamage(Moby* mob, MobyColDamage* hit);
void markRadar(Moby* mob, int type, int team);
void updateStationRadar(void);
void pushSnack(const char* text, int ticks, int localPlayer);
void drawSurvivalHud(int enabled);
#endif
