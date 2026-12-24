#include "list.h"
#include "reload.h"
#include "modules/modmenu/include/modmenu.h"
#include "modules/modmenu/backend.h"

#define WHITE (0x80ffffff)
#define AQUA (0x80e8df64)
#define MUTED (0x80b8b8b8)
#define ROWS (6)

typedef enum settingsPage {
	CLOSED, READ_LIST, READ_HEADERS, EDIT, DISCARD, WRITE_LIST, SAVED, ERROR_PAGE
} settingsPage_e;

const moduleApi_t* loader;
const loaderInfo_t* info;
static const modMenuApi_t* menu;
static const moduleReload_t* reload;
static settingsPage_e page;
static int cursor, first, scanned, standalone;
static u32 previous, releaseMask;
static const char* notice;

static void box(float x, float y, float w, float h, u32 color)
{
	if (menu)
		menu->drawBox(x, y, w, h, color);
	else
		menuBackendBox(x, y, w, h, color);
}

static void text(float x, float y, u32 color, const char* s)
{
	if (menu)
		menu->drawText(x, y, color, s);
	else
		menuBackendText(x, y, color, s);
}

static char* number(char* out, u32 value)
{
	char digits[12];
	int n = 0;
	do {
		digits[n++] = '0' + value % 10;
		value /= 10;
	} while (value);
	while (n)
		*out++ = digits[--n];
	*out = 0;
	return out;
}

static void draw(void)
{
	char buf[32];
	box(0, 0, 1, 1, 0x50000000);
	box(.072f, .087f, .856f, .826f, 0x80606060);
	box(.08f, .097f, .84f, .806f, 0x80181818);
	box(.08f, .097f, .84f, .079f, 0x80000055);
	text(.11f, .113f, WHITE, "Mod Loader Settings");
	text(.725f, .113f, WHITE, loader->region == 1 ? "NTSC-U" : loader->region == 2 ? "PAL" :
	     loader->region == 3 ? "NTSC-J" : "NTSC-K");
	if (info) {
		char* end = number(buf, info->table->count);
		*end++ = '/';
		number(end, DL_MODULE_LIMIT);
		text(.11f, .20f, MUTED, "Loaded");
		text(.265f, .20f, WHITE, buf);
		text(.415f, .20f, MUTED, "Free bytes");
		number(buf, info->available);
		text(.625f, .20f, AQUA, buf);
		float used = info->capacity > info->available
		                 ? (float)(info->capacity - info->available) / info->capacity
		                 : 0.0f;
		u32 tenths = (u32)(used * 1000.0f + 0.5f);
		end = number(buf, tenths / 10);
		*end++ = '.';
		*end++ = '0' + tenths % 10;
		*end++ = '%';
		*end = 0;
		box(.11f, .268f, .64f, .016f, 0x80444444);
		if (used > 0)
			box(.11f, .268f, .64f * used, .016f, DL_PROGRESS_COLOR);
		text(.765f, .25f, WHITE, buf);
	}
	if (page != EDIT) {
		const char* msg = notice;
		const char* hint = 0;
		switch (page) {
			case READ_LIST: case READ_HEADERS: msg = "Reading module settings..."; break;
			case WRITE_LIST: msg = "Saving modules.txt..."; break;
			case DISCARD: msg = "Discard unsaved changes?"; hint = "\x10 Discard     \x12 Keep editing"; break;
			case SAVED:
				msg = "Module list saved.";
				hint = reload && reload->request(0) ? "\x10 Reload now    \x12 Later" : "\x12 Close   Reload from a menu";
				break;
			case ERROR_PAGE: hint = "\x12 Close"; break;
			default: break;
		}
		if (msg)
			text(.14f, .44f, WHITE, msg);
		if (hint)
			text(.14f, .59f, AQUA, hint);
		return;
	}
	for (int j = 0; j < ROWS && first + j < entryCount; ++j) {
		int i = first + j;
		settingsEntry_t* e = &entries[i];
		float y = .315f + j * .066f;
		u32 color = i == cursor ? WHITE : MUTED;
		if (i == cursor)
			box(.10f, y - .008f, .785f, .062f, 0x80000065);
		if (e->original != e->selected)
			text(.103f, y, AQUA, "*");
		text(.13f, y, color, i == locked ? "Loader Settings" : e->name);
		text(.596f, y, i == locked || e->selected ? AQUA : color,
		     i == locked ? "Locked" : labels[e->selected]);
	}
	if (entryCount > ROWS) {
		box(.895f, .31f, .008f, .393f, 0x80444444);
		box(.895f, .31f + .393f * first / entryCount, .008f, .393f * ROWS / entryCount, WHITE);
	}
	if (!notice) {
		number(buf, entries[cursor].memory);
		text(.116f, .731f, MUTED, entries[cursor].memory ? "Module bytes" : "File unavailable");
		if (entries[cursor].memory)
			text(.38f, .731f, WHITE, buf);
		text(.637f, .731f, MUTED, info->root[0] == 'm' ? "USB" : "HostFS");
	} else {
		text(.116f, .731f, WHITE, notice);
	}
	box(.08f, .817f, .84f, .086f, 0x80303030);
	text(.103f, .837f, WHITE, "\x10 On/off   Left/Right: Mode   \x13 Save   \x12 Back");
}

