#include "cheats.h"
#include "../cheats.h"
#include "session.h"
#include <librac4/game.h>
#include <librac4/interop.h>
#include <string.h>

#define WORD(address) (*(volatile u32*)(address))
#define NATIVE(address, type) ((type)GetAddressImmediate(&(address)))
#define CHEAT_DESCRIPTOR_BYTES (0x78)
#define CHEAT_SCREEN (0x14)
#define CHEAT_COUNT (2)

static void createWidgets(void);
static void toggleCheat(void* unused, int previous);
static void toggleHealth(void* unused, int previous);
static void refreshText(void);

static const moduleApi_t* api;
static u32 trampoline[4] __attribute__((aligned(16)));
static u32 savedWords[2], savedDescriptor[CHEAT_COUNT * CHEAT_DESCRIPTOR_BYTES / 4];
static int active, created, ownerLevel, openingFrames;

static VariableAddress_t vaCreate = {
#if RAC4_NTSCU
	.Battledome = 0x00612808,
	.Catacrom = 0x005c2ff8
#endif
};
static VariableAddress_t vaDescriptor = {
#if RAC4_NTSCU
	.Battledome = 0x003b8c78,
	.Catacrom = 0x003b1848
#endif
};
static VariableAddress_t vaScreen = {
#if RAC4_NTSCU
	.Battledome = 0x002232e0,
	.Catacrom = 0x00222d60
#endif
};
static VariableAddress_t vaActivated = {
#if RAC4_NTSCU
	.Battledome = 0x0021de30,
	.Catacrom = 0x0021de30
#endif
};
static VariableAddress_t vaElement = {
#if RAC4_NTSCU
	.Battledome = 0x005e24f0,
	.Catacrom = 0x00592da8
#endif
};
static VariableAddress_t vaText = {
#if RAC4_NTSCU
	.Battledome = 0x00659e90,
	.Catacrom = 0x00609e80
#endif
};
static VariableAddress_t vaPushScreen = {
#if RAC4_NTSCU
	.Battledome = 0x005dbab8,
	.Catacrom = 0x0058c370
#endif
};
static VariableAddress_t vaCancel = {
#if RAC4_NTSCU
	.Battledome = 0x0060dd80,
	.Catacrom = 0x005be570
#endif
};
static VariableAddress_t vaSelection = {
#if RAC4_NTSCU
	.Battledome = 0x003431d4,
	.Catacrom = 0x0033fd54
#endif
};

/*
 * NAME : refreshText
 * DESCRIPTION : Fill the native cheat row and wrapped description with our own strings.
 * NOTES : Native panel assets retain the game's Cheats layout and controller hints.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void refreshText(void)
{
	u32 screen = GetAddressImmediate(&vaScreen), descriptor = GetAddressImmediate(&vaDescriptor);
	u32 handle;
	int i, selection = (int)WORD(GetAddressImmediate(&vaSelection));
	if (!created)
		return;
	for (i = 0; i < CHEAT_COUNT; ++i) {
		u32 item = WORD(descriptor + i * CHEAT_DESCRIPTOR_BYTES + 0x70);
		int enabled = i ? coopCheatsInfiniteHealth() : coopCheatsUnlimitedDistance();
		if (item < 0x00100000 || item > 0x01ffffe8)
			continue;
		handle = NATIVE(vaElement, u32 (*)(u32, int))(item + 4, 3);
		NATIVE(vaText, void (*)(u32, const char*))(handle, i ? "Infinite Health" : "Unlimited Distance");
		handle = NATIVE(vaElement, u32 (*)(u32, int))(item + 4, 2);
		NATIVE(vaText, void (*)(u32, const char*))(handle, enabled ? "ON" : "OFF");
	}
	handle = NATIVE(vaElement, u32 (*)(u32, int))(screen, 0x0f);
	NATIVE(vaText, void (*)(u32, const char*))(handle,
	    selection == 1 ? "Keep both players at full health and prevent ordinary combat damage." :
	    "Explore separately without the co-op distance warning or collar explosion. Applies to both players.");
	/* Our cheats do not require campaign skill points. */
	handle = NATIVE(vaElement, u32 (*)(u32, int))(screen, 0x0e);
	NATIVE(vaText, void (*)(u32, const char*))(handle, "");
}

