#include "include/game.h"
#include <libdl/game.h>
#include <libdl/pad.h>
#include <libdl/hud.h>
#include <libdl/sound.h>
#include <libdl/ui.h>
#include <libdl/stdio.h>
#include <libdl/weapon.h>

#define VENDOR_MAX_LEVEL (9)

static SoundDef upgradeSound = {0, 20, 100, 2000, 0, 0, 0, 0x10, 0x3a, 3};

/* Horizon uses different model parts for base, upgraded and V10 weapons. */
static void customBangelizeWeapons(Moby* mob, int id, int level)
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

/* Horizon survival/main.c applies the same gadget reset for both events. */
static int onPlayerUpgradeWeapon(Player* player, int weaponId, int level)
{
	GadgetBox* gBox = player->GadgetBox;
	int previous = gBox->Gadgets[weaponId].Level;
	gBox->Gadgets[weaponId].Level = -1;
	playerGiveWeapon(gBox, weaponId, level, 1);
	if (gBox->Gadgets[weaponId].Level != level) {
		gBox->Gadgets[weaponId].Level = previous;
		return 0;
	}
	if (player->Gadgets[0].id == weaponId)
		customBangelizeWeapons(player->Gadgets[0].pMoby, weaponId, level);
	soundPlay(&upgradeSound, 0, player->PlayerMoby, 0, 0x400);
	return 1;
}

static int onPlayerPrestigeWeapon(Player* player, int weaponId, int prestigeId)
{
	int slot = weaponIdToSlot(weaponId);
	if (slot <= 0 || slot >= 9 || !onPlayerUpgradeWeapon(player, weaponId, 0))
		return 0;
	state.players[player->PlayerId].prestige[slot] = prestigeId;
	return 1;
}

/* The map charges the player and rolls one vendor reward after this call. */
void mapUpgradePlayerWeaponHandler(int playerId, int weaponId)
{
	if ((weaponId < WEAPON_ID_VIPERS || weaponId > WEAPON_ID_OMNI_SHIELD) && weaponId != WEAPON_ID_FLAIL)
		return;
	Player* player = playerGetFromIndex(playerId);
	if (!player || !player->IsLocal || !player->PlayerMoby || !player->GadgetBox)
		return;
	int level = player->GadgetBox->Gadgets[weaponId].Level;
	if (level < 0 || level >= VENDOR_MAX_LEVEL)
		return;
	if (onPlayerUpgradeWeapon(player, weaponId, level + 1))
		loader->print("survival: player %d weapon %d V%d\n", playerId, weaponId, level + 2);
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
	static const u8 colors[] = {0x08, 0x09, 0x0a, 0x0b, 0x0f, 0x0e};
	int slot = weaponIdToSlot(id);
	int tier = player && (u32)player->PlayerId < GAME_MAX_PLAYERS && slot > 0 && slot < 9 ? state.players[player->PlayerId].prestige[slot] : 0;
	int color = colors[tier < (int)sizeof(colors) ? tier : 0];
	if (level >= 0 && level >= minLevel && level < VENDOR_MAX_LEVEL)
		snprintf(names[local], sizeof(names[local]), "%c%s V%d", color, name, level + 1);
	else
		snprintf(names[local], sizeof(names[local]), "%c%s", color, name);
	return names[local];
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
	EE_WORD(0x005dd890) = 0x0c000000 | ((u32)customBangelizeWeapons >> 2);
	EE_WORD(0x00541850) = 0x08000000 | ((u32)weaponName >> 2);
	EE_WORD(0x00541854) = 0;
	EE_WORD(0x005420e0) = 0x2a020009;
	EE_WORD(0x005420e4) = 0x10400005;
	EE_WORD(0x00542114) = 0;
	loader->flushCache(0);
	loader->flushCache(2);
}

static Moby* prestigeMachine;
static int scanDelay;

void resetWeaponStations(void)
{
	state.bigAl = state.prestigeMachine = prestigeMachine = 0;
	scanDelay = 0;
}

