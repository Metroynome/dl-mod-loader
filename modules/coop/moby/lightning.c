#include "lightning.h"
#include "../world.h"
#include <librac4/moby.h>
#include <librac4/game.h>
#include <librac4/map.h>
#include <librac4/math.h>
#include <librac4/interop.h>
#include <string.h>

#define LIGHTNING_CHANNEL (0x444c434c)
#define LIGHTNING_MAGIC (0x314c4344)
#define LIGHTNING_LIMIT (32)
#define LIGHTNING_TIMEOUT (294912000)
#define WORD(address) (*(volatile u32*)(address))

typedef struct lightningPacket {
	/* 0x00 */ u32 magic;
	/* 0x04 */ u32 epoch;
	/* 0x08 */ u32 sequence;
	/* 0x0c */ u32 lifetime;
	/* 0x10 */ int level;
	/* 0x14 */ int mission;
	/* 0x18 */ u16 slot;
	/* 0x1a */ u8 strands;
	/* 0x1b */ u8 active;
	/* 0x1c */ s16 frames;
	/* 0x1e */ u16 reserved;
	/* 0x20 */ u32 color;
	/* 0x24 */ float start[3];
	/* 0x30 */ float end[3];
} lightningPacket_t;

typedef struct lightningReplica {
	/* 0x00 */ lightningPacket_t packet;
	/* 0x3c */ u32 moby;
	/* 0x40 */ u32 time;
	/* 0x44 */ u8 generation;
	/* 0x45 */ u8 pending;
	/* 0x46 */ u16 reserved;
} lightningReplica_t;

typedef u32 (*lightningFactory_t)(const float*, const float*, int, int, int, const void*, u32, u32, int);
typedef u32 (*lightningCustomFactory_t)(const void*, const float*, const float*);

typedef char lightningPacketSize[(sizeof(lightningPacket_t) == 0x3c) ? 1 : -1];
typedef char lightningReplicaSize[(sizeof(lightningReplica_t) == 0x48) ? 1 : -1];

static u32 createLightning(const float* start, const float* end, int frames, int strands,
	int contact, const void* style, u32 first, u32 second, int color);
static u32 createCustomLightning(const void* params, const float* start, const float* end);

static lightningReplica_t effects[LIGHTNING_LIMIT];
static u32 epoch, sequence, lifetime;
static int role, level, mission, installed, cursor;

/* The class's interface table, not an instruction patch. */
static VariableAddress_t vaLightningInterface = {
#if RAC4_NTSCU
	.Catacrom = 0x00220c30
#endif
};

static VariableAddress_t vaLightningCreate = {
#if RAC4_NTSCU
	.Catacrom = 0x003dd690
#endif
};

static VariableAddress_t vaLightningCustomCreate = {
#if RAC4_NTSCU
	.Catacrom = 0x003dd800
#endif
};

