#include "controllers.h"
#include "../world.h"
#include <librac4/moby.h>
#include <librac4/game.h>
#include <librac4/map.h>
#include <librac4/interop.h>
#include <string.h>

#define CONTROLLER_CHANNEL (0x444c4343)
#define CONTROLLER_MAGIC (0x31434344)
#define CONTROLLER_LIMIT (64)
#define CONTROLLER_REFRESH (36864000)
#define WORD(address) (*(volatile u32*)(address))

typedef struct controllerPacket {
	/* 0x00 */ u32 magic;
	/* 0x04 */ u32 epoch;
	/* 0x08 */ int level;
	/* 0x0c */ int mission;
	/* 0x10 */ u32 sequence;
	/* 0x14 */ s16 uid;
	/* 0x16 */ u16 oClass;
	/* 0x18 */ s8 state;
	/* 0x19 */ u8 reserved[3];
	/* 0x1c */ int timer;
	/* 0x20 */ int stagger;
} controllerPacket_t;

typedef struct controllerReplica {
	/* 0x00 */ u32 moby;
	/* 0x04 */ u32 original;
	/* 0x08 */ u32 lastSent;
	/* 0x0c */ u32 sequence;
	/* 0x10 */ s16 uid;
	/* 0x12 */ u16 oClass;
	/* 0x14 */ u8 generation;
	/* 0x15 */ u8 received;
	/* 0x16 */ u8 timerDirty;
	/* 0x17 */ u8 reserved;
	/* 0x18 */ int state;
	/* 0x1c */ int timer;
	/* 0x20 */ int stagger;
} controllerReplica_t;

typedef char controllerPacketSize[(sizeof(controllerPacket_t) == 0x24) ? 1 : -1];
typedef char controllerReplicaSize[(sizeof(controllerReplica_t) == 0x24) ? 1 : -1];

static void controllerUpdate(void* pointer);

static controllerReplica_t controllers[CONTROLLER_LIMIT];
static int role, level, mission, count, cursor;
static u32 epoch, sequence;

/*
 * NAME : controllerClass
 * DESCRIPTION : Select controllers whose scalar fields and transitions were traced.
 * NOTES : Wave spawns remain owned by the encounter replay backend.
 * ARGS : Native class ID.
 * RETURN : Nonzero for a supported controller.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int controllerClass(u16 oClass)
{
	return oClass == MOBY_ID_CATACROM_ENEMY_WAVE_PYLON ||
	    oClass == MOBY_ID_TRIGGERED_OBJECTIVE_MARKER || oClass == MOBY_ID_BIG_BOX;
}

/*
 * NAME : controllerLive
 * DESCRIPTION : Validate a locally owned callback and variable block.
 * NOTES : Network packets contain no native addresses.
 * ARGS : Replica and current pool bounds.
 * RETURN : Nonzero for the original native lifetime.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int controllerLive(const controllerReplica_t* replica, u32 start, u32 end)
{
	u32 moby = replica->moby, vars;
	if (moby < start || moby >= end || ((moby - start) & 255) ||
	    *(u16*)(moby + 0xbc) != replica->oClass || *(s16*)(moby + 0xb2) != replica->uid ||
	    *(u8*)(moby + 0x2d) != replica->generation || *(s8*)(moby + 0x20) < 0)
		return 0;
	vars = WORD(moby + 0xac);
	return vars >= 0x00100000 && vars <= 0x01fffe10;
}

/*
 * NAME : coopControllersReset
 * DESCRIPTION : Release controller callbacks still owned by this session.
 * NOTES : Native completion side effects are not rolled back.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopControllersReset(void)
{
	u32 start, end;
	int i;
	if (level == Level && mission == Mission->ActiveMission && coopObjectsBounds(&start, &end)) {
		for (i = 0; i < count; ++i)
			if (controllerLive(&controllers[i], start, end) && controllers[i].original &&
			    WORD(controllers[i].moby + 0xa8) == (u32)controllerUpdate)
				WORD(controllers[i].moby + 0xa8) = controllers[i].original;
	}
	memset(controllers, 0, sizeof(controllers));
	role = count = cursor = 0;
	epoch = sequence = 0;
}

/*
 * NAME : controllerUpdate
 * DESCRIPTION : Replay native controller actions behind the host's progression gate.
 * NOTES : Pylon state 3 must run locally; it deletes linked objects and reports completion.
 * ARGS : Local controller supplied by the native update pass.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void controllerUpdate(void* pointer)
{
	u32 moby = (u32)pointer, start, end, vars;
	int i, state;
	if (!coopObjectsBounds(&start, &end))
		return;
	for (i = 0; i < count; ++i) {
		controllerReplica_t* replica = &controllers[i];
		if (replica->moby != moby || !controllerLive(replica, start, end))
			continue;
		state = *(s8*)(moby + 0x20);
		vars = WORD(moby + 0xac);
		if (!replica->received)
			return;
		if (replica->oClass == MOBY_ID_CATACROM_ENEMY_WAVE_PYLON) {
			if (state == 1) {
				if (replica->state < 2)
					return;
				mobySetState((Moby*)moby, 2, -1);
			} else if (state == 2 && (*(u8*)(moby + 0xbe) & 1)) {
				/* Keep native entry sound/setup, then follow the authoritative countdown. */
				if (replica->state >= 3)
					WORD(vars + 0x6c) = 1;
				else if (replica->timerDirty || (int)WORD(vars + 0x6c) < 2)
					WORD(vars + 0x6c) = replica->timerDirty && replica->timer > 1 ? replica->timer : 2;
				replica->timerDirty = 0;
			}
		} else if (replica->oClass == MOBY_ID_TRIGGERED_OBJECTIVE_MARKER) {
			*(u8*)(moby + 0xbe) = (*(u8*)(moby + 0xbe) & ~4) | (replica->state >= 2 ? 4 : 0);
		}
		((void (*)(void*))replica->original)(pointer);
		return;
	}
}

