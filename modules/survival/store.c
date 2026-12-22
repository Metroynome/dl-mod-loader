#include "include/game.h"

/* Forge store data shared by maps using the Torval v35 layout. */
typedef struct survivalStore {
	/* 0x00 */ Moby* boundMoby;
	/* 0x04 */ int index;
	/* 0x08 */ u8 disableDuringRound;
	/* 0x09 */ u8 radarEnabled;
	/* 0x0a */ u8 radarType;
	/* 0x0b */ u8 radarTeam;
	/* 0x0c */ u8 interaction;
	/* 0x0d */ u8 padding[3];
	/* 0x10 */ void* getStore;
	/* 0x14 */ int page[2];
	/* 0x1c */ int row[2];
	/* 0x24 */ u8 open[2];
} survivalStore_t;

/* The map owns input, prices and purchases. Draw once per visible store. */
int updateStores(void)
{
	if (!map.stores || !map.drawStore)
		return 0;

	int visible = 0;
	for (int i = 0; i < map.storeCount; ++i) {
		Moby* mob = map.stores[i];
		if (!mob || mob->OClass != 0x4100 || mobyIsDestroyed(mob))
			continue;
		survivalStore_t* store = mob->PVar;
		if (!store || !store->getStore)
			continue;
		if (shopAlwaysOpen && store->disableDuringRound) {
			store->disableDuringRound = 0;
			if (!mob->State)
				mobySetState(mob, 1, -1);
		}
		if (store->open[0] || store->open[1]) {
			map.drawStore(mob);
			visible = 1;
		}
	}
	return visible;
}
