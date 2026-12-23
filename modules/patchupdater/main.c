#include "module.h"
#include "reload.h"
#include "card-image.h"
#include "modules/modmenu/include/modmenu.h"

#define WORD(a) (*(volatile u32*)(a))
#define CHUNK (4096)
#ifdef _EE
#define POINTER_VALUE(p) ((u32)(p))
#else
#define POINTER_VALUE(p) ((uintptr_t)(p))
#endif
#define CARD_READ (1)
#define CARD_WRITE (2)
#define CARD_BACKUP (0x602)

#if DL_MODULE_REGION == 1
#define PATCH_PATH (0x00171928)
#define MENU_ID (0x003434b8)
#define CONNECTION (0x001af91c)
#define LEVEL (0x0021de10)
#elif DL_MODULE_REGION == 2
#define PATCH_PATH (0x001719a8)
#define MENU_ID (0x003434b8)
#define CONNECTION (0x001af99c)
#define LEVEL (0x0021de98)
#else
#define PATCH_PATH (0x001718a8)
#define MENU_ID (0x0035dcb8)
#define CONNECTION (0x001ca11c)
#define LEVEL (0x00238618)
#endif

typedef enum updateStep {
	IDLE, CONFIRM, SOURCE, CURRENT, BACKUP, CHECK_BACKUP, INSTALL, RESULT
} updateStep_e;

static const moduleApi_t* loader;
static const modMenuApi_t* menu;
static int tab, useHost, installed;
static updateStep_e step;
static const char* message;
static char target[32], backup[32];
static void* allocation;
static u8 *image, *original, *scratch;
static int (*resetLoader)(void);

static int equal(const u8* a, const u8* b, int n)
{
	for (int i = 0; i < n; ++i)
		if (a[i] != b[i])
			return 0;
	return 1;
}

static int validImage(const u8* bytes)
{
	const u32* w = (const u32*)bytes;
	return w[0] == 0 && w[1] == 0x991a && w[2] == 0x1b58 && w[3] == 0x1c &&
	       w[7] == 1 && w[12] == 0x00138d70 && w[13] == 8 && w[16] == 0x0877fc20 &&
	       w[CARD_IMAGE_SIZE / 4 - 2] == CARD_IMAGE_TAG &&
	       w[CARD_IMAGE_SIZE / 4 - 1] == cardImageCrc(bytes);
}

static int savePaths(const char* path)
{
	if (path[0] != '/' || path[1] != 'B' || path[7] != '-' ||
	    !equal((const u8*)path + 13, (const u8*)"RATCHET/patch.bin", 18))
		return 0;
	for (int i = 2; i < 7; ++i)
		if (path[i] < 'A' || path[i] > 'Z')
			return 0;
	for (int i = 8; i < 13; ++i)
		if (path[i] < '0' || path[i] > '9')
			return 0;
	for (int i = 0; i <= 30; ++i) {
		target[i] = path[i];
		backup[i] = i < 21 ? path[i] : "dlprev.bin"[i - 21];
	}
	backup[31] = 0;
	return 1;
}

#ifndef UPDATER_TEST
/* Retail core1 libmc. Only wait on commands this module successfully started. */
#define mcOpen ((int (*)(int, int, const char*, int))0x0013a160)
#define mcClose ((int (*)(int))0x0013a2c0)
#define mcSeek ((int (*)(int, int, int))0x0013a380)
#define mcRead ((int (*)(int, void*, int))0x0013a510)
#define mcWrite ((int (*)(int, const void*, int))0x0013a628)
#define mcSync ((int (*)(int, int*, int*))0x0013a7a0)
#define allocate ((void* (*)(int))0x0011ef60)
#define release ((void (*)(void*))0x0011efb0)

static int atMenu(void)
{
	return loader->context == DL_CONTEXT_LOCAL && loader->mode == DL_MODE_MULTIPLAYER &&
	       (WORD(LEVEL) == 0 || WORD(LEVEL) == 39) && !WORD(CONNECTION) && WORD(MENU_ID) == 0xff;
}

