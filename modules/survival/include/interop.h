#ifndef SURVIVAL_INTEROP_H
#define SURVIVAL_INTEROP_H

#include "mob.h"

#define MAP_CODE (0x01b80000)
#define MOB_CALLBACK_BYTES (0x58)

typedef struct survivalMap {
	/* 0x00 */ int (*spawnPoints)(int**);
	/* 0x04 */ int (*transitionTime)(int);
	/* 0x08 */ u32 (*xpForToken)(Player*, int);
	/* 0x0c */ void (*playerUpdate)(Player*);
	/* 0x10 */ int (*beforeDamage)(Player*, Moby*, Moby*, survivalDamage_t*);
	/* 0x14 */ const u8* items;
	/* 0x18 */ int itemCount;
	/* 0x1c */ int itemStride;
	/* 0x20 */ Moby** stores;
	/* 0x24 */ int storeCount;
	/* 0x28 */ void (*drawStore)(Moby*);
	/* 0x2c */ void (*onMobKilled)(Moby*, int, int);
	/* 0x30 */ int (*canPrestige)(Player*, int, int, char**);
	/* 0x34 */ u32 (*prestigeCost)(Player*, int, int);
	/* 0x38 */ float (*getBoltMultiplier)(void);
	/* 0x3c */ float (*getXpMultiplier)(void);
	/* 0x40 */ const mobSpawnParams_t* defaultSpawnParams;
	/* 0x44 */ int defaultSpawnParamsCount;
	/* 0x48 */ const survivalSpecialRoundParam_t* specialRoundParams;
	/* 0x4c */ int specialRoundParamsCount;
	/* 0x50 */ float (*getCurrentDifficulty)(void);
	/* 0x54 */ float (*getSpawnDistanceMultiplier)(void);
	/* 0x58 */ void (*afterDamage)(Moby*, survivalDamage_t*, float);
	/* 0x5c */ int mountainPass;
} survivalMap_t;

int scriptSpan(u32 address, u32 bytes);

#endif
