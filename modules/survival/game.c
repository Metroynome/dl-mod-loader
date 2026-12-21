#include "game.h"
#include <libdl/game.h>
#include <libdl/pad.h>
#include <libdl/hud.h>
#include <libdl/guber.h>
#include <libdl/spawnpoint.h>

survivalState_t state __attribute__((aligned(16)));
survivalMap_t map;

#define WAVE_CAP (4)
static Moby* active[WAVE_CAP];
static int pending, delay, lastPoint;
int remaining, startTime;
static int upHeld;
u32 xpTarget;

void creditKill(int bolts, int xp)
{
	state.totalBolts += bolts;
	state.bolts += bolts;
	++state.kills;
	state.xp += xp;
	while (xpTarget && state.xp >= xpTarget) {
		state.xp -= xpTarget;
		++state.tokens;
		++state.totalTokens;
		xpTarget = map.xpForToken(playerGetFromSlot(0), state.totalTokens);
	}
}

void resetWaves(void)
{
	for (int i = 0; i < WAVE_CAP; ++i)
		active[i] = 0;
	xpTarget = 250;
	remaining = upHeld = pending = delay = 0;
	lastPoint = -1;
}

float survivalDamage(Moby* mob, MobyColDamage* hit)
{
	Player* player = guberMobyGetPlayerDamager(hit->Damager);
	if (!player || !player->IsLocal || !map.beforeDamage)
		return hit->DamageHp;
	survivalDamage_t args = {{0}, 0, 0, 0, 0};
	args.flags = hit->DamageFlags;
	args.sourceClass = hit->Damager->OClass;
	args.quarters = (u32)(hit->DamageHp * 4);
	if (!map.beforeDamage(player, hit->Damager, mob, &args))
		return 0;
	return args.quarters * .25f;
}

static void debugOptions(void)
{
	/* Refill the local wallet without changing earned totals or XP thresholds. */
	if (infiniteBolts && state.bolts < 9999999)
		state.bolts = 9999999;
	if (infiniteDreadTokens && state.tokens < 999)
		state.tokens = 999;

	if (!infiniteHealth && !infiniteAmmo)
		return;
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		if (!player || !player->PlayerMoby || !playerIsLocal(player))
			continue;
		if (infiniteHealth && player->MaxHealth > 0 && player->Health < player->MaxHealth)
			playerSetHealth(player, player->MaxHealth);
		GadgetBox* box = player->GadgetBox;
		if (!infiniteAmmo || !box)
			continue;
		for (int id = WEAPON_ID_VIPERS; id <= WEAPON_ID_OMNI_SHIELD; ++id) {
			if (box->Gadgets[id].Level < 0)
				continue;
			int max = playerGetWeaponMaxAmmo(box, id);
			if (max > box->Gadgets[id].Ammo)
				box->Gadgets[id].Ammo = max;
		}
	}
}

void updateSurvivalPlayer(Player* player)
{
	/* The map sets these after a purchase. Horizon normally ticks them. */
	if (state.actionCooldown)
		--state.actionCooldown;
	if (state.messageCooldown && --state.messageCooldown == 1 && state.actionCooldown)
		hudHidePopup();
	if (player && player->PlayerMoby && map.playerUpdate) {
		player->MaxHealth = 50;
		player->Speed = 1;
		map.playerUpdate(player);
	}
	debugOptions();
}

static const float* wavePoint(Player* player)
{
	int* indices = 0;
	int count = map.spawnPoints(&indices);
	int total = spawnPointGetCount();
	if (!indices || count <= 0 || count > total)
		return 0;
	float best = 1e10f;
	const float* point = 0;
	int chosen = -1;
	for (int i = 0; i < count; ++i) {
		int id = indices[i];
		if (id < 0 || id >= total)
			continue;
		SpawnPoint* sp = spawnPointGet(id);
		if (!sp)
			continue;
		float* pos = &sp->M0[12];
		float dx = pos[0] - player->PlayerPosition[0];
		float dy = pos[1] - player->PlayerPosition[1];
		float d = dx * dx + dy * dy;
		if (d < 64)
			continue;
		if (id == lastPoint)
			d += 10000;
		if (d < best) {
			best = d;
			point = pos;
			chosen = id;
		}
	}
	lastPoint = chosen;
	return point;
}

void waveTick(Player* player)
{
	updateStationRadar();
	int alive = 0, slot = -1;
	for (int i = 0; i < WAVE_CAP; ++i) {
		Moby* mob = active[i];
		if (mob && !mobyIsDestroyed(mob) && mob->PUpdate == map.updateMob)
			++alive;
		else
			slot = i;
	}
	int now = gameGetTime();
	int up = padGetButton(0, PAD_UP) > 0;
	int skip = up && !upHeld && !gameIsAnyStartMenuOpen();
	upHeld = up;
	remaining = pending + alive;
	if (!remaining) {
		if (!state.round) {
			startTime = now;
		} else if (!state.roundEnd) {
			/* The map takes the zero-based index of the upcoming round. */
			int wait = map.transitionTime(state.round);
			state.roundComplete = now;
			state.roundEnd = wait < 0 ? -1 : now + wait;
			loader->print("survival: round %d complete, wait=%d\n", state.round, wait);
			if (wait)
				return;
		} else if (!skip && (state.roundEnd < 0 || now < state.roundEnd)) {
			return;
		}
		state.roundComplete = state.roundEnd = 0;
		state.roundStart = now;
		++state.round;
		remaining = pending = state.round < 6 ? 1 + state.round * 2 : 12;
		delay = 0;
		loader->print("survival: round %d count=%d\n", state.round, pending);
	}
	if (delay > 0) {
		--delay;
		return;
	}
	if (!pending || slot < 0)
		return;
	const float* point = wavePoint(player);
	if (point && (active[slot] = map.spawn(player, point))) {
		--pending;
		delay = 75;
	} else {
		loader->print("survival: waiting for spawn point or moby\n");
		delay = 120;
	}
}
