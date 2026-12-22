#include "game.h"
#include <libdl/game.h>
#include <libdl/gamesettings.h>
#include <libdl/pad.h>
#include <libdl/time.h>
#include <libdl/math3d.h>
#include <libdl/random.h>
#include <libdl/weapon.h>
#include <libdl/hud.h>
#include <libdl/guber.h>
#include <libdl/spawnpoint.h>

survivalState_t state __attribute__((aligned(16)));
survivalMap_t map;

#define MAX_MOBS_BASE (10)
#define MAX_MOBS_ROUND_WEIGHT (10)
#define MOB_SPAWN_BURST_MIN_DELAY (60)
#define MOB_SPAWN_BURST_MAX_DELAY (600)
#define MOB_BASE_DAMAGE_SCALE (0.03f)
#define MOB_BASE_SPEED_SCALE (0.05f)
#define MOB_BASE_HEALTH_SCALE (0.05f)

static Moby* active[MAX_MOBS_ALIVE];
static u8 activeTypes[MAX_MOBS_ALIVE];
static int defaultSpawnParamsCooldowns[MAX_MOB_SPAWN_PARAMS];
int remaining, startTime;
static int upHeld;


static int doubleBoltsUntil, doubleXpUntil, freezeUntil;

void setDoubleBolts(int enabled)
{
	doubleBoltsUntil = enabled ? gameGetTime() + 20 * TIME_SECOND : 0;
}

void setDoubleXp(int enabled)
{
	doubleXpUntil = enabled ? gameGetTime() + 20 * TIME_SECOND : 0;
}

void setFreeze(int enabled)
{
	freezeUntil = enabled ? gameGetTime() + 10 * TIME_SECOND : 0;
}

int mobsFrozen(void)
{
	return freezeUntil && gameGetTime() < freezeUntil;
}

void nukeMobs(int playerId)
{
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i) {
		Moby* mob = active[i];
		if (mob && !mobyIsDestroyed(mob) && mob->PUpdate == map.updateMob) {
			destroyWaveMob(mob, playerId, -1);
		}
	}
}

/* Horizon survival/include/game.h and survival/interop.c */
#define JACKPOT_BOLTS (50)
#define XP_ALPHAMOD_XP (10)
#define ROUND_BASE_BOLT_BONUS (100)
#define ROUND_MAX_BOLT_BONUS (10000)

static float getBoltMultiplier(void)
{
	return map.getBoltMultiplier ? map.getBoltMultiplier() : 1;
}

static float getXpMultiplier(void)
{
	return map.getXpMultiplier ? map.getXpMultiplier() : 1;
}

/* Horizon survival/main.c, playerRewardXp. */
static void playerRewardXp(Player* player, int weaponId, int xp)
{
	survivalPlayer_t* stats = &state.players[player->PlayerId];
	u32 target;
	stats->xp += xp * (gameGetTime() < doubleXpUntil ? 2 : 1);
	target = map.xpForToken(player, stats->totalTokens);
	if (weaponId > 1 && player->GadgetBox) {
		int xpCount = playerGetWeaponAlphaModCount(player->GadgetBox, weaponId, ALPHA_MOD_XP);
		stats->xp += (int)(xpCount * XP_ALPHAMOD_XP * getXpMultiplier());
	}
	while (target && stats->xp >= target) {
		stats->xp -= target;
		++stats->totalTokens;
		++stats->tokens;
		target = map.xpForToken(player, stats->totalTokens);
	}

}

/* Horizon survival/mob.c applies timed bonuses before Alpha Mods. */
void creditKill(Player* player, int weaponId, int bolts, int xp)
{
	survivalPlayer_t* stats = &state.players[player->PlayerId];
	float boltMultiplier = getBoltMultiplier();
	bolts = (int)(bolts * boltMultiplier);
	bolts *= gameGetTime() < doubleBoltsUntil ? 2 : 1;
	playerRewardXp(player, weaponId, (int)(xp * getXpMultiplier()));
	if (weaponId > 1 && player->GadgetBox) {
		int jackpotCount = playerGetWeaponAlphaModCount(player->GadgetBox, weaponId, ALPHA_MOD_JACKPOT);
		bolts += (int)(jackpotCount * JACKPOT_BOLTS * boltMultiplier);
	}
	stats->bolts += bolts;
	stats->totalBolts += bolts;
	++stats->kills;
	GameData* data = gameGetData();
	if (data) {
		++data->PlayerStats.Kills[player->PlayerId];
		int slot = weaponId > 0 ? weaponIdToSlot(weaponId) : -1;
		if ((u32)slot < WEAPON_SLOT_COUNT && (weaponId != WEAPON_ID_WRENCH || slot == WEAPON_SLOT_WRENCH))
			++data->PlayerStats.WeaponKills[player->PlayerId][slot];
	}
}

