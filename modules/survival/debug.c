#include "include/game.h"
#include <libdl/game.h>
#include <libdl/guber.h>
#include <libdl/net.h>
#include <libdl/math3d.h>

#define EVENT_TIMEOUT (120)

static int ticks;
static u32 packId;
static VECTOR spawn;

/* Use a retail weapon pack to test native spawn dispatch without a custom map. */
static void probeSpawn(Player* player)
{
	GuberEvent* event = 0;
	VECTOR velocity = {0, 0, -1, 0};
	int mask = 4;
	int zero = 0;
	int host = gameAmIHost();
	int loaded = mobyClassIsLoaded(MOBY_ID_WEAPON_PACK);
	loader->print("survival: local host=%d pack=%d\n", host, loaded);
	if (!host || !loaded)
		return;

	for (int i = 0; i < 3; ++i)
		spawn[i] = player->PlayerPosition[i];
	spawn[0] += 3;
	spawn[2] += 1;
	int uid = guberMobyCreateSpawned(MOBY_ID_WEAPON_PACK, 0x40, &event, &player->Guber);
	if (!event || uid == -1) {
		loader->print("survival: no spawn event\n");
		return;
	}
	guberEventWrite(event, spawn, 12);
	guberEventWrite(event, velocity, 12);
	guberEventWrite(event, &mask, 4);
	guberEventWrite(event, &zero, 4);
	// The event targets the spawn manager. The return value identifies the new object.
	packId = (u32)uid;
	loader->print("survival: queued pack uid=%08x\n", packId);
}

void updateSpawnProbe(void)
{
	if (!probeEnabled || loader->context != DL_CONTEXT_LOCAL || !isInGame()) {
		ticks = 0;
		packId = 0;
		return;
	}
	if (ticks >= SURVIVAL_START_DELAY + EVENT_TIMEOUT || netGetDmeServerConnection())
		return;

	Player* player = playerGetFromSlot(0);
	if (!player || !player->PlayerMoby)
		return;

	++ticks;
	if (ticks == SURVIVAL_START_DELAY) {
		probeSpawn(player);
	} else if (ticks > SURVIVAL_START_DELAY && packId) {
		GuberMoby* object = (GuberMoby*)guberGetObjectByUID(packId);
		Moby* pack = object ? object->Moby : 0;
		if (pack && pack->OClass == MOBY_ID_WEAPON_PACK &&
			pack->Position[0] == spawn[0] && pack->Position[1] == spawn[1]) {
			loader->print("survival: pack received spawn position after %d updates\n", ticks - SURVIVAL_START_DELAY);
			packId = 0;
		} else if (ticks == SURVIVAL_START_DELAY + EVENT_TIMEOUT) {
			loader->print("survival: spawn timed out uid=%08x\n", packId);
		}
	}
}

void spawnProbeZombie(Player* player)
{
	int idx = -1;
	const mobSpawnParams_t* params = map.defaultSpawnParams;
	for (int i = 0; i < map.defaultSpawnParamsCount; ++i) {
		if (params[i].oclass == MOBY_ID_ROBOT_ZOMBIE && !params[i].specialRoundOnly &&
		    (idx < 0 || params[i].minRound < params[idx].minRound))
			idx = i;
	}
	if (idx < 0)
		return;

	VECTOR point;
	vector_copy(point, player->PlayerPosition);
	if (player->CameraDir[0] * player->CameraDir[0] + player->CameraDir[1] * player->CameraDir[1] < .25f)
		point[0] += 5;
	else
		for (int i = 0; i < 2; ++i)
			point[i] += player->CameraDir[i] * 5;
	/* The shared spawn path adds one unit above the floor. */
	point[2] -= 1;
	spawnWaveMob(point, idx);
}
