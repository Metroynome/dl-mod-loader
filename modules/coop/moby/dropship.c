#include "dropship.h"
#include <librac4/game.h>
#include <librac4/map.h>
#include <librac4/moby.h>
#include <string.h>

#define DROPSHIP_CONTROLLERS (16)
#define WORD(address) (*(volatile u32*)(address))

typedef struct dropshipController {
	/* 0x00 */ u32 moby;
	/* 0x04 */ u32 original;
	/* 0x08 */ s16 uid;
	/* 0x0a */ u8 generation;
	/* 0x0b */ u8 reserved;
} dropshipController_t;

static void updateController(void* pointer);

static dropshipController_t controllers[DROPSHIP_CONTROLLERS];
static int count, level, mission;

/*
 * NAME : dropshipIsClass
 * DESCRIPTION : Identify the visible DreadZone dropship actor.
 * NOTES : Its separate 0x2090 controller is not another ship or enemy body.
 * ARGS : Native class ID.
 * RETURN : Nonzero for a dropship.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int dropshipIsClass(u16 oClass)
{
	return oClass == MOBY_ID_ENEMY_DREADZONE_DROPSHIP;
}

/*
 * NAME : dropshipReady
 * DESCRIPTION : Keep the native actor initializer intact before binding presentation.
 * NOTES : Catacrom state zero binds the actor controller and advances to state one.
 * ARGS : Validated local ship.
 * RETURN : Nonzero after native initialization.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int dropshipReady(u32 moby)
{
	return *(s8*)(moby + 0x20) > 0;
}

/*
 * NAME : controllerLive
 * DESCRIPTION : Validate a locally tracked actor-controller lifetime.
 * NOTES : Network messages never supply controller pointers.
 * ARGS : Saved callback owner and current pool bounds.
 * RETURN : Nonzero for the same live controller.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int controllerLive(const dropshipController_t* controller, u32 start, u32 end)
{
	u32 moby = controller->moby;
	return moby >= start && moby < end && !((moby - start) & 255) &&
	    *(u16*)(moby + 0xbc) == MOBY_ID_ENEMY_ACTOR_AI_CONTROL &&
	    *(s16*)(moby + 0xb2) == controller->uid && *(u8*)(moby + 0x2d) == controller->generation &&
	    *(s8*)(moby + 0x20) >= 0;
}

/*
 * NAME : replicatedActor
 * DESCRIPTION : Resolve the controller's locally bound dropship.
 * NOTES : The native actor interface stores the actor at PVar+0x170.
 * ARGS : Validated controller and current pool bounds.
 * RETURN : Bound replicated dropship, or zero for unrelated/uninitialized controllers.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 replicatedActor(u32 controller, u32 start, u32 end)
{
	u32 vars = WORD(controller + 0xac), actor;
	if (vars < 0x00100000 || vars > 0x01fffe84)
		return 0;
	actor = WORD(vars + 0x170);
	if (actor < start || actor >= end || ((actor - start) & 255) ||
	    !dropshipIsClass(*(u16*)(actor + 0xbc)) || !coopObjectsOwns(actor))
		return 0;
	return actor;
}

/*
 * NAME : updateController
 * DESCRIPTION : Stop guest flight AI only while it controls a replicated dropship.
 * NOTES : Host AI, unrelated actors and uninitialized controller setup stay native.
 * ARGS : Native controller instance.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void updateController(void* pointer)
{
	u32 start, end, moby = (u32)pointer;
	int i;
	if (!coopObjectsBounds(&start, &end))
		return;
	for (i = 0; i < count; ++i) {
		if (controllers[i].moby != moby || !controllerLive(&controllers[i], start, end))
			continue;
		if (!replicatedActor(moby, start, end))
			((void (*)(void*))controllers[i].original)(pointer);
		return;
	}
}

/*
 * NAME : dropshipReset
 * DESCRIPTION : Restore flight callbacks still owned by this adapter.
 * NOTES : Recycled slots and callbacks installed by another owner are left alone.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void dropshipReset(void)
{
	u32 start, end;
	int i;
	if (level == Level && mission == Mission->ActiveMission && coopObjectsBounds(&start, &end))
		for (i = 0; i < count; ++i)
			if (controllerLive(&controllers[i], start, end) &&
			    WORD(controllers[i].moby + 0xa8) == (u32)updateController)
				WORD(controllers[i].moby + 0xa8) = controllers[i].original;
	memset(controllers, 0, sizeof(controllers));
	count = 0;
}

/*
 * NAME : dropshipUpdate
 * DESCRIPTION : Find guest flight controllers linked to authoritative dropships.
 * NOTES : The existing registry owns ship movement, animation and departure visibility.
 * ARGS : Loader, optional transport and module enable flag.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void dropshipUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled)
{
	u32 start, end, moby, original;
	int i;
	if (!enabled || loader->context != DL_CONTEXT_CAMPAIGN || !online || online->role() != ONLINE_JOIN ||
	    Level != 22 || Mission->Loading) {
		dropshipReset();
		return;
	}
	if (level != Level || mission != Mission->ActiveMission) {
		dropshipReset();
		level = Level;
		mission = Mission->ActiveMission;
	}
	if (!coopObjectsBounds(&start, &end))
		return;
	for (moby = start; moby < end && count < DROPSHIP_CONTROLLERS; moby += 0x100) {
		if (*(u16*)(moby + 0xbc) != MOBY_ID_ENEMY_ACTOR_AI_CONTROL || *(s8*)(moby + 0x20) < 0 ||
		    !replicatedActor(moby, start, end))
			continue;
		for (i = 0; i < count; ++i)
			if (controllers[i].moby == moby && controllerLive(&controllers[i], start, end))
				break;
		if (i < count)
			continue;
		original = WORD(moby + 0xa8);
		if (original < 0x00100000 || original >= 0x02000000 || original == (u32)updateController)
			continue;
		controllers[count].moby = moby;
		controllers[count].original = original;
		controllers[count].uid = *(s16*)(moby + 0xb2);
		controllers[count].generation = *(u8*)(moby + 0x2d);
		++count;
		WORD(moby + 0xa8) = (u32)updateController;
	}
}
