#ifndef SURVIVAL_MOB_H
#define SURVIVAL_MOB_H

#include <libdl/player.h>

#define MAX_MOB_SPAWN_PARAMS (16)
#define MAX_MOBS_ALIVE (60)
#define MAX_MOBS_ALIVE_REAL (MAX_MOBS_ALIVE - 10)

/* Horizon uses this 32-bit spawn table layout. */
typedef struct mobConfig {
	/* 0x00 */ int bolts;
	/* 0x04 */ float damage;
	/* 0x08 */ float maxDamage;
	/* 0x0c */ float damageScale;
	/* 0x10 */ float speed;
	/* 0x14 */ float maxSpeed;
	/* 0x18 */ float speedScale;
	/* 0x1c */ float health;
	/* 0x20 */ float maxHealth;
	/* 0x24 */ float healthScale;
	/* 0x28 */ float attackRadius;
	/* 0x2c */ float hitRadius;
	/* 0x30 */ float collRadius;
	/* 0x34 */ u16 bangles;
	/* 0x36 */ u16 xp;
	/* 0x38 */ u16 damageCooldown;
	/* 0x3a */ u16 attackCooldown;
	/* 0x3c */ u8 reactionTicks;
	/* 0x3d */ u8 attribute;
	/* 0x3e */ u8 behavior;
	/* 0x3f */ u8 sharedXp;
} mobConfig_t;

typedef struct mobSpawnParams {
	/* 0x00 */ u32* callbacks;
	/* 0x04 */ int renderCost;
	/* 0x08 */ float scale;
	/* 0x0c */ int oclass;
	/* 0x10 */ int maxSpawnedAtOnce;
	/* 0x14 */ int maxSpawnedPerRound;
	/* 0x18 */ int minRound;
	/* 0x1c */ int cooldownTicks;
	/* 0x20 */ float cooldownOffsetPerRoundFactor;
	/* 0x24 */ float probability;
	/* 0x28 */ float rangedAttackDistance;
	/* 0x2c */ u32 colors[3];
	/* 0x38 */ int spriteTexId;
	/* 0x3c */ int bossTexUid;
	/* 0x40 */ int spawnType;
	/* 0x44 */ int statId;
	/* 0x48 */ char name[32];
	/* 0x68 */ mobConfig_t config;
	/* 0xa8 */ u8 specialRoundOnly;
	/* 0xa9 */ signed char blipType;
} mobSpawnParams_t;

typedef struct survivalSpecialRoundParam {
	/* 0x00 */ int minRound;
	/* 0x04 */ int repeatEveryNRounds;
	/* 0x08 */ int repeatCount;
	/* 0x0c */ int spawnParamCount;
	/* 0x10 */ float spawnCountFactor;
	/* 0x14 */ float spawnRateFactor;
	/* 0x18 */ int maxSpawnedAtOnce;
	/* 0x1c */ u8 unlimitedPostRoundTime;
	/* 0x1d */ u8 disableDrops;
	/* 0x1e */ u8 spawnParamIds[4];
	/* 0x22 */ char name[32];
} survivalSpecialRoundParam_t;

/* Horizon's map callbacks use the EE's 32-bit pointer ABI. */
typedef struct survivalDamage {
	/* 0x00 */ short angle;
	/* 0x02 */ u8 power;
	/* 0x03 */ u8 ticks;
	/* 0x04 */ u8 force;
	/* 0x05 */ u8 reserved[3];
	/* 0x08 */ int sourceUid;
	/* 0x0c */ u32 flags;
	/* 0x10 */ u32 quarters;
	/* 0x14 */ u16 sourceClass;
} survivalDamage_t;

typedef struct survivalMob {
	/* 0x000 */ struct TargetVars* targetVars;
	/* 0x004 */ u8 vars[0x0c];
	/* 0x010 */ void* reactVars;
	/* 0x014 */ u8 movementPointers[0x20];
	/* 0x034 */ struct FlashVars* flashVars;
	/* 0x038 */ u8 extraPointers[0x14];
	/* 0x04c */ void* extra;
	/* 0x050 */ struct TargetVars targetData;
	/* 0x0e0 */ u8 reaction[0x80];
	/* 0x160 */ struct FlashVars flashData;
	/* 0x170 */ mobConfig_t config;
	/* 0x1b0 */ u8 padding[4];
	/* 0x1b4 */ u8 knockback[12];
	/* 0x1c0 */ VECTOR lastPosition;
	/* 0x1d0 */ VECTOR nextPosition;
	/* 0x1e0 */ u8 movement[0x64];
	/* 0x244 */ u16 stuckCounter;
	/* 0x246 */ u8 grounded;
	/* 0x247 */ u8 movementFlags[2];
	/* 0x249 */ u8 moveStep;
	/* 0x24a */ u8 pathFlags[11];
	/* 0x255 */ u8 pathNodes[2];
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
	/* 0x2ac */ int lastHitBy;
	/* 0x2b0 */ u16 lastHitByClass;
	/* 0x2b2 */ u16 checkDelay;
	/* 0x2b4 */ u16 actionDelay;
	/* 0x2b6 */ u16 actionCooldown;
	/* 0x2b8 */ u16 attackCooldown;
	/* 0x2ba */ u16 scoutCooldown;
	/* 0x2bc */ u16 flinchCooldown;
	/* 0x2be */ u8 cooldowns[8];
	/* 0x2c6 */ u16 actionTicks;
	/* 0x2c8 */ u16 ungroundedTicks;
	/* 0x2ca */ u8 hitTimers[4];
	/* 0x2ce */ u8 stateId;
	/* 0x2cf */ u8 lastStateId;
	/* 0x2d0 */ u8 ids[3];
	/* 0x2d3 */ u8 animationLooped;
	/* 0x2d4 */ u8 flags2[2];
	/* 0x2d6 */ u8 destroy;
	/* 0x2d7 */ u8 respawn;
	/* 0x2d8 */ u8 dirty;
	/* 0x2d9 */ u8 destroyed;
	/* 0x2da */ signed char order;
	/* 0x2db */ u8 random;
	/* 0x2dc */ u8 dynamicRandom;
	/* 0x2dd */ u8 blip;
	/* 0x2de */ u8 noTargetCounter;
	/* 0x2df */ u8 targetingRule;
	/* 0x2e0 */ u32* callbacks;
	/* 0x2e4 */ int stateTicks;
	/* 0x2e8 */ int killerId;
	/* 0x2ec */ int deathTicks;
} survivalMob_t;

typedef struct mobFlags {
	/* 0x00 */ u8 stateId;
	/* 0x01 */ u8 lastStateId;
	/* 0x02 */ u8 animation[6];
	/* 0x08 */ u8 destroy;
	/* 0x09 */ u8 respawn;
	/* 0x0a */ u8 dirty;
	/* 0x0b */ u8 destroyed;
	/* 0x0c */ signed char order;
	/* 0x0d */ u8 random;
	/* 0x0e */ u8 dynamicRandom;
	/* 0x0f */ u8 blip;
	/* 0x10 */ u8 noTargetCounter;
} mobFlags_t;

static inline mobFlags_t* mobFlags(survivalMob_t* vars)
{
	return (mobFlags_t*)((u8*)vars + 0x2ce);
}

static inline u32 mobCallback(survivalMob_t* vars, int index)
{
	return vars->callbacks[index];
}

Moby* spawnWaveMob(const float* point, int idx);
void updateWaveMob(Moby* mob);

#endif
