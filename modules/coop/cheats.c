#include "cheats.h"
#include "moby/objects.h"
#include "world.h"
#include <librac4/game.h>
#include <librac4/map.h>
#include <librac4/moby.h>
#include <librac4/player.h>
#include <string.h>

#define DISTANCE_LIMIT (16)
#define UNLIMITED_DISTANCE (0x47800000)
#define WORD(address) (*(volatile u32*)(address))

typedef struct distanceController {
	/* 0x00 */ u32 moby;
	/* 0x04 */ u32 vars;
	/* 0x08 */ u32 distance;
	/* 0x0c */ s16 uid;
	/* 0x0e */ u8 generation;
	/* 0x0f */ u8 reserved;
} distanceController_t;

static distanceController_t controllers[DISTANCE_LIMIT];
static int count, level, mission, unlimitedDistance, remoteDistance;
static int infiniteHealth, remoteHealth;

/*
 * NAME : distanceLive
 * DESCRIPTION : Validate the native separation-controller lifetime before restoring its limit.
 * NOTES : No callback or native state is replaced.
 * ARGS : Saved controller and current pool bounds.
 * RETURN : Nonzero for the same live instance and variable block.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int distanceLive(const distanceController_t* controller, u32 start, u32 end)
{
	u32 moby = controller->moby;
	return moby >= start && moby < end && !((moby - start) & 255) &&
	    *(u16*)(moby + 0xbc) == MOBY_ID_COOP_PLAYER_SEPARATION_LIMIT &&
	    *(s16*)(moby + 0xb2) == controller->uid && *(u8*)(moby + 0x2d) == controller->generation &&
	    *(s8*)(moby + 0x20) >= 0 && WORD(moby + 0xac) == controller->vars;
}

/*
 * NAME : coopCheatsReset
 * DESCRIPTION : Restore distance limits still owned by this module.
 * NOTES : The host's menu choice survives mission changes for this module session.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCheatsReset(void)
{
	u32 start, end;
	int i;
	if (level == Level && mission == Mission->ActiveMission && coopObjectsBounds(&start, &end))
		for (i = 0; i < count; ++i)
			if (distanceLive(&controllers[i], start, end) && WORD(controllers[i].vars) == UNLIMITED_DISTANCE)
				WORD(controllers[i].vars) = controllers[i].distance;
	memset(controllers, 0, sizeof(controllers));
	count = 0;
}

/*
 * NAME : coopCheatsUnlimitedDistance
 * DESCRIPTION : Read the host's distance-cheat selection.
 * NOTES : The guest receives this selection through the existing world snapshot.
 * ARGS :
 * RETURN : Nonzero when selected.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int coopCheatsUnlimitedDistance(void)
{
	return unlimitedDistance;
}

/*
 * NAME : coopCheatsSetUnlimitedDistance
 * DESCRIPTION : Change the host's session-only distance option.
 * NOTES : The host-only pause page owns access to this setter.
 * ARGS : New enabled state.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCheatsSetUnlimitedDistance(int enabled)
{
	unlimitedDistance = enabled != 0;
}

/*
 * NAME : coopCheatsInfiniteHealth
 * DESCRIPTION : Read the host's infinite-health selection.
 * NOTES : Session-only, shared with both players.
 * ARGS :
 * RETURN : Nonzero when selected.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int coopCheatsInfiniteHealth(void)
{
	return infiniteHealth;
}

/*
 * NAME : coopCheatsSetInfiniteHealth
 * DESCRIPTION : Change the host's session-only health option.
 * NOTES : No campaign save or native cheat setting is changed.
 * ARGS : New enabled state.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCheatsSetInfiniteHealth(int enabled)
{
	infiniteHealth = enabled != 0;
}

/*
 * NAME : coopCheatsSetRemote
 * DESCRIPTION : Receive host cheats without changing the guest's own host defaults.
 * NOTES : Called only after validating the host world snapshot.
 * ARGS : Host distance and health enabled states.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCheatsSetRemote(int distance, int health)
{
	remoteDistance = distance != 0;
	remoteHealth = health != 0;
}

/*
 * NAME : coopCheatsUpdate
 * DESCRIPTION : Apply shared host cheats to living players and separation controllers.
 * NOTES : Respawns and mission-area warps stay native.
 * ARGS : Loader, optional transport and module enable flag.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCheatsUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled)
{
	u32 start, end, moby, vars;
	int i, role = online ? online->role() : 0;
	if (enabled && loader->context == DL_CONTEXT_CAMPAIGN && role && coopWorldReady() &&
	    (role == ONLINE_HOST ? infiniteHealth : remoteHealth)) {
		u32 heroes = GetAddressImmediate(&vaCoopPlayers);
		for (i = 0; heroes && i < 2; ++i) {
			u32 hero = WORD(heroes + i * 4);
			float maximum;
			if (hero < 0x00100000 || hero > 0x01ffd000 || WORD(hero + 0x2f10) != (u32)i)
				continue;
			maximum = *(float*)(hero + 0x2f24);
			/* Preserve native death/respawn and transition handling. */
			if (!(maximum > 0 && maximum <= 1000000) || !(*(float*)(hero + 0x2e20) > 0))
				continue;
			*(float*)(hero + 0x2e20) = maximum;
			/* Native post-hit grace expires normally after switching the cheat off. */
			if (*(s16*)(hero + 0x039c) < 2)
				*(s16*)(hero + 0x039c) = 2;
		}
	}
	if (!enabled || loader->context != DL_CONTEXT_CAMPAIGN || !role ||
	    (role == ONLINE_HOST ? !unlimitedDistance : !remoteDistance) || Mission->Loading) {
		coopCheatsReset();
		if (!role)
			remoteDistance = remoteHealth = 0;
		return;
	}
	if (level != Level || mission != Mission->ActiveMission) {
		coopCheatsReset();
		level = Level;
		mission = Mission->ActiveMission;
	}
	if ((Level != 21 && Level != 22) || !coopObjectsBounds(&start, &end))
		return;
	for (moby = start; moby < end && count < DISTANCE_LIMIT; moby += 0x100) {
		if (*(u16*)(moby + 0xbc) != MOBY_ID_COOP_PLAYER_SEPARATION_LIMIT || *(s8*)(moby + 0x20) < 0)
			continue;
		vars = WORD(moby + 0xac);
		if (vars < 0x00100000 || vars > 0x01fffffc)
			continue;
		for (i = 0; i < count; ++i)
			if (controllers[i].moby == moby && distanceLive(&controllers[i], start, end))
				break;
		if (i < count)
			continue;
		controllers[count].moby = moby;
		controllers[count].vars = vars;
		controllers[count].distance = WORD(vars);
		controllers[count].uid = *(s16*)(moby + 0xb2);
		controllers[count].generation = *(u8*)(moby + 0x2d);
		++count;
		/* 65536 units exceeds the playable coordinate range without using infinity. */
		WORD(vars) = UNLIMITED_DISTANCE;
	}
}