static int handle(u32 pressed)
{
	if (page == EDIT) {
		if (pressed & 0x1000)
			page = listChanged() ? DISCARD : CLOSED;
		else if (pressed & 0x2000)
			page = WRITE_LIST;
		else if (pressed & 0x0c50) {
			int delta = pressed & 0x400 ? -ROWS : pressed & 0x800 ? ROWS : pressed & 0x10 ? -1 : 1;
			cursor = (cursor + entryCount + delta % entryCount) % entryCount;
			if (cursor < first)
				first = cursor;
			if (cursor >= first + ROWS)
				first = cursor - ROWS + 1;
			notice = 0;
		} else if (pressed & 0x40a0) {
			notice = changeEntry(cursor, pressed & 0x80 ? -1 : pressed & 0x20 ? 1 : 0);
		}
	} else if (page == DISCARD) {
		if (pressed & 0x1000)
			page = EDIT;
		else if (pressed & 0x4000)
			page = CLOSED;
	} else if (page == SAVED) {
		if (pressed & 0x1000)
			page = CLOSED;
		else if ((pressed & 0x4000) && reload && reload->request(1))
			page = CLOSED;
	} else if (page == ERROR_PAGE && (pressed & 0x1000)) {
		page = CLOSED;
	}
	if (page != CLOSED)
		draw();
	return page != CLOSED;
}

static void drawStandalone(void)
{
	u32 buttons = menuBackendButtons(loader->mode);
	u32 pressed = buttons & ~previous;
	previous = buttons;
	menuBackendCapture(loader->mode);
	if (page != CLOSED && !handle(pressed))
		releaseMask = buttons;
}

static void deactivate(void)
{
	if (standalone)
		menuBackendDeactivate();
	else if (menu && page != CLOSED)
		menu->setModal(0);
	previous = releaseMask = 0;
	standalone = 0;
	page = CLOSED;
	menu = 0;
}

static int canReload(void)
{
	return page == CLOSED || page == SAVED;
}

static int openSettings(void)
{
	if (page != CLOSED || standalone)
		return 0;
	menu = modmenuFind(loader);
	if (menu && !menu->setModal(handle))
		return 0;
	standalone = !menu;
	info = loader->findService(DL_LOADER_INFO_SERVICE, 1);
	cursor = first = scanned = 0;
	notice = 0;
	page = READ_LIST;
	return 1;
}

static const loaderSettings_t settings = {openSettings};

int moduleInit(const moduleApi_t* api)
{
	loader = api;
	api->publishService(DL_SETTINGS_SERVICE, 1, &settings);
	api->restrictContexts(DL_CONTEXT_LOCAL | DL_CONTEXT_CAMPAIGN);
	api->setLifecycle(0, deactivate);
	reload = moduleReloadFind(api);
	if (reload)
		reload->allow(canReload);
	return 0;
}

void moduleUpdate(void)
{
	const modMenuApi_t* current = modmenuFind(loader);
	if (current != menu) {
		deactivate();
		menu = current;
	}
	if (!menu && !menuBackendReady(loader->mode)) {
		deactivate();
		return;
	}
	u32 buttons = menu ? menu->getButtons() : menuBackendButtons(loader->mode);
	if (page == CLOSED) {
		if (standalone && !(buttons & releaseMask)) {
			menuBackendDeactivate();
			standalone = 0;
			releaseMask = 0;
		}
		int open = (buttons & DL_SETTINGS_COMBO) == DL_SETTINGS_COMBO && (previous & DL_SETTINGS_COMBO) != DL_SETTINGS_COMBO;
		previous = buttons;
		if (open)
			openSettings();
	} else if (page == READ_LIST) {
		notice = loadList();
		page = notice ? ERROR_PAGE : READ_HEADERS;
	} else if (page == READ_HEADERS) {
		inspectEntry(scanned++);
		if (scanned == entryCount)
			page = EDIT;
	} else if (page == WRITE_LIST) {
		notice = saveList();
		page = notice ? ERROR_PAGE : SAVED;
	}
	if (standalone)
		menuBackendUpdate(loader->mode, drawStandalone);
}