int damageWeapon(int oclass)
{
	switch (oclass) {
		case MOBY_ID_DUAL_VIPER_SHOT: return WEAPON_ID_VIPERS;
		case MOBY_ID_MAGMA_CANNON:
		case MOBY_ID_MAGMA_CANNON_SHOT: return WEAPON_ID_MAGMA_CANNON;
		case MOBY_ID_ARBITER_ROCKET0:
		case MOBY_ID_ARBITER_ROCKET1: return WEAPON_ID_ARBITER;
		case MOBY_ID_FUSION_SHOT: return WEAPON_ID_FUSION_RIFLE;
		case MOBY_ID_MINE_LAUNCHER_MINE: return WEAPON_ID_MINE_LAUNCHER;
		case MOBY_ID_B6_BOMB_EXPLOSION: return WEAPON_ID_B6;
		case MOBY_ID_FLAIL: return WEAPON_ID_FLAIL;
		case MOBY_ID_HOLOSHIELD_LAUNCHER:
		case MOBY_ID_HOLOSHIELD_SHOT: return WEAPON_ID_OMNI_SHIELD;
		case MOBY_ID_WRENCH: return WEAPON_ID_WRENCH;
		default: return -1;
	}
}

static int nearby(Player* player, Moby* station, int id, int face)
{
	if (!station || station->OClass != id || mobyIsDestroyed(station) ||
	    !station->Drawn || !station->DrawDist || (station->ModeBits & MOBY_MODE_BIT_DISABLED))
		return 0;
	float distance = 0, dot = 0;
	for (int i = 0; i < 3; ++i) {
		float delta = player->PlayerPosition[i] - station->Position[i];
		distance += delta * delta;
		dot += delta * player->CameraForward[i];
	}
	return distance < 25 && (!face || dot < -.9f);
}

/* Horizon's setPlayerWeaponsMenu scales each newly opened canvas once. */
static void layoutWeaponsMenu(int local, survivalPlayer_t* stats)
{
	void* panels[] = { (void*)0x00222c40, (void*)0x00222c48 };
	void* canvas = hudGetCanvas(local);
	if (!canvas || !hudCanvasGetObject(canvas, hudPanelGetElement(panels[0], 0))) {
		stats->weaponsMenu = 0;
		return;
	}
	if (stats->weaponsMenu)
		return;

	u32 previous = hudGetCurrentCanvas();
	hudSetCurrentCanvas(local);
	for (int panel = 0; panel < 2; ++panel) {
		/* -1 is the panel frame itself. */
		for (int i = -1; i < 256; ++i) {
			u32 id = hudPanelGetElement(panels[panel], i);
			if (!hudCanvasGetObject(canvas, id))
				continue;

			float sx, sy, px, py;
			hudElementGetScale(id, &sx, &sy);
			hudElementGetPosition(id, &px, &py);
			if (panel != 1 || i != 0)
				sy *= .5f;
			py *= .5f;
			if (panel == 1)
				py += .11f;
			hudElementSetScale(id, sx, sy);
			hudElementSetPosition(id, px, py);
		}
	}
	hudSetCurrentCanvas(previous);
	stats->weaponsMenu = 1;
}

static void openWeaponsMenu(Player* player)
{
	if (state.activePlayerCount == 1)
		hudHidePopup();
	((void (*)(int, int))0x00544748)(player->LocalPlayerIndex, 4);
	((void (*)(int, int))0x005415c8)(player->LocalPlayerIndex, 2);
	((void (*)(int))0x00543e10)(player->LocalPlayerIndex);
	int screen = ((int (*)(int))0x00543648)(player->LocalPlayerIndex);
	((void (*)(int))0x005c2370)(screen);
	state.players[player->PlayerId].actionCooldown = 60;
	if (playerGetNumLocals() == 1)
		state.players[player->PlayerId].weaponsMenu = 1;
}

