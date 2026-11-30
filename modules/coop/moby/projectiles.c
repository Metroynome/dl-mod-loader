#include "projectiles.h"
#include "objects.h"
#include "striker.h"
#include "../world.h"
#include <librac4/game.h>
#include <librac4/map.h>
#include <librac4/moby.h>
#include <librac4/math.h>
#include <librac4/interop.h>
#include <string.h>

#define SHOT_CHANNEL (0x444c4353)
#define SHOT_MAGIC (0x31534344)
#define SHOT_LIMIT (64)
#define SHOT_BATCH (3)
#define SHOT_RETRY (14745600)
#define SHOT_BOLT (1)
#define SHOT_TURRET (2)
#define WORD(address) (*(volatile u32*)(address))

typedef struct projectileSpawn {
	/* 0x00 */ u32 id;
	/* 0x04 */ s16 ownerUid;
	/* 0x06 */ u16 ownerClass;
	/* 0x08 */ u8 kind;
	/* 0x09 */ u8 style;
	/* 0x0a */ u16 frames;
	/* 0x0c */ float position[3];
	/* 0x18 */ float direction[3];
	/* 0x24 */ float range;
	/* 0x28 */ float scale;
	/* 0x2c */ float size;
	/* 0x30 */ int flags;
	/* 0x34 */ int mask;
	/* 0x38 */ u32 color;
	/* 0x3c */ u32 secondColor;
	/* 0x40 */ int target;
} projectileSpawn_t;

typedef struct projectilePacket {
	/* 0x00 */ u32 magic;
	/* 0x04 */ u32 epoch;
	/* 0x08 */ u32 sequence;
	/* 0x0c */ u16 level;
	/* 0x0e */ u8 mission;
	/* 0x0f */ u8 count;
	/* 0x10 */ projectileSpawn_t shots[SHOT_BATCH];
} projectilePacket_t;

typedef struct projectileVisual {
	/* 0x00 */ u32 moby;
	/* 0x04 */ u32 color;
	/* 0x08 */ u8 generation;
	/* 0x09 */ u8 reserved[3];
} projectileVisual_t;

typedef u32 (*boltFactory_t)(const float*, const float*, u32, int, const u32*, int, int, float, float);
typedef u32 (*turretFactory_t)(u32, u128, u128, u32, u32, float, float, float);

typedef char projectileSpawnSize[(sizeof(projectileSpawn_t) == 0x44) ? 1 : -1];
typedef char projectilePacketSize[(sizeof(projectilePacket_t) == 0xdc && sizeof(projectilePacket_t) <= ONLINE_MESSAGE_BYTES) ? 1 : -1];

static u32 createBolt(const float* position, const float* direction, u32 owner, int flags,
	const u32* color, int target, int mask, float range, float damage);
static u32 createTurret(u32 owner, u128 position, u128 direction, u32 color, u32 secondColor,
	float damage, float scale, float size);

static projectileSpawn_t queue[SHOT_LIMIT];
static u32 queuedMobys[SHOT_LIMIT];
static u8 queuedGenerations[SHOT_LIMIT];
static projectileVisual_t visuals[SHOT_LIMIT];
static projectilePacket_t outgoing;
static u32 trampolines[2][4] __attribute__((aligned(16)));
static u32 saved[2][2], epoch, serial, sequence, received, lastSent;
static int role, level, mission, installed, head, count, pending;

/* Both constructors and their immediate setters were traced in the Catacrom overlay. */
static VariableAddress_t vaBoltCreate = {
#if RAC4_NTSCU
	.Catacrom = 0x003d7ae8
#endif
};
static VariableAddress_t vaTurretCreate = {
#if RAC4_NTSCU
	.Catacrom = 0x004ba3c8
#endif
};
static VariableAddress_t vaBoltStyle = {
#if RAC4_NTSCU
	.Catacrom = 0x003d7ca8
#endif
};
static VariableAddress_t vaBoltLife = {
#if RAC4_NTSCU
	.Catacrom = 0x003d7ce8
#endif
};

