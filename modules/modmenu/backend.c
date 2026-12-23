/* Campaign rendering uses librac4 tables; multiplayer uses regional overlay bindings. */
#include "module.h"
#include "backend.h"
#include <librac4/graphics.h>
#include <librac4/game.h>
#include <librac4/pad.h>
#include "campaign.h"

#define WORD(address) (*(volatile u32*)(address))

#if DL_MODULE_REGION == 2
#define MP_PAD_TABLE     (0x0021de60)
#define MP_PAD_FALLBACK  (0x001ee680)
#define MP_MENU_ID       (0x003434b8)
#define MP_MENU_TEXT     (0x005bf230)
#define MP_MENU_WIDTH    (0x005bee68)
#define MP_MENU_BOX      (0x0069d3c0)
#define MP_MENU_SOUND    (0x00670a70)
#define MP_GAME_TEXT     (0x004da228)
#define MP_GAME_WIDTH    (0x004d9f38)
#define MP_GAME_BOX      (0x005c28f0)
#define MP_GAME_SOUND    (0x00593a48)
#define MP_PAUSE_CALL    (0x005644b4)
#define MP_PAUSE_ADD     (0x00563fd8)
#define MP_PAUSE_CLOSE   (0x00564d10)
#elif DL_MODULE_REGION == 3 || DL_MODULE_REGION == 4
#define MP_PAD_TABLE     (0x002385e0)
#define MP_PAD_FALLBACK  (0x00208e40)
#define MP_MENU_ID       (0x0035dcb8)
#define MP_MENU_TEXT     (0x005d8bf0)
#define MP_MENU_WIDTH    (0x005d8828)
#define MP_MENU_BOX      (0x006b4fe8)
#define MP_MENU_SOUND    (0x00688658)
#define MP_GAME_TEXT     (0x004f3078)
#define MP_GAME_WIDTH    (0x004f2d88)
#define MP_GAME_BOX      (0x005d9a28)
#define MP_GAME_SOUND    (0x005aab40)
#define MP_PAUSE_CALL    (0x0057b65c)
#define MP_PAUSE_ADD     (0x0057b180)
#define MP_PAUSE_CLOSE   (0x0057beb8)
#else
#define MP_PAD_TABLE     (0x0021ddd8)
#define MP_PAD_FALLBACK  (0x001ee600)
#define MP_MENU_ID       (0x003434b8)
#define MP_MENU_TEXT     (0x005be058)
#define MP_MENU_WIDTH    (0x005bdc90)
#define MP_MENU_BOX      (0x00699c08)
#define MP_MENU_SOUND    (0x0066d468)
#define MP_GAME_TEXT     (0x004d8420)
#define MP_GAME_WIDTH    (0x004d8130)
#define MP_GAME_BOX      (0x005be610)
#define MP_GAME_SOUND    (0x0058f918)
#define MP_PAUSE_CALL    (0x005605d4)
#define MP_PAUSE_ADD     (0x005600f8)
#define MP_PAUSE_CLOSE   (0x00560e30)
#endif

typedef void (*rawPadCallback_t)(void*, u8*, int, void*);

typedef struct capturedPad {
	/* 0x00 */ struct PAD* pad;
	/* 0x04 */ rawPadCallback_t original;
	/* 0x08 */ u8 sample[32];
} capturedPad_t;

static capturedPad_t captured[4];
static void (*openPauseMenu)(void);
static int ready;
static u32 currentMode, pauseCall, pauseOriginal, pauseAdd, pauseClose;
static u32 frameSubmit, frameOriginal[2];
static u32 frameTrampoline[4] __attribute__((aligned(16)));
static void (*updateMenu)(void);
static int updating;
static float campaignTextScale = 1.0f;

static void flush(void)
{
	((void (*)(int))0x126e20)(0);
	((void (*)(int))0x126e20)(2);
}