/*
 * NAME : toggleCheat
 * DESCRIPTION : Change our session setting through the native Cheats input handler.
 * NOTES : No campaign cheat byte or save setting is changed.
 * ARGS : Native descriptor and direction, unused for a two-value toggle.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void toggleCheat(void* unused, int previous)
{
	(void)unused;
	(void)previous;
	coopCheatsSetUnlimitedDistance(!coopCheatsUnlimitedDistance());
	refreshText();
}

/*
 * NAME : toggleHealth
 * DESCRIPTION : Toggle infinite health through the native Cheats input handler.
 * NOTES : Applies to both players without changing the campaign save.
 * ARGS : Native descriptor and direction, unused.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void toggleHealth(void* unused, int previous)
{
	(void)unused;
	(void)previous;
	coopCheatsSetInfiniteHealth(!coopCheatsInfiniteHealth());
	refreshText();
}

/*
 * NAME : createWidgets
 * DESCRIPTION : Reuse native Cheats construction for module-owned entries.
 * NOTES : Row limits and the borrowed campaign cheat byte are restored before returning.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static void createWidgets(void)
{
	u32 create = GetAddressImmediate(&vaCreate), descriptor = GetAddressImmediate(&vaDescriptor);
	u32 activated = GetAddressImmediate(&vaActivated);
	u8 savedCheat;
	int i;
	if (!active) {
		((void (*)(void))trampoline)();
		return;
	}
	memcpy(savedDescriptor, (void*)descriptor, sizeof(savedDescriptor));
	for (i = 0; i < CHEAT_COUNT; ++i) {
		u32 entry = descriptor + i * CHEAT_DESCRIPTOR_BYTES;
		memcpy((void*)entry, savedDescriptor, CHEAT_DESCRIPTOR_BYTES);
		WORD(entry) = 0;
		*(u8*)(entry + 4) = 0;
		WORD(entry + 8) = 2;
		WORD(entry + 0x14) = 0;
		WORD(entry + 0x18) = (u32)(i ? toggleHealth : toggleCheat);
		WORD(entry + 0x1c) = 442;
		WORD(entry + 0x20) = 441;
	}
	savedCheat = *(u8*)activated;
	*(u8*)activated = coopCheatsUnlimitedDistance() != 0;
	WORD(create + 0x1e4) = 0x24060002;
	WORD(create + 0x5e0) = 0x2ae20002;
	api->flushCache(0);
	api->flushCache(2);
	((void (*)(void))trampoline)();
	WORD(create + 0x1e4) = 0x2406000c;
	WORD(create + 0x5e0) = 0x2ae2000c;
	/* Only this requested construction uses our hook. Normal Cheats stays native. */
	WORD(create) = savedWords[0];
	WORD(create + 4) = savedWords[1];
	*(u8*)activated = savedCheat;
	created = 1;
	api->flushCache(0);
	api->flushCache(2);
	refreshText();
}

/*
 * NAME : coopCheatsMenuReset
 * DESCRIPTION : Restore the native constructor and borrowed descriptor on exit.
 * NOTES : A replaced overlay is never written through stale addresses.
 * ARGS : Loader cache service.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCheatsMenuReset(const moduleApi_t* loader)
{
	u32 create = GetAddressImmediate(&vaCreate);
	if (active && ownerLevel == Level && create) {
		if (coopSessionScreen() == CHEAT_SCREEN)
			NATIVE(vaCancel, void (*)(void))();
		if (created)
			memcpy((void*)GetAddressImmediate(&vaDescriptor), savedDescriptor, sizeof(savedDescriptor));
		if (WORD(create) == (0x08000000 | ((u32)createWidgets >> 2)) && !WORD(create + 4)) {
			WORD(create) = savedWords[0];
			WORD(create + 4) = savedWords[1];
			loader->flushCache(0);
			loader->flushCache(2);
		}
	}
	active = created = openingFrames = 0;
}

/*
 * NAME : coopCheatsMenuOpen
 * DESCRIPTION : Open the actual game Cheats screen with our own entry and description.
 * NOTES : Verified NTSC-U Cooperative Station and Catacrom layouts only.
 * ARGS : Loader cache service and native player.
 * RETURN : Nonzero after requesting the native screen.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int coopCheatsMenuOpen(const moduleApi_t* loader, int player)
{
	u32 create = GetAddressImmediate(&vaCreate);
	if (active || player != 0 || (Level != 21 && Level != 22) || !create ||
	    WORD(create) != 0x27bdffa0 || WORD(create + 4) != 0xffb00010 ||
	    WORD(create + 0x1e4) != 0x2406000c || WORD(create + 0x5e0) != 0x2ae2000c)
		return 0;
	api = loader;
	ownerLevel = Level;
	savedWords[0] = trampoline[0] = WORD(create);
	savedWords[1] = trampoline[1] = WORD(create + 4);
	trampoline[2] = 0x08000000 | ((create + 8) >> 2);
	trampoline[3] = 0;
	WORD(create) = 0x08000000 | ((u32)createWidgets >> 2);
	WORD(create + 4) = 0;
	active = 1;
	openingFrames = 0;
	loader->flushCache(0);
	loader->flushCache(2);
	/* Push the verified Cheats screen, not an Extras callback identified by prefix alone. */
	NATIVE(vaPushScreen, void (*)(int, int))(player, CHEAT_SCREEN);
	return 1;
}

/*
 * NAME : coopCheatsMenuUpdate
 * DESCRIPTION : Maintain our native description and restore campaign Cheats after closing.
 * NOTES : The native menu owns navigation, adjustment sounds and input consumption.
 * ARGS : Loader cache service.
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void coopCheatsMenuUpdate(const moduleApi_t* loader)
{
	int screen;
	if (!active)
		return;
	screen = coopSessionScreen();
	if (ownerLevel != Level || (created && screen != CHEAT_SCREEN) ||
	    (!created && ++openingFrames > 2 && screen >= 0 && screen != CHEAT_SCREEN)) {
		coopCheatsMenuReset(loader);
		return;
	}
	if (created)
		refreshText();
}