/*
 * NAME : projectileOwnerClass
 * DESCRIPTION : Limit replay to enemy and mounted-turret firing paths.
 * NOTES : Player gadget shots remain part of native replicated player input.
 * ARGS : Native owner class.
 * RETURN : Nonzero for a supported emitter.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int projectileOwnerClass(u16 oClass)
{
	return strikerIsLegs(oClass) || strikerIsTorso(oClass) ||
	    oClass == MOBY_ID_ENEMY_STALKER_TURRET_70MM ||
	    oClass == MOBY_ID_ENEMY_BEAM_TURRET || oClass == MOBY_ID_PLAYER_TURRET_CAMPAIGN ||
	    oClass == MOBY_ID_VEHICLE_LANDSTALKER_TURRET_MODEL_VARIANT_2736;
}

/*
 * NAME : projectileOwner
 * DESCRIPTION : Validate an emitter before recording its identity.
 * NOTES : Only local pool addresses are followed.
 * ARGS : Native emitter.
 * RETURN : Nonzero for a live supported emitter.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int projectileOwner(u32 owner)
{
	u32 start, end;
	return coopObjectsBounds(&start, &end) && owner >= start && owner < end &&
	    !((owner - start) & 255) && *(s8*)(owner + 0x20) >= 0 &&
	    *(s16*)(owner + 0xb2) > 0 && projectileOwnerClass(*(u16*)(owner + 0xbc));
}

/*
 * NAME : enqueueShot
 * DESCRIPTION : Retain a native firing event until the guest acknowledges its batch.
 * NOTES : Overflow drops new visuals rather than modifying native combat.
 * ARGS : Local owner and captured scalar firing parameters.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void enqueueShot(u32 owner, u32 moby, projectileSpawn_t* shot)
{
	int slot;
	if (role != ONLINE_HOST || !coopWorldReady() || count == SHOT_LIMIT || !projectileOwner(owner))
		return;
	shot->ownerUid = *(s16*)(owner + 0xb2);
	shot->ownerClass = *(u16*)(owner + 0xbc);
	shot->id = ++serial ? serial : ++serial;
	slot = (head + count++) % SHOT_LIMIT;
	queue[slot] = *shot;
	queuedMobys[slot] = moby;
	queuedGenerations[slot] = *(u8*)(moby + 0x2d);
}

/*
 * NAME : createBolt
 * DESCRIPTION : Observe native Striker and 70 mm firing without running guest enemy fire twice.
 * NOTES : The original host constructor and its return value are preserved.
 * ARGS : Native constructor arguments; no owner or style pointer goes over the network.
 * RETURN : Native projectile, or zero for suppressed guest enemy fire.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 createBolt(const float* position, const float* direction, u32 owner, int flags,
	const u32* color, int target, int mask, float range, float damage)
{
	projectileSpawn_t shot;
	u32 moby;
	if (role == ONLINE_JOIN && coopWorldReady() && projectileOwner(owner))
		return 0;
	moby = ((boltFactory_t)trampolines[0])(position, direction, owner, flags, color, target, mask, range, damage);
	if (moby && role == ONLINE_HOST) {
		memset(&shot, 0, sizeof(shot));
		shot.kind = SHOT_BOLT;
		shot.frames = 360;
		shot.style = 3;
		memcpy(shot.position, position, sizeof(shot.position));
		memcpy(shot.direction, direction, sizeof(shot.direction));
		shot.range = range;
		shot.flags = flags;
		shot.mask = mask;
		shot.target = target;
		shot.color = (u32)color >= 0x00100000 && (u32)color <= 0x01fffffc ? *color : 0x80000000;
		enqueueShot(owner, moby, &shot);
	}
	return moby;
}

/*
 * NAME : createTurret
 * DESCRIPTION : Observe the native mounted-turret projectile constructor.
 * NOTES : EE vector arguments retain the native 128-bit ABI.
 * ARGS : Native owner, vectors, colors, damage and visual sizes.
 * RETURN : Native projectile, or zero for suppressed guest emitter fire.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 createTurret(u32 owner, u128 position, u128 direction, u32 color, u32 secondColor,
	float damage, float scale, float size)
{
	projectileSpawn_t shot;
	u32 moby;
	if (role == ONLINE_JOIN && coopWorldReady() && projectileOwner(owner))
		return 0;
	moby = ((turretFactory_t)trampolines[1])(owner, position, direction, color, secondColor, damage, scale, size);
	if (moby && role == ONLINE_HOST) {
		memset(&shot, 0, sizeof(shot));
		shot.kind = SHOT_TURRET;
		memcpy(shot.position, &position, sizeof(shot.position));
		memcpy(shot.direction, &direction, sizeof(shot.direction));
		shot.color = color;
		shot.secondColor = secondColor;
		shot.scale = scale;
		shot.size = size;
		enqueueShot(owner, moby, &shot);
	}
	return moby;
}

/*
 * NAME : replayShot
 * DESCRIPTION : Create a guest-native visual with zero gameplay damage.
 * NOTES : Shared health and hits remain host-authoritative; peer pointers are never accepted.
 * ARGS : Validated firing event and current native pool bounds.
 * RETURN : Nonzero when the native visual was created.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static int replayShot(const projectileSpawn_t* shot, u32 start, u32 end)
{
	VECTOR position = { 0, 0, 0, 0 }, direction = { 0, 0, 0, 0 };
	u32 owner = 0, moby, address;
	int i, slot;
	if (!shot->id || !projectileOwnerClass(shot->ownerClass) || shot->ownerUid <= 0 ||
	    (shot->kind != SHOT_BOLT && shot->kind != SHOT_TURRET))
		return 0;
	for (i = 0; i < 3; ++i) {
		if (!(shot->position[i] >= 0 && shot->position[i] <= 1024) ||
		    !(shot->direction[i] >= -2048 && shot->direction[i] <= 2048))
			return 0;
		position[i] = shot->position[i];
		direction[i] = shot->direction[i];
	}
	for (address = start; address < end; address += 0x100)
		if (*(s16*)(address + 0xb2) == shot->ownerUid && *(u16*)(address + 0xbc) == shot->ownerClass &&
		    *(s8*)(address + 0x20) >= 0) {
			if (owner)
				return 0;
			owner = address;
		}
	if (!owner)
		return 0;
	for (slot = 0; slot < SHOT_LIMIT; ++slot) {
		moby = visuals[slot].moby;
		if (!moby || moby < start || moby >= end || *(s8*)(moby + 0x20) < 0 ||
		    *(u8*)(moby + 0x2d) != visuals[slot].generation ||
		    (*(u16*)(moby + 0xbc) != MOBY_ID_EFFECT_MAGMA_ROCK_VEHICLE_SHOTS &&
		     *(u16*)(moby + 0xbc) != MOBY_ID_PROJECTILE_TURRET_SHOT))
			break;
	}
	if (slot == SHOT_LIMIT)
		return 0;
	visuals[slot].color = shot->color;
	if (shot->kind == SHOT_BOLT) {
		if (!(shot->range > 0 && shot->range <= 1024) || shot->style > 6 ||
		    shot->frames > 360 || (shot->flags != 0 && shot->flags != 1))
			return 0;
		moby = ((boltFactory_t)trampolines[0])(position, direction, owner, shot->flags,
		    &visuals[slot].color, -1, shot->mask, shot->range, 0);
		if (moby) {
			((void (*)(u32, int))GetAddressImmediate(&vaBoltStyle))(moby, shot->style);
			((void (*)(u32, int))GetAddressImmediate(&vaBoltLife))(moby, shot->frames);
		}
	} else {
		if (!(shot->scale > 0 && shot->scale <= 128) || !(shot->size > 0 && shot->size <= 1024))
			return 0;
		moby = ((turretFactory_t)trampolines[1])(owner, *(u128*)position, *(u128*)direction,
		    shot->color, shot->secondColor, 0, shot->scale, shot->size);
	}
	if (moby) {
		visuals[slot].moby = moby;
		visuals[slot].generation = *(u8*)(moby + 0x2d);
	}
	return moby != 0;
}

/*
 * NAME : coopProjectilesReset
 * DESCRIPTION : Restore only constructor hooks still owned by this adapter.
 * NOTES : Guest visuals are deleted before releasing their stable constructor data.
 * ARGS : Loader cache service.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopProjectilesReset(const moduleApi_t* loader)
{
	u32 addresses[2] = { GetAddressImmediate(&vaBoltCreate), GetAddressImmediate(&vaTurretCreate) };
	u32 hooks[2] = { (u32)createBolt, (u32)createTurret };
	u32 start, end;
	int i;
	if (role == ONLINE_JOIN && level == Level && mission == Mission->ActiveMission && coopObjectsBounds(&start, &end))
		for (i = 0; i < SHOT_LIMIT; ++i) {
			u32 moby = visuals[i].moby;
			if (moby >= start && moby < end && !((moby - start) & 255) &&
			    *(u8*)(moby + 0x2d) == visuals[i].generation && *(s8*)(moby + 0x20) >= 0 &&
			    (*(u16*)(moby + 0xbc) == MOBY_ID_EFFECT_MAGMA_ROCK_VEHICLE_SHOTS ||
			     *(u16*)(moby + 0xbc) == MOBY_ID_PROJECTILE_TURRET_SHOT))
				mobyDestroy((Moby*)moby);
		}
	if (installed && level == Level)
		for (i = 0; i < 2; ++i)
			if (addresses[i] && WORD(addresses[i]) == (0x08000000 | (hooks[i] >> 2)) && !WORD(addresses[i] + 4)) {
				WORD(addresses[i]) = saved[i][0];
				WORD(addresses[i] + 4) = saved[i][1];
			}
	if (installed) {
		loader->flushCache(0);
		loader->flushCache(2);
	}
	role = installed = head = count = pending = 0;
	epoch = serial = sequence = received = lastSent = 0;
	memset(&outgoing, 0, sizeof(outgoing));
	memset(visuals, 0, sizeof(visuals));
}

/*
 * NAME : coopProjectilesUpdate
 * DESCRIPTION : Replay bounded firing batches and acknowledge them without duplicating shots.
 * NOTES : Only traced NTSC-U Catacrom constructors are enabled.
 * ARGS : Loader, optional transport and module enable flag.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopProjectilesUpdate(const moduleApi_t* loader, const onlineApi_t* online, int enabled)
{
	projectilePacket_t packet;
	u32 start, end, now;
	int i, bytes, nextRole = online ? online->role() : 0;
	__asm__ volatile("mfc0 %0, $9" : "=r"(now));
	if (!enabled || loader->context != DL_CONTEXT_CAMPAIGN || !nextRole || Level != 22 || Mission->Loading) {
		coopProjectilesReset(loader);
		return;
	}
	if (role != nextRole || level != Level || mission != Mission->ActiveMission) {
		coopProjectilesReset(loader);
		role = nextRole;
		level = Level;
		mission = Mission->ActiveMission;
		epoch = role == ONLINE_HOST ? now | 1 : 0;
	}
	if (!coopWorldReady() || !coopObjectsBounds(&start, &end))
		return;
	if (!installed) {
		u32 addresses[2] = { GetAddressImmediate(&vaBoltCreate), GetAddressImmediate(&vaTurretCreate) };
		u32 hooks[2] = { (u32)createBolt, (u32)createTurret };
		if (!addresses[0] || !addresses[1] || WORD(addresses[0]) != 0x27bdff90 ||
		    WORD(addresses[0] + 4) != 0xffb00020 || WORD(addresses[1]) != 0x27bdffa0 ||
		    WORD(addresses[1] + 4) != 0x7fb00000)
			return;
		for (i = 0; i < 2; ++i) {
			saved[i][0] = trampolines[i][0] = WORD(addresses[i]);
			saved[i][1] = trampolines[i][1] = WORD(addresses[i] + 4);
			trampolines[i][2] = 0x08000000 | ((addresses[i] + 8) >> 2);
			trampolines[i][3] = 0;
			WORD(addresses[i]) = 0x08000000 | (hooks[i] >> 2);
			WORD(addresses[i] + 4) = 0;
		}
		installed = 1;
		loader->flushCache(0);
		loader->flushCache(2);
	}
	bytes = online->receive(SHOT_CHANNEL, &packet, sizeof(packet));
	if (bytes >= 0x10 && packet.magic == SHOT_MAGIC && packet.epoch && packet.sequence &&
	    packet.level == level && packet.mission == mission && packet.count <= SHOT_BATCH &&
	    bytes == (int)(0x10 + packet.count * sizeof(projectileSpawn_t))) {
		if (role == ONLINE_HOST) {
			if (!packet.count && pending && packet.epoch == epoch && packet.sequence == outgoing.sequence) {
				head = (head + pending) % SHOT_LIMIT;
				count -= pending;
				pending = 0;
			}
		} else if (packet.count && (!epoch || epoch == packet.epoch)) {
			epoch = packet.epoch;
			if (!received || (int)(packet.sequence - received) > 0) {
				for (i = 0; i < packet.count; ++i)
					replayShot(&packet.shots[i], start, end);
				received = packet.sequence;
			}
			packet.count = 0;
			online->send(SHOT_CHANNEL, &packet, 0x10);
		}
	}
	if (role != ONLINE_HOST || !count)
		return;
	if (!pending) {
		memset(&outgoing, 0, sizeof(outgoing));
		outgoing.magic = SHOT_MAGIC;
		outgoing.epoch = epoch;
		outgoing.sequence = ++sequence ? sequence : ++sequence;
		outgoing.level = level;
		outgoing.mission = mission;
		outgoing.count = count < SHOT_BATCH ? count : SHOT_BATCH;
		for (i = 0; i < outgoing.count; ++i) {
			int slot = (head + i) % SHOT_LIMIT;
			u32 moby = queuedMobys[slot], vars;
			outgoing.shots[i] = queue[slot];
			/* Callers set color style and life immediately after the factory returns. */
			if (outgoing.shots[i].kind == SHOT_BOLT && moby >= start && moby < end &&
			    *(u16*)(moby + 0xbc) == MOBY_ID_EFFECT_MAGMA_ROCK_VEHICLE_SHOTS &&
			    *(u8*)(moby + 0x2d) == queuedGenerations[slot] && *(s8*)(moby + 0x20) >= 0) {
				vars = WORD(moby + 0xac);
				if (vars >= 0x00100000 && vars <= 0x01ffff40) {
					outgoing.shots[i].style = *(u8*)(vars + 0x4b);
					outgoing.shots[i].frames = *(u16*)(vars + 0x48);
				}
			}
		}
		pending = outgoing.count;
		lastSent = 0;
	}
	if ((!lastSent || now - lastSent >= SHOT_RETRY) &&
	    !online->sendEvent(SHOT_CHANNEL, &outgoing, 0x10 + pending * sizeof(projectileSpawn_t)))
		lastSent = now;
}
