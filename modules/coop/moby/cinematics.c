#include "cinematics.h"
#include "../world.h"
#include <librac4/game.h>
#include <librac4/map.h>
#include <librac4/interop.h>
#include <string.h>

#define CINEMATIC_CHANNEL (0x444c434d)
#define CINEMATIC_MAGIC (0x314d4344)
#define CINEMATIC_START (1)
#define CINEMATIC_SKIP (2)
#define CINEMATIC_CHAIN (4)
#define SCENE_SKIP_TEST (0x0002282b)
#define SCENE_SKIP_NO (0x0000282d)
#define SCENE_SKIP_YES (0x24050001)
#define WORD(address) (*(volatile u32*)(address))

typedef struct cinematicPacket {
	/* 0x00 */ u32 magic;
	/* 0x04 */ u32 epoch;
	/* 0x08 */ u32 serial;
	/* 0x0c */ int level;
	/* 0x10 */ int mission;
	/* 0x14 */ int movie;
	/* 0x18 */ int scene;
	/* 0x1c */ u32 flags;
} cinematicPacket_t;

typedef char cinematicPacketSize[(sizeof(cinematicPacket_t) == 0x20) ? 1 : -1];

static int playController(u32 queue);
static int playChain(u32 queue);
static void updateScene(void);

static cinematicPacket_t current;
static const moduleApi_t* api;
static const onlineApi_t* transport;
static int role, level, mission, installed;
static u32 consumed, skipInstruction;

/* Only traced NTSC-U Catacrom call sites are enabled. */
static VariableAddress_t vaMovieQueue = {
#if RAC4_NTSCU
	.Catacrom = 0x0023ff80
#endif
};
static VariableAddress_t vaScene = {
#if RAC4_NTSCU
	.Catacrom = 0x0023c180
#endif
};
static VariableAddress_t vaPlayMovie = {
#if RAC4_NTSCU
	.Catacrom = 0x0051ae08
#endif
};
static VariableAddress_t vaSceneUpdate = {
#if RAC4_NTSCU
	.Catacrom = 0x005e16f8
#endif
};
static VariableAddress_t vaControllerPlayCall = {
#if RAC4_NTSCU
	.Catacrom = 0x003c98bc
#endif
};
static VariableAddress_t vaScenePlayCall = {
#if RAC4_NTSCU
	.Catacrom = 0x005e198c
#endif
};
static VariableAddress_t vaSceneUpdateCalls[3] = {
	{
#if RAC4_NTSCU
		.Catacrom = 0x004e02c0
#endif
	},
	{
#if RAC4_NTSCU
		.Catacrom = 0x004e0d98
#endif
	},
	{
#if RAC4_NTSCU
		.Catacrom = 0x004e0e80
#endif
	}
};