/*
 * NAME : controllerDiscover
 * DESCRIPTION : Bind placed controllers by class, UID and native generation.
 * NOTES : A duplicate UID/class is rejected when receiving a snapshot.
 * ARGS : Current pool bounds.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void controllerDiscover(u32 start, u32 end)
{
	u32 moby, original;
	int i;
	for (moby = start; moby < end && count < CONTROLLER_LIMIT; moby += 0x100) {
		controllerReplica_t next;
		if (!controllerClass(*(u16*)(moby + 0xbc)) || *(s16*)(moby + 0xb2) < 0)
			continue;
		for (i = 0; i < count; ++i)
			if (controllers[i].moby == moby && controllerLive(&controllers[i], start, end))
				break;
		if (i != count)
			continue;
		memset(&next, 0, sizeof(next));
		next.moby = moby;
		next.uid = *(s16*)(moby + 0xb2);
		next.oClass = *(u16*)(moby + 0xbc);
		next.generation = *(u8*)(moby + 0x2d);
		original = WORD(moby + 0xa8);
		if (!controllerLive(&next, start, end) || original < 0x00100000 || original >= 0x02000000 ||
		    original == (u32)controllerUpdate)
			continue;
		next.original = original;
		controllers[count++] = next;
		/* GC_Wave's moby callback only initializes it, then disables its own updates.
		 * The global encounter controller owns subsequent wave processing. */
		if (role == ONLINE_JOIN && next.oClass != MOBY_ID_BIG_BOX)
			WORD(moby + 0xa8) = (u32)controllerUpdate;
	}
}