static int cardReady(void)
{
	return WORD(0x0013a160) == 0x27bdff70 && WORD(0x0013a2c0) == 0x27bdffb0 &&
	       WORD(0x0013a510) == 0x27bdff70 && WORD(0x0013a628) == 0x27bdff80 &&
	       WORD(0x0013a7a0) == 0x27bdff90 && WORD(0x0011ef60) == 0x27bdffd0 &&
	       WORD(0x0011efb0) == 0x27bdffd0 && savePaths((const char*)PATCH_PATH);
}
#endif

static int complete(int started)
{
	int result;
	return started == 0 && mcSync(0, 0, &result) == 1 ? result : -1;
}

/* Use an existing, full-length target without truncation. Only the separate
 * recovery file can be created. Always close before opening for verification. */
static int transfer(const char* path, int mode, u8* data, int compare)
{
	int fd = complete(mcOpen(0, 0, path, mode));
	if (fd < 0)
		return 0;
	int ok = mode == CARD_BACKUP ||
	         (complete(mcSeek(fd, 0, 2)) == CARD_IMAGE_SIZE && complete(mcSeek(fd, 0, 0)) == 0);
	for (int i = 0; ok && i < CARD_IMAGE_SIZE; i += CHUNK) {
		if (mode == CARD_READ) {
			ok = complete(mcRead(fd, compare ? scratch : data + i, CHUNK)) == CHUNK;
			if (ok && compare)
				ok = equal(scratch, data + i, CHUNK);
		} else {
			ok = complete(mcWrite(fd, data + i, CHUNK)) == CHUNK;
		}
	}
	return complete(mcClose(fd)) == 0 && ok;
}

static int readSource(void)
{
	int fd = loader->open(useHost ? "host0:patch.bin" : "mass:/patch.bin", 1, 0);
	if (fd < 0)
		return 0;
	int pos = 0;
	while (pos < CARD_IMAGE_SIZE) {
		int n = loader->read(fd, image + pos, CARD_IMAGE_SIZE - pos);
		if (n <= 0 || n > CARD_IMAGE_SIZE - pos)
			break;
		pos += n;
	}
	int exact = pos == CARD_IMAGE_SIZE && loader->read(fd, scratch, 1) == 0;
	return loader->close(fd) == 0 && exact && validImage(image);
}

static void finish(const char* text, int success)
{
	if (allocation)
		release(allocation);
	allocation = 0;
	message = text;
	installed = success;
	step = RESULT;
}

static void rollback(void)
{
	if (transfer(backup, CARD_READ, original, 1) &&
	    transfer(target, CARD_WRITE, original, 0) && transfer(target, CARD_READ, original, 1))
		return finish("Failed. Old patch restored.", 0);
	finish("Restore dlprev.bin!", 0);
}

static void advance(void)
{
	switch (step) {
		case SOURCE:
			if (!cardReady())
				return finish("Save path unavailable", 0);
			allocation = allocate(2 * CARD_IMAGE_SIZE + CHUNK + 63);
			if (!allocation)
				return finish("Not enough memory", 0);
			image = (u8*)allocation + ((64 - (POINTER_VALUE(allocation) & 63)) & 63);
			original = image + CARD_IMAGE_SIZE;
			scratch = original + CARD_IMAGE_SIZE;
			if (!readSource())
				return finish("Missing or invalid patch", 0);
			break;
		case CURRENT:
			if (!transfer(target, CARD_READ, original, 0))
				return finish("Check card in slot 1", 0);
			if (equal(original, image, CARD_IMAGE_SIZE))
				return finish("Already installed", 1);
			break;
		case BACKUP:
			if (!transfer(backup, CARD_BACKUP, original, 0))
				return finish("Backup failed. Check space.", 0);
			break;
		case CHECK_BACKUP:
			if (!transfer(backup, CARD_READ, original, 1))
				return finish("Backup check failed", 0);
			break;
		case INSTALL:
			if (!transfer(target, CARD_READ, original, 1))
				return finish("Card changed. Stopped.", 0);
			/* Finish readback before returning control to the game. */
			if (transfer(target, CARD_WRITE, image, 0) && transfer(target, CARD_READ, image, 1))
				return finish("Patch verified", 1);
			return rollback();
		default:
			return;
	}
	++step;
}