/*
 * NAME : cinematicCall
 * DESCRIPTION : Encode a native JAL instruction.
 * NOTES : Module relocations retain the local destination.
 * ARGS : Function address.
 * RETURN : Encoded instruction.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 cinematicCall(u32 target)
{
	return 0x0c000000 | ((target >> 2) & 0x03ffffff);
}

/*
 * NAME : setSceneSkip
 * DESCRIPTION : Select the guest's native skip decision without changing pad input.
 * NOTES : The native scene updater still performs fade, queue abort and cleanup.
 * ARGS : Native, blocked or host-requested skip instruction.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void setSceneSkip(u32 instruction)
{
	u32 address = GetAddressImmediate(&vaSceneUpdate) + 0x22c;
	if (skipInstruction == instruction || !installed || WORD(address) != skipInstruction)
		return;
	WORD(address) = skipInstruction = instruction;
	api->flushCache(0);
	api->flushCache(2);
}

/*
 * NAME : coopCinematicsReset
 * DESCRIPTION : Restore only scene hooks still owned by this adapter.
 * NOTES : No streaming buffers, queue entries or save flags are restored.
 * ARGS : Loader cache service.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCinematicsReset(const moduleApi_t* loader)
{
	u32 address, native;
	int i;
	if (installed && level == Level) {
		setSceneSkip(SCENE_SKIP_TEST);
		address = GetAddressImmediate(&vaControllerPlayCall);
		native = cinematicCall(GetAddressImmediate(&vaPlayMovie));
		if (WORD(address) == cinematicCall((u32)playController))
			WORD(address) = native;
		address = GetAddressImmediate(&vaScenePlayCall);
		if (WORD(address) == cinematicCall((u32)playChain))
			WORD(address) = native;
		for (i = 0; i < 3; ++i) {
			address = GetAddressImmediate(&vaSceneUpdateCalls[i]);
			if (WORD(address) == cinematicCall((u32)updateScene))
				WORD(address) = cinematicCall(GetAddressImmediate(&vaSceneUpdate));
		}
		loader->flushCache(0);
		loader->flushCache(2);
	}
	memset(&current, 0, sizeof(current));
	installed = role = 0;
	consumed = skipInstruction = 0;
	transport = 0;
}

/*
 * NAME : playScene
 * DESCRIPTION : Follow the host's choice through the local native movie queue.
 * NOTES : MPEG movies pass through; this adapter handles in-engine scenes only.
 * ARGS : Local queue and whether this is an already-ended scene's continuation.
 * RETURN : Native playback request result, or zero while awaiting the host.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int playScene(u32 queue, int chain)
{
	int tail, movie, result;
	u32 native = GetAddressImmediate(&vaPlayMovie);
	if (queue != GetAddressImmediate(&vaMovieQueue) || WORD(queue + 0x60) == 0)
		return ((int (*)(u32))native)(queue);
	tail = WORD(queue + 0x5c);
	if (tail < 0 || tail >= 10 || WORD(queue + 0x60) > 10)
		return 0;
	movie = WORD(queue + 8 + tail * 8);
	if (WORD(queue + 12 + tail * 8) != 1)
		return ((int (*)(u32))native)(queue);
	if (role == ONLINE_JOIN && (!(current.flags & CINEMATIC_START) || current.movie != movie ||
	    current.serial == consumed))
		return 0;
	result = ((int (*)(u32))native)(queue);
	if (result && role == ONLINE_HOST) {
		if (!++current.serial)
			++current.serial;
		current.movie = movie;
		current.scene = -1;
		current.flags = CINEMATIC_START | (chain ? CINEMATIC_CHAIN : 0);
		transport->send(CINEMATIC_CHANNEL, &current, sizeof(current));
	} else if (result && role == ONLINE_JOIN) {
		consumed = current.serial;
	}
	return result;
}

/*
 * NAME : playController
 * DESCRIPTION : Preserve native cinematic-controller setup while waiting for its host event.
 * NOTES : The controller retries naturally and retains its own hero and completion callbacks.
 * ARGS : Local native movie queue.
 * RETURN : Native request result.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int playController(u32 queue)
{
	return playScene(queue, 0);
}

/*
 * NAME : playChain
 * DESCRIPTION : Synchronize a native scene queue continuation.
 * NOTES : The module frame retries continuations whose host event arrives after scene teardown.
 * ARGS : Local native movie queue.
 * RETURN : Native request result.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int playChain(u32 queue)
{
	return playScene(queue, 1);
}

/*
 * NAME : updateScene
 * DESCRIPTION : Keep native scene rendering and let only the host choose to skip.
 * NOTES : Frame, chunk and actor pointers are never copied or advanced over the network.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void updateScene(void)
{
	u32 scene = GetAddressImmediate(&vaScene), serial = current.serial;
	if (role == ONLINE_JOIN)
		setSceneSkip(consumed == serial && current.scene == (int)WORD(scene + 0x70) &&
		    (current.flags & CINEMATIC_SKIP) ? SCENE_SKIP_YES : SCENE_SKIP_NO);
	else if (role == ONLINE_HOST && current.flags & CINEMATIC_START)
		current.scene = WORD(scene + 0x70);
	((void (*)(void))GetAddressImmediate(&vaSceneUpdate))();
	if (role == ONLINE_HOST && serial == current.serial && current.flags & CINEMATIC_START &&
	    *(u8*)(GetAddressImmediate(&vaMovieQueue) + 0x64))
		current.flags |= CINEMATIC_SKIP;
}

/*
 * NAME : coopCinematicsUpdate
 * DESCRIPTION : Maintain guarded scene hooks and repeat the current host scene event.
 * NOTES : Initial Catacrom prototype requires matching native queues on both peers.
 * ARGS : Loader, optional transport and enable flag.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCinematicsUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled)
{
	cinematicPacket_t packet;
	u32 native, address, now;
	int i, bytes, nextRole = online ? online->role() : 0;
	if (!enabled || loader->context != DL_CONTEXT_CAMPAIGN || !nextRole || Level != 22 || Mission->Loading) {
		coopCinematicsReset(loader);
		return;
	}
	if (role != nextRole || level != Level || mission != Mission->ActiveMission) {
		coopCinematicsReset(loader);
		role = nextRole;
		level = Level;
		mission = Mission->ActiveMission;
		api = loader;
		transport = online;
		__asm__ volatile("mfc0 %0, $9" : "=r"(now));
		current.magic = CINEMATIC_MAGIC;
		current.epoch = role == ONLINE_HOST ? now | 1 : 0;
		current.level = level;
		current.mission = mission;
	}
	if (!installed) {
		if (!coopWorldReady())
			return;
		native = cinematicCall(GetAddressImmediate(&vaPlayMovie));
		if (WORD(GetAddressImmediate(&vaControllerPlayCall)) != native ||
		    WORD(GetAddressImmediate(&vaScenePlayCall)) != native ||
		    WORD(GetAddressImmediate(&vaSceneUpdate) + 0x22c) != SCENE_SKIP_TEST)
			return;
		for (i = 0; i < 3; ++i)
			if (WORD(GetAddressImmediate(&vaSceneUpdateCalls[i])) != cinematicCall(GetAddressImmediate(&vaSceneUpdate)))
				return;
		WORD(GetAddressImmediate(&vaControllerPlayCall)) = cinematicCall((u32)playController);
		WORD(GetAddressImmediate(&vaScenePlayCall)) = cinematicCall((u32)playChain);
		for (i = 0; i < 3; ++i)
			WORD(GetAddressImmediate(&vaSceneUpdateCalls[i])) = cinematicCall((u32)updateScene);
		installed = 1;
		skipInstruction = SCENE_SKIP_TEST;
		loader->flushCache(0);
		loader->flushCache(2);
	}
	if (role == ONLINE_HOST) {
		if (current.serial)
			online->send(CINEMATIC_CHANNEL, &current, sizeof(current));
		return;
	}
	bytes = online->receive(CINEMATIC_CHANNEL, &packet, sizeof(packet));
	if (bytes == sizeof(packet) && packet.magic == CINEMATIC_MAGIC && packet.epoch && packet.serial &&
	    packet.level == level && packet.mission == mission && packet.movie >= 100 && packet.movie < 1024 &&
	    packet.scene >= -1 && packet.scene < 1024 && (packet.flags & CINEMATIC_START) &&
	    !(packet.flags & ~(CINEMATIC_START | CINEMATIC_SKIP | CINEMATIC_CHAIN)) &&
	    (!current.epoch || packet.epoch == current.epoch) &&
	    (!current.serial || (int)(packet.serial - current.serial) >= 0))
		current = packet;
	/* A scene's end path cannot retry after it has returned to normal mode. */
	address = GetAddressImmediate(&vaCoopGameMode);
	if ((current.flags & CINEMATIC_CHAIN) && consumed != current.serial &&
	    address && WORD(address) == GAME_MODE_NORMAL)
		playChain(GetAddressImmediate(&vaMovieQueue));
}
