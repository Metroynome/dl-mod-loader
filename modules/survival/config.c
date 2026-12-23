#include "include/game.h"

int probeEnabled;
/* These legacy switches enable ordinary waves, including Torval. */
int probeEnemy = 1, probeTorval = 1, testWaves = 1;
int infiniteBolts, infiniteDreadTokens, infiniteHealth, infiniteAmmo;
int shopAlwaysOpen, prestigeAlwaysOpen, debugBrightness;

void loadSurvivalConfig(void)
{
	moduleConfigField_t fields[] = {
		{"probeSpawn", &probeEnabled, 0, 1},
		{"probeEnemy", &probeEnemy, 0, 1},
		{"probeTorval", &probeTorval, 0, 1},
		{"testWaves", &testWaves, 0, 1},
		{"shopAlwaysOpen", &shopAlwaysOpen, 0, 1},
		{"prestigeAlwaysOpen", &prestigeAlwaysOpen, 0, 1},
		{"debugBrightness", &debugBrightness, 0, 32},
		{"infiniteHealth", &infiniteHealth, 0, 1},
		{"infiniteAmmo", &infiniteAmmo, 0, 1},
		{"infiniteBolts", &infiniteBolts, 0, 1},
		{"infiniteDreadTokens", &infiniteDreadTokens, 0, 1}
	};
	loader->loadConfig("survival", fields, sizeof(fields) / sizeof(fields[0]));
}