static void submitFrame(void)
{
	/* Campaign VU packets must be appended before submission. Drawing from
	 * sceGsSyncV can modify a chain which the VU is already processing. */
	if (!updating && updateMenu) {
		updating = 1;
		/* Boot screens alternate between regular and double-size glyphs.
		 * Measure once before layout without changing the game's font. */
		campaignTextScale = 1.0f;
		if (menuBackendLevel() < 0 && gfxGetFontWidth("MMMM", -1, 1.0f) > 80)
			campaignTextScale = .5f;
		updateMenu();
		updating = 0;
	}
	((void (*)(void))frameTrampoline)();
}

static void restoreFrame(void)
{
	u32 jump = 0x08000000 | ((u32)submitFrame >> 2);
	if (frameSubmit && WORD(frameSubmit) == jump) {
		WORD(frameSubmit) = frameOriginal[0];
		WORD(frameSubmit + 4) = frameOriginal[1];
		flush();
	}
	frameSubmit = 0;
}

void menuBackendUpdate(u32 mode, void (*update)(void))
{
	u32 address;
	if (!menuBackendReady(mode)) {
		restoreFrame();
		update();
		return;
	}
	if (mode == DL_MODE_MULTIPLAYER) {
		update();
		return;
	}
	address = GetAddressImmediate(&vaFrameSubmit);
	if (frameSubmit && frameSubmit != address)
		restoreFrame();
	updateMenu = update;
	if (!address || frameSubmit == address)
		return;
	/* These two displaced instructions contain no PC-relative operations. */
	if (WORD(address) != 0x27bdffe0 || (WORD(address + 4) & 0xffff0000) != 0x3c020000)
		return;
	frameOriginal[0] = frameTrampoline[0] = WORD(address);
	frameOriginal[1] = frameTrampoline[1] = WORD(address + 4);
	frameTrampoline[2] = 0x08000000 | ((address + 8) >> 2);
	frameTrampoline[3] = 0;
	frameSubmit = address;
	WORD(address) = 0x08000000 | ((u32)submitFrame >> 2);
	WORD(address + 4) = 0;
	flush();
}

static void captureRaw(void* controller, u8* sample, int size, void* context)
{
	int i, j;
	for (i = 0; i < 4; ++i) {
		capturedPad_t* slot = &captured[i];
		if (slot->pad != controller)
			continue;
		for (j = 0; j < 32; ++j)
			slot->sample[j] = j < size ? sample[j] : 0;
		for (j = 2; j < size; ++j)
			sample[j] = j < 4 ? 255 : j < 8 ? 127 : 0;
		if (slot->original)
			slot->original(controller, sample, size, context);
		return;
	}
}

static struct PAD* currentPad(int index)
{
	struct PAD* pad;
	if (index >= PAD_PORT_MAX)
		return 0;
	if (currentMode == DL_MODE_CAMPAIGN)
		return padGetPad(index);
	pad = ((struct PAD**)MP_PAD_TABLE)[index];
	return pad || index ? pad : (struct PAD*)MP_PAD_FALLBACK;
}

static int multiplayerGameCode(void)
{
#if DL_MODULE_REGION == 1
	return WORD(0x21e1ec) || (WORD(0x220268) == 1 && Level != 0);
#else
	return Level > 0 && Level != 39;
#endif
}

int menuBackendReady(u32 mode)
{
	u32 text, width, box;
	if (currentMode != mode) {
		menuBackendDeactivate();
		currentMode = mode;
	}
	if (mode == DL_MODE_CAMPAIGN) {
		text = GetAddressImmediate(&vaDrawTextFunc);
		width = GetAddressImmediate(&vaGetTextWidthFunc);
		box = GetAddressImmediate(&vaDrawBoxFunc);
		/* Overlay contents must be present before calling its renderer. */
		ready = text && width && box && WORD(text) == 0x27bdff20 &&
		        WORD(width) == 0x27bdff80 && WORD(box) == 0x27bdff90;
	} else {
		int game = multiplayerGameCode();
		text = game ? MP_GAME_TEXT : MP_MENU_TEXT;
		width = game ? MP_GAME_WIDTH : MP_MENU_WIDTH;
		box = game ? MP_GAME_BOX : MP_MENU_BOX;
		ready = WORD(text) == 0x27bdff20 && WORD(width) == 0x27bdff80 &&
		        WORD(box) == 0x27bdff90 && WORD(game ? MP_GAME_SOUND : MP_MENU_SOUND) == 0x27bdffe0;
#if DL_MODULE_REGION == 1
		ready = ready && WORD(0x0022026c) == 1 && (Level == 0 || game);
#endif
	}
	return ready;
}