void resetWaves(void)
{
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i)
		active[i] = 0;
	doubleBoltsUntil = doubleXpUntil = freezeUntil = 0;
	state.dropCooldown = 60;

	remaining = upHeld = startTime = 0;
	state.allMobsSorted = active;
	for (int i = 0; i < MAX_MOB_SPAWN_PARAMS; ++i)
		defaultSpawnParamsCooldowns[i] = 0;
}

void updateSurvivalPlayer(Player* player)
{
	if (!player || !player->PlayerMoby || !player->IsLocal || (u32)player->PlayerId >= GAME_MAX_PLAYERS)
		return;
	survivalPlayer_t* stats = &state.players[player->PlayerId];
	stats->isLocal = 1;
	if (stats->actionCooldown)
		--stats->actionCooldown;
	if (stats->messageCooldown && --stats->messageCooldown == 1 && stats->actionCooldown && state.activePlayerCount == 1)
		hudHidePopup();
	if (map.playerUpdate) {
		player->MaxHealth = 50;
		player->Speed = 1;
		map.playerUpdate(player);
	}
	if (map.playerUpdate)
		updateFlailAmmo(player);

	/* Debug refills never count toward earned bonuses or the scoreboard. */
	if (infiniteBolts && stats->bolts < 9999999)
		stats->bolts = 9999999;
	if (infiniteDreadTokens && stats->tokens < 999)
		stats->tokens = 999;
	if (infiniteHealth && player->MaxHealth > 0 && player->Health < player->MaxHealth)
		playerSetHealth(player, player->MaxHealth);
	GadgetBox* box = player->GadgetBox;
	if (!infiniteAmmo || !box)
		return;
	for (int slot = WEAPON_SLOT_VIPERS; slot < WEAPON_SLOT_COUNT; ++slot) {
		int id = weaponSlotToId(slot);
		if ((u32)id >= 32 || box->Gadgets[id].Level < 0)
			continue;
		int max = playerGetWeaponMaxAmmo(box, id);
		if (max > box->Gadgets[id].Ammo)
			box->Gadgets[id].Ammo = max;
	}
}

static const survivalSpecialRoundParam_t* specialRound(void)
{
	if (!state.roundIsSpecial || !map.specialRoundParams ||
	    (u32)state.roundSpecialIdx >= (u32)map.specialRoundParamsCount)
		return 0;
	return &map.specialRoundParams[state.roundSpecialIdx];
}

int roundDisablesDrops(void)
{
	const survivalSpecialRoundParam_t* special = specialRound();
	return special && special->disableDrops;
}

void populateSpawnArgsFromConfig(mobConfig_t* output, const mobConfig_t* config)
{
	float difficulty = map.getCurrentDifficulty ? map.getCurrentDifficulty() : 0;
	float damage = config->damage * (1 + MOB_BASE_DAMAGE_SCALE * config->damageScale * difficulty);
	float speed = config->speed * (1 + MOB_BASE_SPEED_SCALE * config->speedScale * difficulty);
	float scale = 1 + MOB_BASE_HEALTH_SCALE * config->healthScale * difficulty;
	float health = config->health * scale * scale;
	if (config->maxDamage > 0 && damage > config->maxDamage)
		damage = config->maxDamage;
	if (config->maxSpeed > 0 && speed > config->maxSpeed)
		speed = config->maxSpeed;
	if (config->maxHealth > 0 && health > config->maxHealth)
		health = config->maxHealth;

	/* Preserve Horizon's event precision without serializing a packet. */
	*output = *config;
	output->damage = (u16)damage;
	output->speed = (u16)(speed * 8) * .125f;
	output->maxHealth = output->health = health;
	output->attackRadius = (u8)(config->attackRadius * 8) * .125f;
	output->hitRadius = (u8)(config->hitRadius * 8) * .125f;
	output->collRadius = (u8)(config->collRadius * 8) * .125f;
}