/*
 * NAME : coopControllersUpdate
 * DESCRIPTION : Send bounded controller state and timing snapshots from the host.
 * NOTES : Experimental Catacrom support; snapshots never copy PVars or native pointers.
 * ARGS : Loader, optional transport and enable flag.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopControllersUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled)
{
	controllerPacket_t packet;
	u32 start, end, vars, now;
	int nextRole = online ? online->role() : 0, bytes, i, match;
	if (!enabled || loader->context != DL_CONTEXT_CAMPAIGN || !nextRole || Level != 22 || Mission->Loading) {
		coopControllersReset();
		return;
	}
	if (role != nextRole || level != Level || mission != Mission->ActiveMission) {
		coopControllersReset();
		role = nextRole;
		level = Level;
		mission = Mission->ActiveMission;
		__asm__ volatile("mfc0 %0, $9" : "=r"(epoch));
		epoch = role == ONLINE_HOST ? epoch | 1 : 0;
	}
	if (!coopWorldReady() || !coopObjectsBounds(&start, &end))
		return;
	controllerDiscover(start, end);
	bytes = online->receive(CONTROLLER_CHANNEL, &packet, sizeof(packet));
	if (role == ONLINE_JOIN && bytes == sizeof(packet) && packet.magic == CONTROLLER_MAGIC && packet.epoch &&
	    packet.level == level && packet.mission == mission && packet.sequence && packet.uid >= 0 &&
	    controllerClass(packet.oClass) && packet.state >= 0 && !packet.reserved[0] &&
	    !packet.reserved[1] && !packet.reserved[2] && packet.timer >= -1 && packet.timer <= 360000 &&
	    packet.stagger >= -1 && packet.stagger <= 32767) {
		if (!epoch)
			epoch = packet.epoch;
		match = -1;
		for (i = 0; i < count; ++i) {
			if (controllers[i].uid != packet.uid || controllers[i].oClass != packet.oClass ||
			    !controllerLive(&controllers[i], start, end))
				continue;
			if (match >= 0)
				return;
			match = i;
		}
		if (packet.epoch == epoch && match >= 0 &&
		    (!controllers[match].sequence || (int)(packet.sequence - controllers[match].sequence) > 0)) {
			controllers[match].state = packet.state;
			controllers[match].timer = packet.timer;
			controllers[match].stagger = packet.stagger;
			controllers[match].sequence = packet.sequence;
			controllers[match].received = 1;
			controllers[match].timerDirty = 1;
			if (packet.oClass == MOBY_ID_BIG_BOX && (*(u16*)(controllers[match].moby + 0x34) & 1)) {
				/* Scalar timers only; native initialization and wave links stay untouched. */
				vars = WORD(controllers[match].moby + 0xac);
				WORD(vars + 0x19c) = packet.timer;
				*(s16*)(vars + 0x1a2) = packet.stagger;
				controllers[match].timerDirty = 0;
			}
		}
	}
	if (role != ONLINE_HOST)
		return;
	__asm__ volatile("mfc0 %0, $9" : "=r"(now));
	for (i = 0; i < count; ++i) {
		controllerReplica_t* replica = &controllers[cursor++];
		if (cursor >= count)
			cursor = 0;
		if (!controllerLive(replica, start, end))
			continue;
		vars = WORD(replica->moby + 0xac);
		memset(&packet, 0, sizeof(packet));
		packet.state = *(s8*)(replica->moby + 0x20);
		if (replica->oClass == MOBY_ID_BIG_BOX && !(*(u16*)(replica->moby + 0x34) & 1))
			continue;
		if (replica->oClass == MOBY_ID_CATACROM_ENEMY_WAVE_PYLON && packet.state == 2)
			packet.timer = (int)WORD(vars + 0x6c);
		else if (replica->oClass == MOBY_ID_BIG_BOX) {
			packet.timer = (int)WORD(vars + 0x19c);
			packet.stagger = *(s16*)(vars + 0x1a2);
		}
		if (replica->lastSent && now - replica->lastSent < CONTROLLER_REFRESH &&
		    replica->state == packet.state && replica->timer == packet.timer && replica->stagger == packet.stagger)
			continue;
		packet.magic = CONTROLLER_MAGIC;
		packet.epoch = epoch;
		packet.level = level;
		packet.mission = mission;
		packet.uid = replica->uid;
		packet.oClass = replica->oClass;
		packet.sequence = ++sequence ? sequence : ++sequence;
		if (!online->sendEvent(CONTROLLER_CHANNEL, &packet, sizeof(packet))) {
			replica->lastSent = now;
			replica->state = packet.state;
			replica->timer = packet.timer;
			replica->stagger = packet.stagger;
		}
		return;
	}
}
