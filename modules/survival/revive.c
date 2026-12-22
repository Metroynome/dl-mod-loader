#include "include/game.h"
#include <libdl/collision.h>
#include <libdl/game.h>
#include <libdl/math3d.h>
#include <libdl/stdio.h>
#include <libdl/time.h>
#include <libdl/ui.h>
#include <libdl/weapon.h>

#define PLAYER_BASE_REVIVE_TICKS (60 * SURVIVAL_TPS)
#define PLAYER_MIN_REVIVE_TICKS (10 * SURVIVAL_TPS)
#define PLAYER_REVIVE_COST_PER_REVIVE_TICKS (10 * SURVIVAL_TPS)
#define PLAYER_TIME_TO_REVIVE_TICKS (5 * SURVIVAL_TPS)
#define PLAYER_REVIVE_MAX_DIST (2.5f)

static char prompts[GAME_MAX_LOCALS][48];

static survivalPlayer_t* localData(Player* player)
{
	if (!player || !player->IsLocal || !player->PlayerMoby ||
	    (u32)player->PlayerId >= GAME_MAX_PLAYERS || (u32)player->LocalPlayerIndex >= GAME_MAX_LOCALS)
		return 0;
	return &state.players[player->PlayerId];
}

static void clearRevive(survivalPlayer_t* data)
{
	data->isDead = 0;
	data->playerDeadForTicks = data->reviveCooldownTicks = data->revivingPlayerTicks = 0;
	data->revivingPlayerId = -1;
}

static void onPlayerRespawnStripWeapons(Player* player)
{
	survivalPlayer_t* data = localData(player);
	if (!data || !player->GadgetBox)
		return;
	GadgetBox* box = player->GadgetBox;
	for (int slot = WEAPON_SLOT_VIPERS; slot < WEAPON_SLOT_COUNT; ++slot) {
		int id = weaponSlotToId(slot);
		if (id <= 0 || id >= (int)(sizeof(box->Gadgets) / sizeof(box->Gadgets[0])))
			continue;
		if (box->Gadgets[id].Level > 0) {
			if (!data->reviveCooldownTicks && data->isDead)
				--box->Gadgets[id].Level;
			box->Gadgets[id].Ammo = playerGetWeaponMaxAmmo(box, id);
		}
	}
	player->Health = player->MaxHealth;
}

/* Torval consumes the item before calling ModeRevivePlayerFunc. */
void playerRevive(Player* player, int fromPlayerId)
{
	survivalPlayer_t* data = localData(player);
	if (!data || (!data->isDead && !playerIsDead(player) && player->Health > 0))
		return;
	Player* helper = (u32)fromPlayerId < GAME_MAX_PLAYERS ? playerGetFromIndex(fromPlayerId) : 0;
	survivalPlayer_t* source = localData(helper);
	if (source && source != data)
		++source->revives;
	++data->timesRevived;
	++data->timesRevivedSinceRoundStart;
	clearRevive(data);

	VECTOR pos, down, rot;
	vector_copy(pos, player->PlayerPosition);
	vector_copy(down, pos);
	vector_copy(rot, player->PlayerRotation);
	pos[2] += .5f;
	down[2] -= 1;
	int surface = CollLine_Fix(pos, down, COLLISION_FLAG_IGNORE_DYNAMIC, player->PlayerMoby, 0)
		? CollLine_Fix_GetHitCollisionId() & 0xf : -1;
	int onGround = surface == 0xf || surface == 7 || surface == 9 || surface == 0xa;
	if (!onGround)
		playerGetSpawnpoint(player, pos, rot, 0);
	PlayerVTable* vtable = playerGetVTable(player);
	if (vtable && vtable->UpdateState)
		vtable->UpdateState(player, PLAYER_STATE_IDLE, 1, 1, 1);
	playerSetPosRot(player, pos, rot);
	playerSetHealth(player, player->MaxHealth);
	if (onGround)
		reviveKnockback(helper, pos);
	player->timers.acidTimer = 0;
	player->timers.collOff = 0;
	player->timers.freezeTimer = 1;
	player->timers.invincibilityTimer = 3 * SURVIVAL_TPS;
}

void respawnDeadPlayers(void)
{
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		survivalPlayer_t* data = localData(player);
		if (!data)
			continue;
		if (data->isDead || data->playerDeadForTicks) {
			if (data->reviveCooldownTicks || !data->isDead)
				playerRevive(player, -1);
			else
				playerRespawn(player);
		}
		clearRevive(data);
		data->timesRevivedSinceRoundStart = 0;
	}
}