static int spawnPointGetNearToPlayer(Player* player, VECTOR out, float minDist)
{
	int* indices = 0;
	int count = map.spawnPoints(&indices);
	int total = spawnPointGetCount();
	/* Forge areas can include holes and repeated cuboid references.
	 * Check the EE span here and each cuboid index inside the loop. */
	if (total <= 0 || count <= 0 || count > 0x7fff || ((u32)indices & 3) ||
	    (u32)indices < 0x00080000 || (u32)indices > 0x02000000 - count * sizeof(*indices))
		return 0;
	VECTOR local = {randRange(-1, 1), randRange(-1, 1), .1f, 0};
	VECTOR p, delta;
	SpawnPoint* best[3];
	float distance[3];
	int found = 0;
	float minSqr = minDist * minDist;
	for (int i = 0; i < count; ++i) {
		if ((u32)indices[i] >= (u32)total)
			continue;
		SpawnPoint* sp = spawnPointGet(indices[i]);
		if (!sp)
			continue;
		vector_apply(p, local, sp->M0);
		vector_subtract(delta, p, player->PlayerPosition);
		float d = vector_sqrmag(delta) + randRange(0, .5f * minSqr);
		if (d < minSqr)
			continue;
		int slot = found;
		if (found == 3) {
			slot = 0;
			for (int j = 1; j < 3; ++j)
				if (distance[j] > distance[slot])
					slot = j;
			if (d >= distance[slot])
				continue;
		} else {
			++found;
		}
		best[slot] = sp;
		distance[slot] = d;
	}
	if (!found)
		return 0;
	vector_apply(out, local, best[rand(found)]->M0);
	return 1;
}

static int spawnGetRandomPoint(Player* player, VECTOR out, const mobSpawnParams_t* mob)
{
	float r = randRange(0, 1) / state.difficulty;
	float factor = map.getSpawnDistanceMultiplier ? map.getSpawnDistanceMultiplier() : 1;
	if (state.demonBellCount > 0) {
		float bells = state.roundDemonBellCount / (float)state.demonBellCount;
		factor *= 1 - .67f * bells * bells;
	}
	/* Torval uses default, near and semi-near spawn flags. */
	if (r <= .25f && (mob->spawnType & 2))
		return spawnPointGetNearToPlayer(player, out, 30 * factor);
	if (r <= 1 && (mob->spawnType & 1))
		return spawnPointGetNearToPlayer(player, out, 60 * factor);
	return spawnPointGetNearToPlayer(player, out, 100 * factor);
}

static int spawnCanSpawnMob(const mobSpawnParams_t* mob, int idx)
{
	return state.round + 1 >= mob->minRound && mob->probability > 0 &&
	       (!mob->specialRoundOnly || state.roundIsSpecial) &&
	       (mob->maxSpawnedAtOnce <= 0 || state.numAlive[idx] < mob->maxSpawnedAtOnce) &&
	       (mob->maxSpawnedPerRound <= 0 || state.numSpawnedThisRound[idx] < mob->maxSpawnedPerRound);
}

static int spawnGetRandomMobParams(void)
{
	const survivalSpecialRoundParam_t* special = specialRound();
	int count = special ? special->spawnParamCount : map.defaultSpawnParamsCount;
	for (int i = 0; i < count; ++i) {
		int idx = special ? special->spawnParamIds[i] : i;
		const mobSpawnParams_t* mob = &map.defaultSpawnParams[idx];
		if (spawnCanSpawnMob(mob, idx) && randRange(0, 1) <= mob->probability)
			return idx;
	}
	return -1;
}

Moby* respawnWaveMob(Moby* mob, int idx)
{
	Player* player = playerGetFromSlot(0);
	if (!player || !player->PlayerMoby)
		return 0;
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i) {
		if (active[i] != mob)
			continue;
		VECTOR point;
		if (!spawnGetRandomPoint(player, point, &map.defaultSpawnParams[idx]))
			return 0;
		Moby* replacement = map.spawn(player, point, idx);
		if (!replacement)
			return 0;
		replacement->DrawDist = 128;
		active[i] = replacement;
		return replacement;
	}
	return 0;
}