int menuBackendLevel(void)
{
	if (currentMode == DL_MODE_CAMPAIGN && GetAddressImmediate(&vaPauseCall) == 0)
		return -1; /* Includes Battledome's mission -1 boot-menu sentinel. */
	return currentMode == DL_MODE_MULTIPLAYER && Level == 0 ? 39 : Level;
}

void menuBackendDrawHint(void)
{
	const char* hint = "Press L3 + R3 to open Mod Menu";
	/* libdl's active menu and Local Play staging slot (0x19). */
	u32 active = WORD(0x011c7108);
	if (active && active == WORD(0x011c70c8)) {
		/* Match Horizon's right-aligned staging prompt. */
		((void (*)(u32, const char*, long, u64, u64, u64, float, float, float, float, float, float))MP_MENU_TEXT)
			(0x80ffffff, hint, -1, 2, 1, 0x80000000, SCREEN_WIDTH - 20, 0, .7f, .7f, 1, 1);
	} else if (WORD(MP_MENU_ID) == 0xff) {
		menuBackendText(.5f - menuBackendWidth(hint) * .5f, .91f, 0x80ffffff, hint);
	}
}

int menuBackendPopupReady(u32 mode)
{
	return menuBackendReady(mode);
}

u32 menuBackendButtons(u32 mode)
{
	struct PAD* pad = currentPad(0);
	const u8* sample;
	(void)mode;
	if (!ready || !pad)
		return 0;
	sample = captured[0].pad == pad ? captured[0].sample : pad->rdata;
	return (~(sample[2] | (sample[3] << 8))) & 0xffff;
}

/*
 * NAME : menuBackendPressure
 * DESCRIPTION : Read D-pad pressure from the same sample used by menu input.
 * NOTES : Digital-only controllers use medium pressure for held scrolling.
 * ARGS : Left or right D-pad button.
 * RETURN : Pressure from 0 through 255.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
int menuBackendPressure(u32 button)
{
	struct PAD* pad = currentPad(0);
	const u8* sample;
	int index = button == 0x20 ? 8 : button == 0x80 ? 9 : -1;
	if (!ready || !pad || index < 0)
		return 0;
	sample = captured[0].pad == pad ? captured[0].sample : pad->rdata;
	if ((sample[2] | (sample[3] << 8)) & button)
		return 0;
	return sample[1] == 0x79 && sample[index] ? sample[index] : 128;
}

/*
 * NAME : capturedStick
 * DESCRIPTION : Read an analog stick before menu input blocking.
 * NOTES : Digital controllers return a centered stick.
 * ARGS : First stick byte in the raw pad sample.
 * RETURN : Horizontal byte followed by vertical byte.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
static u32 capturedStick(int offset)
{
	struct PAD* pad = currentPad(0);
	const u8* sample;
	if (!ready || !pad)
		return 0x7f7f;
	sample = captured[0].pad == pad ? captured[0].sample : pad->rdata;
	if ((sample[1] & 0xf0) != 0x70)
		return 0x7f7f;
	return sample[offset] | (sample[offset + 1] << 8);
}

/*
 * NAME : menuBackendRightStick
 * DESCRIPTION : Expose the captured right stick for popup movement.
 * NOTES :
 * ARGS :
 * RETURN : Raw X/Y bytes, centered at 127.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u32 menuBackendRightStick(void)
{
	return capturedStick(4);
}

/*
 * NAME : menuBackendLeftStick
 * DESCRIPTION : Expose the captured left stick for keypad navigation.
 * NOTES :
 * ARGS :
 * RETURN : Raw X/Y bytes, centered at 127.
 * AUTHOR : Troy "Metroynome" Pruitt
 */