/*
 * NAME : lightningTicks
 * DESCRIPTION : Read the wrapping clock for effect expiry.
 * NOTES :
 * ARGS :
 * RETURN : EE Count ticks.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 lightningTicks(void)
{
	u32 now;
	__asm__ volatile("mfc0 %0, $9" : "=r"(now));
	return now;
}

/*
 * NAME : lightningLive
 * DESCRIPTION : Check a tracked effect before following its local variables.
 * NOTES : Pool identity and generation protect reused native slots.
 * ARGS : Local replica and pool bounds.
 * RETURN : Nonzero for the same live effect.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int lightningLive(const lightningReplica_t* effect, u32 start, u32 end)
{
	u32 moby = effect->moby, vars;
	if (!moby || moby < start || moby >= end || ((moby - start) & 255) ||
	    *(u16*)(moby + 0xbc) != MOBY_ID_EFFECT_TWO_POINT_LIGHTNING ||
	    *(u8*)(moby + 0x2d) != effect->generation || *(s8*)(moby + 0x20) < 0)
		return 0;
	vars = WORD(moby + 0xac);
	return vars >= 0x00100000 && vars <= 0x01fffb80;
}

/*
 * NAME : captureLightning
 * DESCRIPTION : Read initialized native world endpoints and scalar effect settings.
 * NOTES : Endpoint positions are FXU_CubicLineEndPoint+0x10, not private pointers on the wire.
 * ARGS : Tracked effect and validated pool bounds.
 * RETURN : Nonzero for a complete initialized snapshot.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int captureLightning(lightningReplica_t* effect, u32 start, u32 end)
{
	u32 vars, first, second;
	int i;
	if (!lightningLive(effect, start, end))
		return 0;
	vars = WORD(effect->moby + 0xac);
	first = WORD(vars + 0x50);
	second = WORD(vars + 0x54);
	if (first < 0x00100000 || first > 0x01ffffc0 || second < 0x00100000 || second > 0x01ffffc0)
		return 0;
	for (i = 0; i < 3; ++i) {
		float a = ((float*)(first + 0x10))[i], b = ((float*)(second + 0x10))[i];
		if (!(a >= 0 && a <= 1024) || !(b >= 0 && b <= 1024))
			return 0;
		effect->packet.start[i] = a;
		effect->packet.end[i] = b;
	}
	effect->packet.strands = *(u8*)(vars + 4);
	if (!effect->packet.strands || effect->packet.strands > 7)
		return 0;
	effect->packet.color = WORD(vars + 0x1c);
	effect->packet.frames = *(s8*)(effect->moby + 0x20) == 1 ? *(s16*)vars : *(s16*)(vars + 2);
	if (effect->packet.frames < 0)
		effect->packet.frames = 0;
	effect->packet.active = (*(u8*)(effect->moby + 0xbe) & 4) != 0 && *(s8*)(effect->moby + 0x20) < 4;
	return 1;
}

/*
 * NAME : trackLightning
 * DESCRIPTION : Retain a newly created host effect even if its native life is brief.
 * NOTES : Lifetime serials distinguish reused effect and registry slots.
 * ARGS : Local native effect returned by its factory.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void trackLightning(u32 moby)
{
	u32 start, end;
	int i;
	if (!moby || !coopObjectsBounds(&start, &end))
		return;
	for (i = 0; i < LIGHTNING_LIMIT; ++i)
		if (effects[i].moby == moby && lightningLive(&effects[i], start, end))
			return;
	for (i = 0; i < LIGHTNING_LIMIT; ++i) {
		lightningReplica_t next;
		if (effects[i].pending || lightningLive(&effects[i], start, end))
			continue;
		memset(&next, 0, sizeof(next));
		next.moby = moby;
		if (moby < start || moby >= end || ((moby - start) & 255))
			return;
		next.generation = *(u8*)(moby + 0x2d);
		if (!captureLightning(&next, start, end))
			return;
		next.packet.lifetime = ++lifetime ? lifetime : ++lifetime;
		next.pending = 1;
		effects[i] = next;
		return;
	}
}

/*
 * NAME : createLightning
 * DESCRIPTION : Preserve the native factory while recording the host's effect creation.
 * NOTES : Guest gameplay effects come from host snapshots; cinematic-local effects stay native.
 * ARGS : Unmodified native factory arguments.
 * RETURN : Created local moby or zero for a suppressed guest creation.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 createLightning(const float* start, const float* end, int frames, int strands,
	int contact, const void* style, u32 first, u32 second, int color)
{
	u32 moby;
	if (role == ONLINE_JOIN && coopWorldReady())
		return 0;
	moby = ((lightningFactory_t)GetAddressImmediate(&vaLightningCreate))(start, end, frames,
		strands, contact, style, first, second, color);
	if (role == ONLINE_HOST && coopWorldReady())
		trackLightning(moby);
	return moby;
}

/*
 * NAME : createCustomLightning
 * DESCRIPTION : Observe the second native two-point factory without serializing its parameter pointers.
 * NOTES : Remote presentation uses the native default lightning style.
 * ARGS : Native parameter block and endpoints.
 * RETURN : Local native effect or zero for guest gameplay creation.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 createCustomLightning(const void* params, const float* start, const float* end)
{
	u32 moby;
	if (role == ONLINE_JOIN && coopWorldReady())
		return 0;
	moby = ((lightningCustomFactory_t)GetAddressImmediate(&vaLightningCustomCreate))(params, start, end);
	if (role == ONLINE_HOST && coopWorldReady())
		trackLightning(moby);
	return moby;
}

/*
 * NAME : coopLightningReset
 * DESCRIPTION : Restore interface entries and let native guest effects fade out safely.
 * NOTES : Guest effects use native style storage and keep no module-owned callback or pointer.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopLightningReset(void)
{
	u32 table = GetAddressImmediate(&vaLightningInterface), start, end;
	int i;
	if (installed && level == Level && table) {
		if (WORD(table) == (u32)createLightning)
			WORD(table) = GetAddressImmediate(&vaLightningCreate);
		if (WORD(table + 4) == (u32)createCustomLightning)
			WORD(table + 4) = GetAddressImmediate(&vaLightningCustomCreate);
	}
	if (role == ONLINE_JOIN && level == Level && mission == Mission->ActiveMission && coopObjectsBounds(&start, &end))
		for (i = 0; i < LIGHTNING_LIMIT; ++i)
			if (lightningLive(&effects[i], start, end))
				*(u8*)(effects[i].moby + 0xbe) &= ~4;
	memset(effects, 0, sizeof(effects));
	role = installed = cursor = 0;
	epoch = sequence = lifetime = 0;
}

/*
 * NAME : presentLightning
 * DESCRIPTION : Create or refresh a guest-native effect at authoritative world endpoints.
 * NOTES : The factory receives aligned vectors and no host pointer or module-owned style.
 * ARGS : Replica, validated snapshot and local pool bounds.
 * RETURN : Nonzero after applying the snapshot.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int presentLightning(lightningReplica_t* effect, const lightningPacket_t* packet, u32 start, u32 end)
{
	VECTOR first, second;
	u32 vars, a, b, moby;
	int i;
	if (!packet->active) {
		if (lightningLive(effect, start, end))
			*(u8*)(effect->moby + 0xbe) &= ~4;
		return 1;
	}
	if (!lightningLive(effect, start, end)) {
		for (i = 0; i < 3; ++i) {
			first[i] = packet->start[i];
			second[i] = packet->end[i];
		}
		first[3] = second[3] = 1;
		moby = ((lightningFactory_t)GetAddressImmediate(&vaLightningCreate))(first, second,
			packet->frames, packet->strands, 1, 0, 0, 0, packet->color);
		if (!moby)
			return 0;
		effect->moby = moby;
		effect->generation = *(u8*)(moby + 0x2d);
	}
	vars = WORD(effect->moby + 0xac);
	a = WORD(vars + 0x50);
	b = WORD(vars + 0x54);
	if (a < 0x00100000 || a > 0x01ffffc0 || b < 0x00100000 || b > 0x01ffffc0)
		return 0;
	memcpy((void*)(a + 0x10), packet->start, sizeof(packet->start));
	memcpy((void*)(b + 0x10), packet->end, sizeof(packet->end));
	memcpy((void*)(effect->moby + 0x10), packet->start, sizeof(packet->start));
	return 1;
}

/*
 * NAME : coopLightningUpdate
 * DESCRIPTION : Replicate two-point effect lifetimes and endpoints separately from enemy AI.
 * NOTES : Catacrom prototype. Custom style profiles are not replicated yet.
 * ARGS : Loader, optional transport and enable flag.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopLightningUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled)
{
	lightningPacket_t packet;
	u32 start, end, moby, now = lightningTicks(), table;
	int nextRole = online ? online->role() : 0, bytes, i, wasActive;
	if (!enabled || loader->context != DL_CONTEXT_CAMPAIGN || !nextRole || Level != 22 || Mission->Loading) {
		coopLightningReset();
		return;
	}
	if (role != nextRole || level != Level || mission != Mission->ActiveMission) {
		coopLightningReset();
		role = nextRole;
		level = Level;
		mission = Mission->ActiveMission;
		epoch = role == ONLINE_HOST ? now | 1 : 0;
	}
	if (!coopWorldReady() || !coopObjectsBounds(&start, &end))
		return;
	table = GetAddressImmediate(&vaLightningInterface);
	if (!installed && table && WORD(table) == GetAddressImmediate(&vaLightningCreate) &&
	    WORD(table + 4) == GetAddressImmediate(&vaLightningCustomCreate)) {
		WORD(table) = (u32)createLightning;
		WORD(table + 4) = (u32)createCustomLightning;
		installed = 1;
	}
	if (!installed)
		return;
	bytes = online->receive(LIGHTNING_CHANNEL, &packet, sizeof(packet));
	if (role == ONLINE_JOIN && bytes == sizeof(packet) && packet.magic == LIGHTNING_MAGIC && packet.epoch &&
	    packet.sequence && packet.lifetime && packet.level == level && packet.mission == mission &&
	    packet.slot < LIGHTNING_LIMIT && packet.strands >= 1 && packet.strands <= 7 &&
	    packet.active <= 1 && packet.frames >= 0 && !packet.reserved) {
		lightningReplica_t* effect = &effects[packet.slot];
		for (i = 0; i < 3; ++i)
			if (!(packet.start[i] >= 0 && packet.start[i] <= 1024) || !(packet.end[i] >= 0 && packet.end[i] <= 1024))
				return;
		if (!epoch)
			epoch = packet.epoch;
		if (packet.epoch == epoch && (!effect->packet.sequence || (int)(packet.sequence - effect->packet.sequence) > 0) &&
		    (!effect->packet.lifetime || (int)(packet.lifetime - effect->packet.lifetime) >= 0)) {
			if (effect->packet.lifetime != packet.lifetime && lightningLive(effect, start, end)) {
				*(u8*)(effect->moby + 0xbe) &= ~4;
			} else if (presentLightning(effect, &packet, start, end)) {
				effect->packet = packet;
				effect->time = now;
			}
		}
	}
	if (role == ONLINE_JOIN) {
		for (i = 0; i < LIGHTNING_LIMIT; ++i)
			if (lightningLive(&effects[i], start, end) && now - effects[i].time >= LIGHTNING_TIMEOUT)
				*(u8*)(effects[i].moby + 0xbe) &= ~4;
		return;
	}
	for (moby = start; moby < end; moby += 0x100)
		if (*(u16*)(moby + 0xbc) == MOBY_ID_EFFECT_TWO_POINT_LIGHTNING && *(s8*)(moby + 0x20) >= 0)
			trackLightning(moby);
	for (i = 0; i < LIGHTNING_LIMIT; ++i) {
		lightningReplica_t* effect = &effects[cursor++];
		if (cursor >= LIGHTNING_LIMIT)
			cursor = 0;
		if (!effect->packet.lifetime)
			continue;
		/* Send the factory snapshot once before replacing it with a newer or ended state. */
		wasActive = effect->packet.active;
		if (!effect->pending && !captureLightning(effect, start, end))
			effect->packet.active = 0;
		if (wasActive && !effect->packet.active)
			effect->pending = 1;
		if (!effect->pending && !effect->packet.active)
			continue;
		packet = effect->packet;
		packet.magic = LIGHTNING_MAGIC;
		packet.epoch = epoch;
		packet.level = level;
		packet.mission = mission;
		packet.slot = effect - effects;
		packet.sequence = ++sequence ? sequence : ++sequence;
		if (!online->sendEvent(LIGHTNING_CHANNEL, &packet, sizeof(packet))) {
			effect->pending = 0;
			effect->time = now;
		}
		return;
	}
}