/* Compact live entries and prioritize the closest enemies for full models. */
static void sortWaveMobs(Player* player)
{
	float distances[MAX_MOBS_ALIVE];
	Player* second = state.activePlayerCount > 1 ? playerGetFromSlot(1) : 0;
	int count = 0;
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i) {
		Moby* mob = active[i];
		if (!mob)
			continue;
		VECTOR delta;
		vector_subtract(delta, mob->Position, player->CameraPos);
		float d = vector_sqrmag(delta);
		if (second && second->PlayerMoby) {
			vector_subtract(delta, mob->Position, second->CameraPos);
			float other = vector_sqrmag(delta);
			if (other < d)
				d = other;
		}
		((survivalMob_t*)mob->PVar)->closestDist = d;
		if (mob == state.bossMoby)
			d = -1;
		int j = count++;
		u8 idx = activeTypes[i];
		while (j && distances[j - 1] > d) {
			active[j] = active[j - 1];
			activeTypes[j] = activeTypes[j - 1];
			distances[j] = distances[j - 1];
			--j;
		}
		active[j] = mob;
		activeTypes[j] = idx;
		distances[j] = d;
	}
	for (int i = count; i < MAX_MOBS_ALIVE; ++i)
		active[i] = 0;
}

/* Reactor's extra minions count toward living mobs, not the boss quota. */
int spawnWaveMinion(int idx, VECTOR point, float yaw, int source, int flags, void* config)
{
	(void)source;
	(void)flags;
	(void)config;
	if (!map.mountainPass || idx != 0 || !point || !state.bossMoby || !map.spawn ||
	    state.numAlive[idx] >= map.defaultSpawnParams[idx].maxSpawnedAtOnce)
		return 0;
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i) {
		if (active[i])
			continue;
		Moby* mob = map.spawn(playerGetFromSlot(0), point, idx);
		if (!mob)
			return 0;
		mob->Rotation[2] = yaw;
		active[i] = mob;
		activeTypes[i] = idx;
		++state.numAlive[idx];
		++state.totalAlive;
		return 1;
	}
	return 0;
}

static int spawnRandomMob(Player* player, int slot)
{
	int idx = spawnGetRandomMobParams();
	if (idx < 0 || defaultSpawnParamsCooldowns[idx] > 0)
		return 0;
	const mobSpawnParams_t* mob = &map.defaultSpawnParams[idx];
	const survivalSpecialRoundParam_t* special = specialRound();
	int cooldown = mob->cooldownTicks + mob->cooldownOffsetPerRoundFactor * state.round;
	if (cooldown < 0)
		cooldown = 0;
	if (special)
		cooldown = 120 + (cooldown - 120) * special->spawnRateFactor;
	defaultSpawnParamsCooldowns[idx] = cooldown;
	if (state.activePlayerCount > 1) {
		int alive = 0;
		for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
			Player* local = playerGetFromSlot(i);
			if (local && local->PlayerMoby && local->IsLocal && !playerIsDead(local) && local->Health > 0)
				++alive;
		}
		int pick = alive ? rand(alive) : 0;
		for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
			Player* local = playerGetFromSlot(i);
			if (local && local->PlayerMoby && local->IsLocal && !playerIsDead(local) && local->Health > 0 && pick-- == 0) {
				player = local;
				break;
			}
		}
	}
	VECTOR point;
	for (int i = 0; i < 3; ++i) {
		if (!spawnGetRandomPoint(player, point, mob))
			continue;
		Moby* spawned = map.spawn(player, point, idx);
		if (!spawned)
			return 0;
		active[slot] = spawned;
		activeTypes[slot] = idx;
		++state.numAlive[idx];
		++state.numSpawnedThisRound[idx];
		++state.totalSpawnedThisRound;
		++state.totalSpawned;
		++state.totalAlive;
		return 1;
	}
	return 0;
}

void removeWaveMob(Moby* mob)
{
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i) {
		if (active[i] == mob) {
			active[i] = 0;
			if (state.bossMoby == mob)
				state.bossMoby = 0;
			break;
		}
	}
}