u32 menuBackendLeftStick(void)
{
	return capturedStick(6);
}

void menuBackendCapture(u32 mode)
{
	int i, j;
	(void)mode;
	for (i = 0; i < 4; ++i) {
		struct PAD* pad = currentPad(i);
		u8* bytes = (u8*)pad;
		if (!pad)
			continue;
		if (!captured[i].pad) {
			captured[i].pad = pad;
			captured[i].original = (rawPadCallback_t)pad->RawPadInputCallback;
			for (j = 0; j < 32; ++j)
				captured[i].sample[j] = pad->rdata[j];
			pad->RawPadInputCallback = captureRaw;
		}
		for (j = 0x100; j < 0x180; j += 4)
			*(u32*)(bytes + j) = 0;
		for (j = 0x1a0; j < 0x1cc; j += 4)
			*(u32*)(bytes + j) = 0;
		for (j = 0x1e0; j < 0x34c; j += 4)
			*(u32*)(bytes + j) = 0;
		for (j = 0x354; j < 0x54c; j += 4)
			*(u32*)(bytes + j) = 0;
		for (j = 2; j < 32; ++j)
			pad->rdata[j] = j < 4 ? 255 : j < 8 ? 127 : 0;
	}
}

/*
 * NAME : menuBackendResume
 * DESCRIPTION : Invoke the campaign Continue action for the local menu player.
 * NOTES : Decode its verified CloseMenu call rather than duplicating regional tables.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void menuBackendResume(void)
{
	u32 address, call;
	if (!ready || currentMode != DL_MODE_CAMPAIGN)
		return;
	address = GetAddressImmediate(&vaPauseClose);
	if (!address || WORD(address) != 0x27bdfff0 || WORD(address + 0x40) != 0x2405ffff)
		return;
	call = WORD(address + 0x3c);
	if ((call >> 26) == 3)
		((void (*)(int, int))((call & 0x03ffffff) << 2))(0, -1);
}

void menuBackendRelease(void)
{
	int i;
	for (i = 0; i < 4; ++i) {
		capturedPad_t* slot = &captured[i];
		if (slot->pad && slot->pad->RawPadInputCallback == captureRaw)
			slot->pad->RawPadInputCallback = slot->original;
		slot->pad = 0;
		slot->original = 0;
	}
}

void menuBackendBox(float x, float y, float width, float height, u32 color)
{
	if (currentMode == DL_MODE_CAMPAIGN) {
		gfxScreenSpaceBox(x, y, width, height, color);
	} else {
		float rect[8] __attribute__((aligned(16))) = {
			x, y, x + width, y, x, y + height, x + width, y + height
		};
		u32 data[11] __attribute__((aligned(16))) = {
			8, 0, 0x5c97ac, 0, 0, 0xbe130000, color, color, color, color, 2
		};
		u32 draw = multiplayerGameCode() ? MP_GAME_BOX : MP_MENU_BOX;
		((void (*)(const float*, const u32*))draw)(rect, data);
	}
}

void menuBackendText(float x, float y, u32 color, const char* text)
{
	if (currentMode == DL_MODE_CAMPAIGN) {
		float scale = campaignTextScale;
		gfxScreenSpaceText(x * SCREEN_WIDTH, y * SCREEN_HEIGHT, scale, scale, color, text, -1, 0);
	} else {
		u32 draw = multiplayerGameCode() ? MP_GAME_TEXT : MP_MENU_TEXT;
		((void (*)(u32, const char*, long, u64, u64, u64, float, float, float, float, float, float))draw)
			(color, text, -1, 0, 1, 0x80000000, x * SCREEN_WIDTH, y * SCREEN_HEIGHT, 1, 1, 1, 1);
	}
}

float menuBackendWidth(const char* text)
{
	u32 width;
	if (currentMode == DL_MODE_CAMPAIGN)
		return (float)gfxGetFontWidth(text, -1, campaignTextScale) / SCREEN_WIDTH;
	width = multiplayerGameCode() ? MP_GAME_WIDTH : MP_MENU_WIDTH;
	return (float)((int (*)(const char*, int, float))width)(text, -1, 1) / SCREEN_WIDTH;
}

static void pauseOpen(long menu)
{
	/* Campaign owns a separate pause renderer and captured frame buffers.
	 * Keep that renderer alive until our overlay closes instead of drawing
	 * while its teardown restores the normal gameplay VU chains. */
	if (currentMode == DL_MODE_MULTIPLAYER)
		((void (*)(long))pauseClose)(menu);
	if (openPauseMenu)
		openPauseMenu();
}

