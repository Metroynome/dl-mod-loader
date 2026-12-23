/* Exercise the editor against the loader grammar with simulated short I/O. */
#include <assert.h>
#define DL_REGION_NAME "ntscu"
#define DL_MODULE_REGION (1)
static struct loaderState state;
static struct moduleTable table;
#define MODULE_TABLE (&table)
#define STATE (&state)
#define MODULE_START (0x000a4000)
#include "../src/main.c"
static int testWrite(int fd, const char* data, int size);
#define SETTINGS_WRITE testWrite
#include "../modules/mod-loader-settings/list.c"

static char files[2][DL_LIST_BYTES + 1];
static int offset, fail;
#include "../modules/mod-loader-settings/main.c"

/* No Mod Menu service or binary. Simulate only the renderer and gamepad. */
int platformReloadMenu(const moduleApi_t* api) { return 0; }
static u32 held;
static int drawn, captured;
static const void* standaloneLookup(u32 id, u32 version)
{
	return id == DL_LOADER_INFO_SERVICE && version == 1 ? getLoaderInfo() : 0;
}
int menuBackendReady(u32 mode) { return 1; }
u32 menuBackendButtons(u32 mode) { return held; }
void menuBackendCapture(u32 mode) { captured = 1; }
void menuBackendDeactivate(void) { captured = 0; }
void menuBackendUpdate(u32 mode, void (*update)(void)) { update(); }
void menuBackendBox(float x, float y, float w, float h, u32 color) {}
void menuBackendText(float x, float y, u32 color, const char* value)
{
	if (same(value, "Loader Settings"))
		++drawn;
}


static int testOpen(const char* path, int flags, u16 mode)
{
	int fd = same(path, "modules.txt") ? 0 : 1;
	offset = 0;
	if (flags == 0x602)
		files[fd][0] = 0;
	return fd;
}

static int testClose(int fd)
{
	return 0;
}

static int testRead(int fd, void* dest, int size)
{
	int n = strlen(files[fd]) - offset;
	if (n > size)
		n = size;
	if (n > 9)
		n = 9;
	for (int i = 0; i < n; ++i)
		((char*)dest)[i] = files[fd][offset + i];
	offset += n;
	return n;
}

static int testWrite(int fd, const char* data, int size)
{
	if (fail && !fd && offset) {
		fail = 0;
		return -1;
	}
	if (size > 7)
		size = 7;
	for (int i = 0; i < size; ++i)
		files[fd][offset + i] = data[i];
	offset += size;
	files[fd][offset] = 0;
	return size;
}

int main(void)
{
	const char* src = "# test\r\nmod-loader-settings campaign,local\r\nforge.pal 3\nforge.ntscu\t0  // note\nmodmenu local\n";
	moduleApi_t api = {.open = testOpen, .close = testClose, .read = testRead};
	loader = &api;
	state.info.listPath = "modules.txt";
	state.poolStart = MODULE_START;
	state.poolEnd = MODULE_START + 4096;
	info = getLoaderInfo();
	strcpy(files[0], src);
	assert(!loadList() && locked == 0 && entryCount == 3);
	assert(changeEntry(0, 0) && changeEntry(0, 1) && !listChanged());
	entries[1].supported = 3;
	assert(!changeEntry(1, 0) && entries[1].selected == 3);
	entries[1].memory = 8192;
	assert(saveList() && !files[1][0]);
	entries[1].memory = 128;
	files[0][2] = 'w';
	assert(saveList() && !files[1][0]);
	strcpy(files[0], src);
	fail = 1;
	assert(saveList() && same(files[0], src) && same(files[1], src));
	assert(!saveList() && same(files[1], src));
	assert(same(files[0], "# test\r\nmod-loader-settings campaign,local\r\nforge.pal 3\nforge.ntscu\tcampaign,local  // note\nmodmenu local\n"));
	assert(!loadList() && entries[1].selected == 3 && !listChanged());
	api.version = DL_API_VERSION;
	api.findService = standaloneLookup;
	api.publishService = publishService;
	api.restrictContexts = restrictContexts;
	api.setLifecycle = setLifecycle;
	state.currentModule = 1;
	for (int mode = 1; mode <= 2; ++mode) {
		api.mode = api.context = mode;
		strcpy(files[0], "mod-loader-settings campaign,local\nmodmenu disabled\n");
		assert(moduleInit(&api) == 0);
		drawn = 0;
		held = mode == 1 ? 1 : 8;
		moduleUpdate();
		assert(page == CLOSED);
		held = 9;
		moduleUpdate();
		held = 0;
		for (int frame = 0; frame < 5; ++frame)
			moduleUpdate();
		assert(!menu && standalone && captured && page == EDIT && drawn);
		held = 0x1000;
		moduleUpdate();
		held = 0;
		moduleUpdate();
		assert(page == CLOSED && !captured);
		deactivate();
	}
	strcpy(files[0], "forge local\n");
	assert(loadList());
	return 0;
}