static void updateRescuer(Player* player, survivalPlayer_t* data)
{
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* other = playerGetFromSlot(i);
		survivalPlayer_t* target = localData(other);
		if (!target || !target->isDead || other == player)
			continue;
		int continuing = data->revivingPlayerTicks && data->revivingPlayerId == other->PlayerId;
		if (!target->reviveCooldownTicks && !continuing)
			continue;
		VECTOR delta;
		vector_subtract(delta, player->PlayerPosition, other->PlayerPosition);
		if (vector_sqrmag(delta) >= PLAYER_REVIVE_MAX_DIST * PLAYER_REVIVE_MAX_DIST)
			continue;
		if (!continuing)
			data->revivingPlayerTicks = 0;
		data->revivingPlayerId = other->PlayerId;
		if (++data->revivingPlayerTicks >= PLAYER_TIME_TO_REVIVE_TICKS) {
			playerRevive(other, player->PlayerId);
			break;
		}
		int slot = player->LocalPlayerIndex;
		sprintf(prompts[slot], "Reviving P%d  %d", other->LocalPlayerIndex + 1,
			1 + (PLAYER_TIME_TO_REVIVE_TICKS - data->revivingPlayerTicks - 1) / SURVIVAL_TPS);
		uiShowPopup(slot, prompts[slot]);
		return;
	}
	data->revivingPlayerTicks = 0;
	data->revivingPlayerId = -1;
}

int updateRevives(void)
{
	if (state.gameOver || gameHasEnded())
		return 0;
	int alive = 0, down = 0;
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		survivalPlayer_t* data = localData(player);
		if (!data)
			continue;
		if (!playerIsDead(player) && player->Health > 0) {
			data->playerDeadForTicks = 0;
			if (data->isDead)
				clearRevive(data);
			++alive;
			continue;
		}
		data->revivingPlayerTicks = 0;
		if (!data->isDead) {
			/* Allow a full second for the map's Self Revive item. */
			if (++data->playerDeadForTicks <= SURVIVAL_TPS) {
				++alive;
				continue;
			}
			int ticks = PLAYER_BASE_REVIVE_TICKS - PLAYER_REVIVE_COST_PER_REVIVE_TICKS * data->timesRevivedSinceRoundStart;
			data->reviveCooldownTicks = ticks < PLAYER_MIN_REVIVE_TICKS ? PLAYER_MIN_REVIVE_TICKS : ticks;
			data->isDead = 1;
		} else if (data->reviveCooldownTicks) {
			--data->reviveCooldownTicks;
		}
		++down;
		int slot = player->LocalPlayerIndex;
		if (data->reviveCooldownTicks)
			sprintf(prompts[slot], "Revive time  %d", 1 + (data->reviveCooldownTicks - 1) / SURVIVAL_TPS);
		else
			sprintf(prompts[slot], "Waiting for next round");
		uiShowPopup(slot, prompts[slot]);
	}
	if (down && !alive && gameGetTime() - state.initializedTime > 5 * TIME_SECOND) {
		state.gameOver = 1;
		gameSetWinner(10, 1);
		gameEnd(4);
		return 0;
	}
	for (int i = 0; i < GAME_MAX_LOCALS; ++i) {
		Player* player = playerGetFromSlot(i);
		survivalPlayer_t* data = localData(player);
		if (data && !data->isDead && !data->playerDeadForTicks)
			updateRescuer(player, data);
	}
	return 1;
}

void installReviveHooks(void)
{
	if (EE_WORD(0x005e2b2c) != 0x0c178b9a || EE_WORD(0x005e2b40) != 0x10600005 ||
	    EE_WORD(0x005e2b48) != 0x0c17dd44 || EE_WORD(0x006219b8) != 0x0c188a32)
		return;
	EE_WORD(0x005e2b2c) = 0x0c000000 | ((u32)onPlayerRespawnStripWeapons >> 2);
	EE_WORD(0x005e2b40) = EE_WORD(0x005e2b48) = 0;
	/* Horizon owns the end condition while the map is running. */
	static const u32 endCalls[] = {0x006219b8, 0x00620f54, 0x00621568, 0x006211a0, 0x006210d8};
	for (int i = 0; i < (int)(sizeof(endCalls) / sizeof(endCalls[0])); ++i)
		if (EE_WORD(endCalls[i]) == 0x0c188a32)
			EE_WORD(endCalls[i]) = 0;
	state.initializedTime = gameGetTime();
}