static int popup(u32 pressed)
{
	static const char* labels[] = {"", "", "Reading patch", "Reading card", "Saving backup",
	                               "Checking backup", "Writing and verifying"};
	menu->drawBox(.11f, .28f, .78f, .42f, 0x80606060);
	menu->drawBox(.12f, .29f, .76f, .40f, 0x80151515);
	menu->drawText(.155f, .33f, 0x80ffffff, "PATCH UPDATE   /   CARD 1");
	if (step == CONFIRM) {
		menu->drawText(.155f, .43f, 0x80ffffff, useHost ? "Install host0:patch.bin?" : "Install mass:/patch.bin?");
		menu->drawText(.155f, .51f, 0x80ffffff, "Replaces patch and backup.");
		menu->drawText(.155f, .60f, 0x80ffffff, "\x10 Install    \x12 Cancel");
		if (pressed & 0x1000) {
			step = IDLE;
			return 0;
		}
		if (pressed & 0x4000)
			step = SOURCE;
	} else if (step == RESULT) {
		menu->drawText(.155f, .43f, 0x80ffffff, message);
		if (installed && resetLoader) {
			menu->drawText(.155f, .51f, 0x80ffffff, "Then exit and re-enter MP.");
			menu->drawText(.155f, .60f, 0x80ffffff, "\x10 Reset loader   \x12 Later");
			if ((pressed & 0x4000) && !resetLoader()) {
				resetLoader = 0;
				return 1;
			}
		} else {
			if (installed)
				menu->drawText(.155f, .51f, 0x80ffffff, "Restart game to activate.");
			menu->drawText(.155f, .60f, 0x80ffffff, "\x10 OK");
		}
		if (pressed & 0x5000) {
			step = IDLE;
			return 0;
		}
	} else {
		menu->drawText(.155f, .43f, 0x80ffffff, labels[step]);
		menu->drawText(.155f, .51f, 0x80ffffff, "Keep card and drive in.");
		menu->drawBox(.155f, .61f, .68f, .03f, 0x80404040);
		menu->drawBox(.155f, .61f, .68f * (step - 1) / (INSTALL - 1), .03f, DL_PROGRESS_COLOR);
	}
	return 1;
}

static void choose(void* context)
{
	if (step == IDLE && atMenu() && menu->setModal(popup)) {
		useHost = context != 0;
		step = CONFIRM;
	}
}

static int canReload(void)
{
	return step == IDLE;
}

static void deactivate(void)
{
	if (tab > 0) {
		if (step != IDLE)
			menu->setModal(0);
		menu->removeTab(tab);
	}
	tab = 0;
	if (allocation)
		release(allocation);
	allocation = 0;
	step = IDLE;
}

int moduleInit(const moduleApi_t* api)
{
	if (api->version < DL_API_VERSION || api->size < sizeof(*api))
		return -1;
	loader = api;
	api->restrictContexts(DL_CONTEXT_LOCAL);
	api->setLifecycle(0, deactivate);
	const moduleReload_t* reload = moduleReloadFind(api);
	if (reload)
		reload->allow(canReload);
	resetLoader = (int (*)(void))api->findService(CARD_RESET_SERVICE, 1);
	return 0;
}

void moduleUpdate(void)
{
	static const modMenuItem_t fromUsb = {"Install from USB", MODMENU_ACTION, 0, 0, 0, 0, choose, 0};
	static const modMenuItem_t fromHost = {"Install from HostFS", MODMENU_ACTION, 0, 0, 0, 0, choose, (void*)1};
	if (!atMenu()) {
		if (tab > 0)
			deactivate();
		return;
	}
	if (step >= SOURCE && step <= INSTALL) {
		advance();
		return;
	}
	if (tab > 0)
		return;
	menu = modmenuFind(loader);
	if (!menu)
		return;
	tab = menu->addTab("patchupdater", "Patch Update", DL_MODE_MULTIPLAYER);
	if (tab <= 0)
		return;
	int usb = menu->addItem(tab, &fromUsb);
	int host = menu->addItem(tab, &fromHost);
	if (usb <= 0 || host <= 0)
		deactivate();
}