/* Horizon survival/main.c */
static int getRoundBonus(int roundNumber, int numPlayers)
{
	float multiplier = state.roundIsSpecial ? 5 : 1;
	int bonus = roundNumber * ROUND_BASE_BOLT_BONUS * numPlayers;
	if (bonus > ROUND_MAX_BOLT_BONUS)
		return (int)(ROUND_MAX_BOLT_BONUS * multiplier * getBoltMultiplier());
	if (state.demonBellCount > 0 && state.roundDemonBellCount > 0)
		multiplier += state.roundDemonBellCount / (float)state.demonBellCount;
	return (int)(bonus * multiplier * getBoltMultiplier());
}

static void onSetRoundComplete(int gameTime, int boltBonus)
{
	state.roundEnd = 0;
	state.roundComplete = gameTime;
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		if (!player || !player->IsLocal || (u32)player->PlayerId >= GAME_MAX_PLAYERS ||
		    playerIsDead(player) || player->Health <= 0)
			continue;
		survivalPlayer_t* stats = &state.players[player->PlayerId];
		stats->bolts += boltBonus;
		stats->totalBolts += boltBonus;
	}
}

static void onSetRoundStart(int roundNumber, int gameTime)
{
	state.round = roundNumber;
	if (roundNumber == 50 && !state.round50Time)
		state.round50Time = gameGetTime() - state.initializedTime;
	state.roundEnd = gameTime;
	state.roundIsSpecial = 0;
	for (int i = 0; i < map.specialRoundParamsCount; ++i) {
		const survivalSpecialRoundParam_t* special = &map.specialRoundParams[i];
		int offset = roundNumber + 1 - special->minRound;
		int repeat = special->repeatEveryNRounds;
		if (offset < 0 || repeat <= 0 || offset % repeat ||
		    (special->repeatCount > 0 && offset / repeat >= special->repeatCount) ||
		    special->spawnParamCount <= 0 || special->spawnParamCount > 4)
			continue;
		int j = 0;
		while (j < special->spawnParamCount && special->spawnParamIds[j] < map.defaultSpawnParamsCount)
			++j;
		if (j == special->spawnParamCount) {
			state.roundIsSpecial = 1;
			state.roundSpecialIdx = i;
			break;
		}
	}
}

static void setRoundStart(int skip, int now)
{
	if (state.roundEnd && !skip)
		return;
	int targetRound = state.round + !state.roundEnd;
	int transitionTime = skip ? 0 : map.transitionTime(targetRound);
	const survivalSpecialRoundParam_t* special = specialRound();
	/* The next zero-based round index is the number of completed rounds. */
	int milestone = targetRound > 0 && targetRound % 25 == 0;
	if (!skip && (milestone || (special && special->unlimitedPostRoundTime)))
		transitionTime = -1;
	onSetRoundStart(targetRound, transitionTime < 0 ? -1 : now + transitionTime);
}

static void destroyOmegaPads(void)
{
	for (GuberMoby* object = guberMobyGetFirst(); object;) {
		GuberMoby* previous = (GuberMoby*)object->Guber.Prev;
		Moby* mob = object->Moby;
		if (mob && mob->OClass == MOBY_ID_PICKUP_PAD && mob->PVar && *(u8*)mob->PVar == 5)
			guberMobyDestroy(mob);
		object = previous;
	}
}

static void resetRoundState(int now)
{
	state.roundInitialized = 0;
	state.roundMaxMobCount = MAX_MOBS_BASE + MAX_MOBS_ROUND_WEIGHT * (1 + state.round);
	state.roundMaxSpawnedAtOnce = MAX_MOBS_ALIVE_REAL;
	state.roundStart = now;
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		if (player && player->IsLocal && (u32)player->PlayerId < GAME_MAX_PLAYERS)
			state.players[player->PlayerId].bestRound = state.round + 1;
	}
	state.roundEnd = state.roundComplete = 0;
	state.roundSpawnTicker = state.roundSpawnTickerCounter = 0;
	state.roundNextSpawnTickerCounter = randRangeInt(3, 10 + state.round);
	state.totalSpawnedThisRound = 0;
	for (int i = 0; i < MAX_MOB_SPAWN_PARAMS; ++i)
		state.numSpawnedThisRound[i] = 0;
	const survivalSpecialRoundParam_t* special = specialRound();
	if (special) {
		if (special->maxSpawnedAtOnce > 0 && special->maxSpawnedAtOnce < MAX_MOBS_ALIVE)
			state.roundMaxSpawnedAtOnce = special->maxSpawnedAtOnce;
		int maxPerRound = 0;
		for (int i = 0; i < special->spawnParamCount; ++i) {
			int limit = map.defaultSpawnParams[special->spawnParamIds[i]].maxSpawnedPerRound;
			if (limit <= 0) {
				maxPerRound = state.roundMaxMobCount * special->spawnCountFactor;
				break;
			}
			maxPerRound += limit;
		}
		if (maxPerRound > 0)
			state.roundMaxMobCount = maxPerRound;
	}
	remaining = state.roundMaxMobCount;
	state.roundInitialized = 1;
	loader->print("survival: round %d count=%d\n", state.round + 1, remaining);
}