static void prestigeWeapon(Player* player, int id, int tier, int cost)
{
	if (!onPlayerPrestigeWeapon(player, id, tier))
		return;
	state.players[player->PlayerId].bolts -= cost;
	state.players[player->PlayerId].actionCooldown = 10;
	pushSnack("Your weapon seems more powerful...", 60, 0);
	loader->print("survival: prestige weapon %d tier %d cost %d\n", id, tier, cost);
}

void updateWeaponStations(Player* player)
{
	if (!player->IsLocal || (u32)player->PlayerId >= GAME_MAX_PLAYERS || (u32)player->LocalPlayerIndex >= GAME_MAX_LOCALS || !player->GadgetBox)
		return;
	survivalPlayer_t* stats = &state.players[player->PlayerId];
	int split = playerGetNumLocals() > 1;
	if (split)
		layoutWeaponsMenu(player->LocalPlayerIndex, stats);
	if (stats->actionCooldown || player->timers.noInput || gameIsAnyStartMenuOpen() || (split && stats->weaponsMenu))
		return;
	stats->weaponsMenu = 0;
	/* Horizon reserves the upper bits of the active mod field for prestige. */
	for (int i = WEAPON_ID_VIPERS; i <= WEAPON_ID_FLAIL; ++i) {
		int slot = weaponIdToSlot(i);
		if (slot > 0 && slot < 9 && state.players[player->PlayerId].prestige[slot]) {
			GadgetEntry* entry = &player->GadgetBox->Gadgets[i];
			entry->UNK_10 = (entry->UNK_10 & 0xff) | (state.players[player->PlayerId].prestige[slot] << 8);
		}
	}
	if ((!state.bigAl || !prestigeMachine) && --scanDelay <= 0) {
		scanDelay = 60;
		Moby* end = mobyListGetEnd();
		for (Moby* m = mobyListGetStart(); m && m < end; ++m) {
			if (mobyIsDestroyed(m))
				continue;
			if (m->OClass == 0x2124)
				state.bigAl = m;
			if (m->OClass == 0x2643) {
				prestigeMachine = m;
				/* Torval owns visibility, collision and the round-25 announcement.
				 * Keep the machine outside its schedule only for debug play. */
				if (!prestigeAlwaysOpen)
					state.prestigeMachine = m;
			}
		}
	}
	if (nearby(player, state.bigAl, 0x2124, 1)) {
		uiShowPopup(player->LocalPlayerIndex, "\x12 Manage Mods");
		state.players[player->PlayerId].messageCooldown = 2;
		if (padGetButtonDown(player->LocalPlayerIndex, PAD_TRIANGLE) > 0)
			openWeaponsMenu(player);
		return;
	}
	int id = player->WeaponHeldId;
	int slot = weaponIdToSlot(id);
	if (!prestigeAlwaysOpen && (state.prestigeMachine != prestigeMachine ||
	    !state.roundEnd || state.round <= 0 || state.round % 25))
		return;
	if (slot <= 0 || slot >= 9 || !map.canPrestige || !map.prestigeCost ||
	    !nearby(player, prestigeMachine, 0x2643, 0))
		return;

	int tier = state.players[player->PlayerId].prestige[slot] + 1;
	char* error = "Cannot prestige weapon";
	state.players[player->PlayerId].messageCooldown = 2;
	if (!map.canPrestige(player, id, tier, &error)) {
		uiShowPopup(player->LocalPlayerIndex, error);
		return;
	}
	int cost = map.prestigeCost(player, id, tier);
	if (cost < 0)
		return;
	static char prompts[GAME_MAX_LOCALS][64];
	char* prompt = prompts[player->LocalPlayerIndex];
	char amount[32];
	uiPrintCommaNumber(amount, sizeof(amount), cost, 0);
	snprintf(prompt, sizeof(prompts[0]), "\x11 Prestige [\x0e%s\x08]", amount);
	uiShowPopup(player->LocalPlayerIndex, prompt);
	if (state.players[player->PlayerId].bolts >= cost && padGetButtonDown(player->LocalPlayerIndex, PAD_CIRCLE) > 0)
		prestigeWeapon(player, id, tier, cost);
}
