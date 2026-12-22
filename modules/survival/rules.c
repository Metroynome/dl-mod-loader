#include "include/game.h"
#include <libdl/gamesettings.h>

int rulesSelected;
static GameOptions savedSetup, savedOptions;
static char savedMode;

/* Horizon Survival setLobbyGameOptions, release rules. Local Start Game
 * copies its resident setup into the active options. */
static void applyRules(GameOptions* options)
{
#define flags options->GameFlags.MultiplayerGameFlags
	flags.Nodes = flags.Flags = flags.Hills = flags.Juggernaut = 0;
	flags.SpawnType = 3;
	flags.SpawnWithChargeboots = flags.SpecialPickups = 1;
	flags.SpecialPickupsRandom = 0;
	flags.Timelimit = flags.KillsToWin = flags.RespawnTime = 0;
	flags.Teamplay = flags.Survivor = 1;
	flags.UnlimitedAmmo = flags.AutospawnWeapons = 0;
	flags.Vehicles = flags.Puma = flags.Hoverbike = flags.Landstalker = flags.Hovership = 0;
#undef flags
	options->WeaponFlags.Chargeboots = 1;
	options->WeaponFlags.DualVipers = 1;
	options->WeaponFlags.MagmaCannon = 1;
	options->WeaponFlags.Arbiter = 1;
	options->WeaponFlags.FusionRifle = 1;
	options->WeaponFlags.MineLauncher = 1;
	options->WeaponFlags.B6 = 1;
	options->WeaponFlags.Holoshield = 1;
	options->WeaponFlags.Flail = 1;
}

int selectSurvivalRules(int enabled)
{
	if (!enabled && !rulesSelected)
		return 0;
	GameOptions* setup = (GameOptions*)0x001737e8;
	GameSettings* settings = gameGetSettings();
	GameOptions* options = gameGetOptions();
	if (!enabled) {
		*setup = savedSetup;
		if (settings && options) {
			settings->GameRules = savedMode;
			*options = savedOptions;
		}
		rulesSelected = 0;
		return 0;
	}
	if (!settings || !options)
		return 0;
	if (!rulesSelected) {
		savedMode = settings->GameRules;
		savedOptions = *options;
		savedSetup = *setup;
		rulesSelected = 1;
	}
	settings->GameRules = GAMERULE_DM;
	applyRules(options);
	applyRules(setup);
	return 1;
}

/* Horizon grNoHealthBoxes leaves the health orb available without glass. */
void installHealthBoxHooks(void)
{
	if (EE_WORD(0x0041246c) != 0x24050001 || EE_WORD(0x00411f0c) != 0x2405ffff ||
	    EE_WORD(0x00411f10) != 0x0c10456a)
		return;
	EE_WORD(0x0041246c) = 0x24050003;
	EE_WORD(0x00411f0c) = 0x24050004;
	EE_WORD(0x00411f10) = 0xa2050020;
	loader->flushCache(0);
	loader->flushCache(2);
}