static void pauseButton(long menu, u64 label, u64 callback, u8 flags)
{
	(void)label;
	(void)callback;
	((void (*)(long, const char*, void*, u8))pauseAdd)(menu, "MOD MENU", pauseOpen, flags);
}

static void restorePause(void)
{
	u32 jump = 0x0c000000 | ((u32)pauseButton >> 2);
	if (pauseCall && WORD(pauseCall) == jump) {
		WORD(pauseCall) = pauseOriginal;
		flush();
	}
	pauseCall = 0;
}

void menuBackendPause(u32 mode, void (*openMenu)(void))
{
	u32 call, add, close;
	u32 jump = 0x0c000000 | ((u32)pauseButton >> 2);
	openPauseMenu = openMenu;
	if (mode == DL_MODE_CAMPAIGN) {
		call = GetAddressImmediate(&vaPauseCall);
		add = GetAddressImmediate(&vaPauseButton);
		close = GetAddressImmediate(&vaPauseClose);
	} else {
		call = multiplayerGameCode() && ready ? MP_PAUSE_CALL : 0;
		add = MP_PAUSE_ADD;
		close = MP_PAUSE_CLOSE;
	}
	if (pauseCall && pauseCall != call)
		restorePause();
	if (!call || !add || !close)
		return;
	if (WORD(call) == (0x0c000000 | (add >> 2))) {
		pauseCall = call;
		pauseOriginal = WORD(call);
		pauseAdd = add;
		pauseClose = close;
		WORD(call) = jump;
		flush();
	}
}

void menuBackendDeactivate(void)
{
	menuBackendRelease();
	restorePause();
	restoreFrame();
	updateMenu = 0;
	ready = 0;
	openPauseMenu = 0;
}

/*
 * NAME : menuBackendAdjust
 * DESCRIPTION : Play the native Music Volume left/right adjustment sound.
 * NOTES : Campaign uses the verified Continue wrapper's GuiMain sound call.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void menuBackendAdjust(void)
{
	u32 address, call;
	if (!ready)
		return;
	if (currentMode == DL_MODE_CAMPAIGN) {
		address = GetAddressImmediate(&vaPauseClose);
		if (!address || WORD(address) != 0x27bdfff0 || WORD(address + 0x2c) != 0x24040005)
			return;
		call = WORD(address + 0x28);
		if ((call >> 26) == 3)
			((void (*)(int))((call & 0x03ffffff) << 2))(0x11);
	} else if (ready) {
		address = multiplayerGameCode() ? MP_GAME_SOUND : MP_MENU_SOUND;
		((void (*)(int, int, void*))address)(0x11, 0, 0);
	}
}

/*
 * NAME : menuBackendNavigate
 * DESCRIPTION : Play Deadlocked's native multiplayer menu navigation sound.
 * NOTES : Campaign sound addresses require separate regional verification.
 * ARGS :
 * RETURN :
 * AUTHOR : Troy "Metroynome" Pruitt
 */
void menuBackendNavigate(void)
{
	u32 address;
	if (!ready || currentMode != DL_MODE_MULTIPLAYER)
		return;
	address = multiplayerGameCode() ? MP_GAME_SOUND : MP_MENU_SOUND;
	((void (*)(int, int, void*))address)(0x10, 0, 0);
}