void waveTick(Player* player)
{
	updateStationRadar();
	if (!map.defaultSpawnParams || map.defaultSpawnParamsCount <= 0 ||
	    map.defaultSpawnParamsCount > MAX_MOB_SPAWN_PARAMS || state.difficulty <= 0)
		return;
	state.totalAlive = 0;
	for (int i = 0; i < map.defaultSpawnParamsCount; ++i) {
		state.numAlive[i] = 0;
		if (defaultSpawnParamsCooldowns[i] > 0)
			--defaultSpawnParamsCooldowns[i];
	}
	for (int i = 0; i < MAX_MOBS_ALIVE; ++i) {
		Moby* mob = active[i];
		if (mob && !mobyIsDestroyed(mob) && mob->PUpdate == map.updateMob) {
			++state.numAlive[activeTypes[i]];
			++state.totalAlive;
		} else {
			active[i] = 0;
		}
	}
	sortWaveMobs(player);
	updateMobDrawOrder();
	int slot = state.totalAlive < MAX_MOBS_ALIVE ? state.totalAlive : -1;
	int now = gameGetTime();
	int up = 0;
	for (int i = 0; i < GAME_MAX_LOCALS; ++i)
		if (playerGetFromSlot(i) && padGetButton(i, PAD_UP) > 0)
			up |= 1 << i;
	int skip = (up & ~upHeld) && !gameIsAnyStartMenuOpen();
	upHeld = up;
	remaining = state.roundMaxMobCount - state.totalSpawnedThisRound + state.totalAlive;
	if (!remaining) {
		if (!state.roundInitialized) {
			destroyOmegaPads();
			startTime = now;

			onSetRoundStart(0, now);
		} else if (!state.roundComplete) {
			GameSettings* gs = gameGetSettings();
			int players = gs && gs->PlayerCount > 0 ? gs->PlayerCount : state.activePlayerCount;
			int bonus = getRoundBonus(state.round, players);
			onSetRoundComplete(now, bonus);
			respawnDeadPlayers();
			setRoundStart(0, now);
		} else if (skip) {
			setRoundStart(1, now);
		}
		if (state.roundEnd < 0 || now < state.roundEnd)
			return;
		resetRoundState(now);
	}
	if (state.roundSpawnTicker > 0) {
		--state.roundSpawnTicker;
		return;
	}
	if (slot < 0 || state.totalAlive >= state.roundMaxSpawnedAtOnce ||
	    state.totalSpawnedThisRound >= state.roundMaxMobCount || mobsFrozen() ||
	    gameIsAnyStartMenuOpen() || mobyGetNumSpawnableMobys() < 16)
		return;
	if (!spawnRandomMob(player, slot))
		return;
	float bells = state.demonBellCount > 0 ? state.roundDemonBellCount / (float)state.demonBellCount : 0;
	bells = 1 - (1 - bells) * (1 - bells);
	if (++state.roundSpawnTickerCounter > state.roundNextSpawnTickerCounter) {
		state.roundSpawnTickerCounter = 0;
		state.roundNextSpawnTickerCounter = randRangeInt(3, 10 + state.round);
		int maxDelay = MOB_SPAWN_BURST_MAX_DELAY + (5 - MOB_SPAWN_BURST_MAX_DELAY) * bells;
		state.roundSpawnTicker = maxDelay <= MOB_SPAWN_BURST_MIN_DELAY ? maxDelay :
			randRangeInt(MOB_SPAWN_BURST_MIN_DELAY, maxDelay);
	} else {
		state.roundSpawnTicker = 1 + 60.f / (state.round + 1) * (1 - bells);
	}
}
