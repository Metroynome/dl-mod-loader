#include "game.h"
#include <libdl/sound.h>
#include <libdl/ui.h>
#include <libdl/stdio.h>
#include <libdl/weapon.h>

#define VENDOR_MAX_LEVEL (9)

static SoundDef upgradeSound = {0, 20, 100, 2000, 0, 0, 0, 0x10, 0x3a, 3};

/* Horizon uses different model parts for base, upgraded and V10 weapons. */
static void setWeaponBangles(Moby* mob, int id, int level)
{
	if (!mob)
		return;
	int max = level >= VENDOR_MAX_LEVEL;
	switch (id) {
		case WEAPON_ID_VIPERS: mob->Bangles = max ? 1 : 0; break;
		case WEAPON_ID_MAGMA_CANNON: mob->Bangles = max ? 0x31 : level ? 4 : 3; break;
		case WEAPON_ID_ARBITER: mob->Bangles = max ? 0x0c : level ? 3 : 1; break;
		case WEAPON_ID_FUSION_RIFLE: mob->Bangles = max ? 6 : level ? 2 : 1; break;
		case WEAPON_ID_MINE_LAUNCHER: mob->Bangles = max ? 0x0f : level ? 0x0c : 0; break;
		case WEAPON_ID_B6: mob->Bangles = max ? 7 : level ? 6 : 4; break;
		case WEAPON_ID_OMNI_SHIELD: mob->Bangles = max ? 0x0f : level ? 0x0c : 1; break;
		case WEAPON_ID_FLAIL:
			if (mob->PVar) {
				Moby* head = *(Moby**)((u8*)mob->PVar + 0x33c);
				if (head)
					head->Bangles = max ? 0x1f : level ? 3 : 1;
			}
			break;
	}
}

/* Torval rolls its reward after the upgrade callback. Compare the actual
 * inventory on the next update so we never draw a second random number. */
static short before[64];
static int rewardTicks;

void updateVendorReward(int active)
{
	if (!active)
		rewardTicks = 0;
	if (!rewardTicks)
		return;
	--rewardTicks;
	for (int i = 0; i < map.itemCount; ++i) {
		if (state.itemCounts[i] <= before[i])
			continue;
		const char* name = (const char*)map.items + i * map.itemStride;
		char message[64];
		snprintf(message, sizeof(message), "Got %s!", name);
		pushSnack(message, 60, 0);
		loader->print("survival: vendor %s\n", name);
		rewardTicks = 0;
		break;
	}
}

/* The map charges the player and rolls one vendor reward after this call. */
void upgradePlayerWeapon(int playerId, int id)
{
	if ((id < WEAPON_ID_VIPERS || id > WEAPON_ID_OMNI_SHIELD) && id != WEAPON_ID_FLAIL)
		return;
	Player* player = playerGetFromIndex(playerId);
	if (!player || !player->IsLocal || !player->PlayerMoby || !player->GadgetBox)
		return;
	GadgetBox* box = player->GadgetBox;
	int level = box->Gadgets[id].Level;
	if (level < 0 || level >= VENDOR_MAX_LEVEL)
		return;

	box->Gadgets[id].Level = -1;
	playerGiveWeapon(box, id, level + 1, 1);
	if (box->Gadgets[id].Level < 0) {
		box->Gadgets[id].Level = level;
		return;
	}
	if (player->Gadgets[0].id == id)
		setWeaponBangles(player->Gadgets[0].pMoby, id, level + 1);
	if (map.items && map.itemCount > 0 && map.itemCount <= 64) {
		for (int i = 0; i < map.itemCount; ++i)
			before[i] = state.itemCounts[i];
		rewardTicks = 5;
	}
	soundPlay(&upgradeSound, 0, player->PlayerMoby, 0, 0x400);
	loader->print("survival: player %d weapon %d V%d\n", playerId, id, box->Gadgets[id].Level + 1);
}

static char* weaponName(int local, int id, int showLevel, int caps, int minLevel)
{
	static char names[GAME_MAX_LOCALS][64];
	if ((u32)local >= GAME_MAX_LOCALS || (u32)id >= 32)
		return "";
	Player* player = playerGetFromSlot(local);
	short* def = ((short* (*)(int, int))0x00627f48)(id, 0);
	if (!def)
		return "";
	int level = player && player->GadgetBox ? player->GadgetBox->Gadgets[id].Level : 0;
	int index = level >= VENDOR_MAX_LEVEL ? (caps ? 12 : 10) : (caps ? 3 : 4);
	char* name = uiMsgString(def[index]);
	if (!name)
		return "";
	(void)showLevel;
	if (level >= 0 && level >= minLevel && level < VENDOR_MAX_LEVEL) {
		snprintf(names[local], sizeof(names[local]), "%s V%d", name, level + 1);
		return names[local];
	}
	return name;
}

/* Only patch the known NTSC-U Local Play overlay. */
void installVendorHooks(void)
{
	if (EE_WORD(0x005dd890) != 0x0c18a298 || EE_WORD(0x00541850) != 0x27bdffc0 ||
	    EE_WORD(0x00541854) != 0x3c020030 || EE_WORD(0x005420e0) != 0x2a02000a ||
	    EE_WORD(0x005420e4) != 0x1e000005 || EE_WORD(0x00542114) != 0x10620018)
		return;

	WeaponDefsData* guns = weaponGetGunLevelDefs();
	for (int i = 0; i < 8; ++i) {
		WeaponDefsData* defs = i == 7 ? weaponGetFlailLevelDefs() : &guns[i];
		for (int j = 0; j < 10; ++j)
			defs->Entries[j].MpLevelUpExperience = VENDOR_MAX_LEVEL;
	}
	EE_WORD(0x005dd890) = 0x0c000000 | ((u32)setWeaponBangles >> 2);
	EE_WORD(0x00541850) = 0x08000000 | ((u32)weaponName >> 2);
	EE_WORD(0x00541854) = 0;
	EE_WORD(0x005420e0) = 0x2a020009;
	EE_WORD(0x005420e4) = 0x10400005;
	EE_WORD(0x00542114) = 0;
	loader->flushCache(0);
	loader->flushCache(2);
}
