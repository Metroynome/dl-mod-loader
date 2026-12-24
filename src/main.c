/* DL host module loader. No heap resizing or game allocator patches.
 * Flow: choose the current game's API -> read modules.txt -> validate and
 * load each image -> initialize/update only modules matching the active mode.
 * Memory: discovery at a0000; code, table and state follow. Modules start at
 * the aligned loader end, or at 02000000 when expanded EE RAM is available.
 */
#ifdef DL_CARD_BOOT
#include <sifrpc.h>
#include <sifcmd.h>
#include <kernel.h>
#endif
#include "dlstorage.h"
#include "module.h"
#include "config.h"
#include "exception.h"
#include "platform.h"
#include "strings.h"
#include "requirements.h"
#include "reload.h"
#include "loaderinfo.h"
#include "card-image.h"

#ifndef MODULE_START
#define MODULE_START (((u32)_loader_end + 63) & ~(u32)63)
#endif
#define MODULE_END      (0x00100000)
#define CARD_EXPANDED_BASE (0x07ff0000)
#define EXTRA_RAM_START (0x02000000)
#define EXTRA_RAM_END   (0x08000000)
#define MODULE_LIMIT    (DL_MODULE_LIMIT)
#define LOADER_MAGIC    (0x444d4c40)
#ifndef STATE
#define STATE (&loaderState)
#endif
#ifndef MODULE_TABLE
#define MODULE_TABLE (&moduleTable)
#endif
#define loaderApi (STATE->api)
#define printf    loaderApi.print
#define fileOpen  loaderApi.open
#define fileRead  loaderApi.read
#define fileClose loaderApi.close
/* Named list values carry a tag so legacy numeric modes retain their ABI. */
#define NAMED_CONTEXTS (0x100)

/* EE layouts with DL_MODULE_LIMIT entries; host pointer sizes differ. */
typedef struct loadedModule {
	/* 0x00 */ u32 address;
	/* 0x04 */ u32 size;
	/* 0x08 */ ModuleUpdate update;
	/* 0x0c */ ModuleInit init;
	/* 0x10 */ u32 modes;
	/* 0x14 */ u32 initialized;
	/* 0x18 */ u32 contexts;
	/* 0x1c */ u32 policy;
	/* 0x20 */ u32 active;
	/* 0x24 */ u32 requirements;
	/* 0x28 */ u32 missing;
	/* 0x2c */ ModuleLifecycle activate;
	/* 0x30 */ ModuleLifecycle deactivate;
} loadedModule_t;

typedef struct moduleService {
	/* 0x00 */ u32 id;
	/* 0x04 */ u32 version;
	/* 0x08 */ u32 owner;
	/* 0x0c */ const void* table;
} moduleService_t;

typedef struct loaderState {
	/* 0x00 */ u32 magic;
	/* 0x04 */ u32 busy;
	/* 0x08 */ u32 count;
	/* 0x0c */ u32 mode;
	/* 0x10 */ u32 listLoaded;
	/* 0x14 */ u32 retryTicks;
	/* 0x18 */ u32 exceptionAttempted;
	/* 0x1c */ u32 exceptionReserved;
	/* 0x20 */ loadedModule_t modules[MODULE_LIMIT];
	/* 0x1c0 */ moduleApi_t api;
	/* 0x204 */ int configBusy;
	/* 0x208 */ u32 currentModule; /* index + 1; zero outside callbacks */
	/* 0x20c */ moduleService_t services[8];
	/* 0x28c */ u32 poolStart;
	/* 0x290 */ u32 poolEnd;
	/* 0x294 */ moduleReloadGuard_t guards[MODULE_LIMIT];
	/* 0x2b4 */ u32 reloadable;
	/* 0x2b8 */ u32 requested;
	/* 0x2bc */ u32 progress;
	/* 0x2c0 */ u32 total;
	/* 0x2c4 */ u32 delay;
	/* 0x2c8 */ u32 failed;
	/* 0x2cc */ u32 offsets[MODULE_LIMIT];
	/* 0x2ec */ u32 modes[MODULE_LIMIT];
	/* 0x30c */ char list[DL_LIST_BYTES];
	/* 0xb0c */ loaderInfo_t info;
} loaderState_t;

extern u8 _loader_end[];
extern void* GetSyscallHandler(int syscall);

#ifdef _EE
/* Linker-placed after the payload, never overwritten by recurring PNACH writes. */
moduleTable_t moduleTable __attribute__((section(".loader.state")));
static loaderState_t loaderState __attribute__((section(".loader.state")));
#endif

const moduleApi_t* moduleConfigApi(void)
{
	return &STATE->api;
}

/* Choose once per boot. Never probe unavailable RAM or move live modules.
 * PCSX2 reports expanded RAM through the normal GetMemorySize syscall.
 */
static void selectModulePool(u32 memorySize)
{
	STATE->poolStart = MODULE_START;
	STATE->poolEnd = MODULE_END;
	if (memorySize == EXTRA_RAM_END) {
		/* Inspect the handler, never invoke an unsupported BIOS syscall. */
#ifdef DL_CARD_BOOT
		if (DL_LOADER_DISCOVERY_ADDRESS != CARD_EXPANDED_BASE)
			return;
#endif
		if (GetSyscallHandler(0x82)) {
			STATE->poolStart = EXTRA_RAM_START;
			STATE->poolEnd = EXTRA_RAM_END;
		} else {
			loaderApi.warnings |= DL_WARNING_EXTRA_RAM_BIOS;
		}
	}
}

int* moduleConfigBusy(void)
{
	return &STATE->configBusy;
}

static u32 modeContexts(u32 mode)
{
	return (mode & 1 ? DL_CONTEXT_CAMPAIGN : 0) | (mode & 2 ? (DL_CONTEXT_LOCAL | DL_CONTEXT_ONLINE) : 0);
}

static int moduleAllowed(const loadedModule_t* m)
{
	return !m->missing && (m->modes & STATE->mode) && (m->contexts & m->policy & loaderApi.context);
}

static int setLifecycle(ModuleLifecycle activate, ModuleLifecycle deactivate)
{
	loadedModule_t* m;
	if (!STATE->currentModule)
		return -1;
	m = &STATE->modules[STATE->currentModule - 1];
	m->activate = activate;
	m->deactivate = deactivate;
	return 0;
}

static int restrictContexts(u32 contexts)
{
	if (!STATE->currentModule || (contexts & ~DL_CONTEXT_ALL))
		return -1;
	STATE->modules[STATE->currentModule - 1].policy = contexts;
	return 0;
}

/* Modules can export APIs without hard-coded addresses or load-order coupling.
 * Services are visible only while their owner's mode is active. */
static int publishService(u32 id, u32 version, const void* table)
{
	u32 i;
	if (!id || !version || !table || !STATE->currentModule)
		return -1;
	for (i = 0; i < 8; ++i) {
		moduleService_t* s = &STATE->services[i];
		if (s->id == id) {
			if (s->owner != STATE->currentModule || s->version != version || s->table != table)
				return -1;
			return 0; /* Idempotent retry by the same publisher. */
		}
	}
	for (i = 0; i < 8; ++i) {
		moduleService_t* s = &STATE->services[i];
		if (!s->id) {
			s->id = id;
			s->version = version;
			s->owner = STATE->currentModule;
			s->table = table;
			return 0;
		}
	}
	return -1;
}

static void allowReload(moduleReloadGuard_t guard)
{
	u32 i = STATE->currentModule;
	if (!i || i > STATE->count || STATE->modules[i - 1].initialized)
		return;
	STATE->guards[i - 1] = guard;
	STATE->reloadable |= 1 << (i - 1);
}

static int requestReload(int submit)
{
	if (!STATE->listLoaded || STATE->configBusy || STATE->progress || !platformReloadMenu(&loaderApi))
		return 0;
	for (u32 i = 0; i < STATE->count; ++i) {
		loadedModule_t* m = &STATE->modules[i];
		if (!m->initialized)
			continue;
		if (!(STATE->reloadable & (1 << i)))
			return 0;
		if (m->active && STATE->guards[i] && !STATE->guards[i]())
			return 0;
	}
	if (submit)
		STATE->requested = 1;
	return 1;
}

static const moduleReload_t reloadService = {allowReload, requestReload};

#ifdef DL_CARD_BOOT
/* Detach from the next resident sync entry, never from an executing module. */
static int resetCard;
static int requestCardReset(void)
{
	if (loaderApi.mode != DL_MODE_MULTIPLAYER || loaderApi.context != DL_CONTEXT_LOCAL ||
	    cardConnection() || cardMenuId() != 0xff || STATE->progress || STATE->requested)
		return 0;
	resetCard = 1;
	return 1;
}
#endif

static const loaderInfo_t* getLoaderInfo(void);

static const void* findService(u32 id, u32 version)
{
	u32 i;
#ifdef DL_CARD_BOOT
	if (id == CARD_RESET_SERVICE && version == 1)
		return requestCardReset;
#endif
	if (id == DL_LOADER_INFO_SERVICE && version == 1)
		return getLoaderInfo();
	if (id == DL_RELOAD_SERVICE && version == 1)
		return &reloadService;
	for (i = 0; i < 8; ++i) {
		moduleService_t* s = &STATE->services[i];
		if (s->id == id && s->version == version && s->owner && moduleAllowed(&STATE->modules[s->owner - 1]))
			return s->table;
	}
	return 0;
}

static int readExact(int fd, void* buffer, u32 size)
{
	u32 done = 0;
	while (done < size) {
		int count = fileRead(fd, (char*)buffer + done, size - done);
		if (count <= 0 || (u32)count > size - done)
			return 0;
		done += count;
	}
	return 1;
}

static int atEnd(int fd)
{
	char extra;
	return fileRead(fd, &extra, 1) == 0;
}

static void syncCode(void)
{
	loaderApi.flushCache(0);
	loaderApi.flushCache(2);
}

#ifndef DL_CARD_BOOT
static void installExceptionHandler(void)
{
	u8* memory = (u8*)EXCEPTION_ADDRESS;
	u32 i, hash = 2166136261;
	int fd, valid;

	/* Optional and attempted once per boot, before any module initialization.
     * Missing/invalid payloads never prevent normal module loading. */
	if (STATE->exceptionAttempted)
		return;
	STATE->exceptionAttempted = 1;
	if (DL_LOADER_DISCOVERY_ADDRESS < EXCEPTION_ADDRESS + EXCEPTION_MEMORY_SIZE && MODULE_START > EXCEPTION_ADDRESS)
		return; /* The loader itself must never overlap the fixed handler. */
	fd = fileOpen(DL_ROOT "/mods/debug/exceptionhandler.bin", 1, 0);
	if (fd < 0) {
		printf("loader: optional exception handler unavailable (%d)\n", fd);
		return;
	}
	for (i = 0; i < EXCEPTION_MEMORY_SIZE; ++i) {
		if (memory[i]) {
			STATE->exceptionReserved = 1; /* Preserve existing code/workspace too. */
			printf("loader: exception handler area is occupied\n");
			fileClose(fd);
			return;
		}
	}
	valid = readExact(fd, memory, EXCEPTION_FILE_SIZE) && atEnd(fd);
	if (fileClose(fd) < 0)
		valid = 0;
	for (i = 0; valid && i < EXCEPTION_FILE_SIZE; ++i)
		hash = (hash ^ memory[i]) * 16777619;
	if (!valid || hash != EXCEPTION_HASH) {
		memset(memory, 0, EXCEPTION_MEMORY_SIZE);
		printf("loader: rejected exception handler (size/read/hash)\n");
		return;
	}
	syncCode();
	printf("loader: installing exception handler at %08x\n", EXCEPTION_ADDRESS);
	STATE->exceptionReserved = 1;
	EXCEPTION_INSTALL();
	syncCode();
	printf("loader: exception handler installed\n");
}
#endif

#ifdef DL_CARD_BOOT
extern void cardEntry(void);
extern void cardPrepareBoot(int campaign);
extern void cardReleaseBoot(void);
u32 cardResidentEnd(void)
{
	if (!STATE->count)
		return MODULE_START;
	loadedModule_t* last = &STATE->modules[STATE->count - 1];
	return (last->address + last->size + 15) & ~(u32)15;
}

extern u8 _immutable_end[];
static int cardResume;

/* Called from the temporary low image before its hook is installed. */
u32 __attribute__((section(".card"))) cardExpandedBase(const u8* image, u32 size)
{
	if (platformMemorySize() != EXTRA_RAM_END || !GetSyscallHandler(0x82))
		return 0;

	u8* resident = (u8*)CARD_EXPANDED_BASE;
	u32 span = (u32)_loader_end - DL_LOADER_DISCOVERY_ADDRESS;
	u32 immutable = (u32)_immutable_end - DL_LOADER_DISCOVERY_ADDRESS;
	if (span > EXTRA_RAM_END - CARD_EXPANDED_BASE || size > span || immutable > size)
		return 0;

	loaderState_t* saved = (loaderState_t*)(resident + ((u32)STATE - DL_LOADER_DISCOVERY_ADDRESS));
	if (saved->magic == LOADER_MAGIC) {
		if (saved->busy || saved->count > MODULE_LIMIT || saved->poolStart != EXTRA_RAM_START ||
		    saved->poolEnd != CARD_EXPANDED_BASE)
			return 0;
		for (u32 i = 0; i < immutable; ++i) {
			if (resident[i] != image[i])
				return 0;
		}
		return CARD_EXPANDED_BASE;
	}

	for (u32 i = 0; i < span; ++i) {
		if (resident[i])
			return 0;
	}
	for (u32 i = 0; i < size; ++i)
		resident[i] = image[i];
	return CARD_EXPANDED_BASE;
}

/* Horizon misc/usbhdfsd.irx at c234feeeb13d7cbca18e1ecba067436751f41f60.
 * src/usbhdfsd.lz contains the shared USB mass storage driver. See card-file.S. */
#define CALL(a, t) ((t)(a))
static int massDriverReady(void)
{
	/* The retail cores share code addresses, but their data references differ. */
	return *(volatile u32*)0x0011ef60 == 0x27bdffd0 &&
	       *(volatile u32*)0x0011efb0 == 0x27bdffd0 &&
	       *(volatile u32*)0x0012c1b8 == 0x27bdffd0 &&
	       *(volatile u32*)0x0012c240 == 0x3c030016 &&
	       *(volatile u32*)0x00129ce0 == 0x3c19ffff &&
	       *(volatile u32*)0x00126f60 == 0x24030077 &&
	       *(volatile u32*)0x00126f40 == 0x24030076 &&
	       *(volatile u32*)0x0012cbe0 == 0x27bdfff0 &&
	       *(volatile u32*)0x0012c3a8 == 0x27bdfff0;
}

static void startMassDriver(void)
{
#ifdef DL_DISC_BOOT
	extern const u8 discUsbDriver[];
	const u8* src = discUsbDriver;
#else
	const u8* src = (const u8*)0x01e09800;
#endif
	const u8* end = src + 22420;
	int size = 36740, result = -1, q, n;
	SifDmaTransfer_t dma;
	void* remote = 0;
	void* raw = CALL(0x0011ef60, void* (*)(u32))(size + 79);
	if (!raw)
		return;
	u8* aligned = (u8*)(((u32)raw + 63) & ~63);
	int pos = 0;
	memset(aligned, 0, (size + 15) & ~15);
	while (src < end && pos < size) {
		int flags = *src++;
		for (int bit = 0; bit < 8 && pos < size; ++bit) {
			if (src >= end)
				goto done;
			if (flags & (1 << bit)) {
				if (end - src < 2)
					goto done;
				int word = src[0] | (src[1] << 8);
				src += 2;
				int distance = (word & 4095) + 1;
				int length = (word >> 12) + 3;
				if (distance > pos || length > size - pos)
					goto done;
				while (length--) {
					aligned[pos] = aligned[pos - distance];
					++pos;
				}
			} else {
				aligned[pos++] = *src++;
			}
		}
	}
	if (pos != size || src != end || *(u32*)aligned != 0x464c457f)
		goto done;
	CALL(0x0012c1b8, int (*)(void))();
	remote = CALL(0x0012c240, void* (*)(int))((size + 15) & ~15);
	if (!remote)
		goto done;
	dma.src = aligned;
	dma.dest = remote;
	dma.size = (size + 15) & ~15;
	dma.attr = 0;
	CALL(0x00129ce0, void (*)(void*, int))(aligned, dma.size);
	q = CALL(0x00126f60, int (*)(SifDmaTransfer_t*, int))(&dma, 1);
	if (!q)
		goto done;
	/* The DMA must finish before either source or destination can be freed. */
	for (n = 0; CALL(0x00126f40, int (*)(int))(q) >= 0; ++n) {
		if (n == 1000000) {
			raw = remote = 0;
			goto done;
		} /* Quarantine in-flight DMA buffers on failure. */
	}
	/* The 0x0012c2c0 wrapper discards the result pointer. This variant
	 * forwards it to the shared implementation at 0x0012bd80. */
	CALL(0x0012cbe0, int (*)(void*, int, const char*, int*))(remote, 0, 0, &result);
done:
	if (remote)
		CALL(0x0012c3a8, int (*)(void*))(remote);
	if (raw)
		CALL(0x0011efb0, void (*)(void*))(raw);
}

#undef CALL

/* Keep a single root for this session, including older device-specific
 * modules. Requests outside dl/ (such as Patch Update) stay explicit. */
static int cardUsb;

static int cardOpen(const char* path, int flags, u16 mode)
{
	char local[256];
	const char* from = cardUsb ? "host0:dl/" : "mass:/dl/";
	const char* to = cardUsb ? "mass:/dl/" : "host0:dl/";
	int i = 0;
	while (from[i] && path[i] == from[i])
		++i;
	if (!from[i]) {
		if (strlen(path) >= sizeof(local))
			return -1;
		strcpy(local, to);
		strcpy(local + i, path + i);
		path = local;
	}
	return ((int (*)(const char*, int, u16))0x0012b338)(path, flags, mode);
}

static int hasCardList(void)
{
	int fd = cardOpen("host0:dl/config/modules.txt", 1, 0);
	if (fd < 0)
		fd = cardOpen("host0:dl/modules.txt", 1, 0);
	if (fd < 0)
		return 0;
	((int (*)(int))0x0012b5c8)(fd);
	return 1;
}

static void selectCardStorage(void)
{
	if (!cardResume) {
		cardUsb = 0;
		cardUsb = !hasCardList();
	}
	if (cardUsb && !hasCardList() && massDriverReady())
		startMassDriver();
}

/* Unknown screens also occur during Local Play transitions. Only leave on
 * a positive online signal, before Horizon downloads its own resident code. */
int cardShouldUnload(void)
{
	volatile u32* sync = (volatile u32*)0x00138d70;
	volatile u32* patch = (volatile u32*)0x01dff000;
	u32 menu = cardMenuId();
	if (STATE->busy)
		return 0;
	if (cardPatchPointer() == (u32)patch &&
	    patch[7] == 0 && patch[12] == (u32)sync && patch[16] == 0x0877fc20) {
		cardResume = STATE->magic == LOADER_MAGIC;
		if (platformReady(DL_MODE_MULTIPLAYER)) {
			STATE->busy = 1;
			selectCardStorage();
			STATE->busy = 0;
		}
		memset((void*)patch, 0, 0x10000);
	}
	if (resetCard && (menu != 0xff || cardConnection()))
		resetCard = 0;
	if (!resetCard && (DL_LOADER_DISCOVERY_ADDRESS == CARD_EXPANDED_BASE ||
	    (!cardConnection() && menu != 0x10e && menu != 0x12c)))
		return 0;
	if (sync[0] != (0x08000000 | ((u32)cardEntry >> 2)) || sync[1] ||
	    *(volatile u32*)0x0011a518 != 0x2cc20008 || !platformReady(DL_MODE_MULTIPLAYER))
		return 0;

	STATE->busy = 1;
	platformApi(&loaderApi, DL_MODE_MULTIPLAYER);
	loaderApi.open = cardOpen;
	loaderApi.context = resetCard ? DL_CONTEXT_LOCAL : DL_CONTEXT_ONLINE;
	moduleRequirementsShutdown();
	for (u32 i = STATE->count; i > 0; --i) {
		loadedModule_t* module = &STATE->modules[i - 1];
		STATE->currentModule = i;
		if (module->active && module->deactivate)
			module->deactivate();
		module->active = 0;
	}
	for (u32 i = 0; i < STATE->count; ++i) {
		loadedModule_t* module = &STATE->modules[i];
		memset((void*)module->address, 0, module->size);
	}
	cardReleaseBoot();
	sync[0] = 0x27bdffe0;
	sync[1] = 0xffb00000;
	syncCode();
	return 1;
}
#endif

static int validPath(const char* path)
{
	const char* start = path;
	if (!*path)
		return 0;
	for (;;) {
		if (*path == ':' || *path == '\\')
			return 0;
		if (!*path || *path == '/') {
			int length = path - start;
			if (!length || (length == 1 && start[0] == '.') || (length == 2 && start[0] == '.' && start[1] == '.'))
				return 0;
			if (!*path)
				return 1;
			start = path + 1;
		}
		++path;
	}
}

static int validEntry(u32 offset, u32 size)
{
	return offset == DL_MODULE_NO_ENTRY || (!(offset & 3) && offset >= sizeof(moduleDiscovery_t) && offset < size);
}

/* A small monotonic allocator: successful loads retain their slots until reload.
 * Failed loads never consume space. No game heap edits or per-module addresses. */
static u32 nextModuleAddress(u32 size)
{
	u32 address = STATE->poolStart;
	if (STATE->count)
		address = (STATE->modules[STATE->count - 1].address + STATE->modules[STATE->count - 1].size + 63) & ~(u32)63;
	/* Keep each module contiguous. A module crossing the handler starts after
	 * its workspace; absent/rejected handlers leave the whole pool available. */
	if (STATE->exceptionReserved && address < EXCEPTION_ADDRESS + EXCEPTION_MEMORY_SIZE &&
	    (address >= EXCEPTION_ADDRESS || size > EXCEPTION_ADDRESS - address))
		address = EXCEPTION_ADDRESS + EXCEPTION_MEMORY_SIZE;
	return address;
}

static int validHeader(const moduleHeader_t* h)
{
	return h->magic == DL_MODULE_MAGIC && h->version == DL_MODULE_VERSION &&
	       (!h->region || h->region == loaderApi.region) && h->address == 0x000f0000 && (h->modes & DL_MODE_BOTH) &&
	       !(h->modes & ~(DL_MODE_BOTH | DL_REQUIRE_ALL)) && h->imageSize >= sizeof(moduleDiscovery_t) && !(h->imageSize & 3) &&
	       h->imageSize <= h->memorySize &&
	       h->relocationCount <= (h->imageSize - sizeof(moduleDiscovery_t)) / 4 &&
	       validEntry(h->initOffset, h->imageSize) && validEntry(h->updateOffset, h->imageSize);
}

/* The build preserves only references into the module. Game addresses stay
 * absolute. Read records incrementally so relocation metadata needs no heap. */
static int relocateModule(int fd, const moduleHeader_t* h, u32 address)
{
	u32 i, previous = 0;
	moduleDiscovery_t* discovery = (void*)address;
	u32 exports = discovery->exports;
	if (discovery->magic != DL_MODULE_DISCOVERY_MAGIC || discovery->version != DL_DISCOVERY_VERSION ||
	    discovery->size != sizeof(*discovery))
		return 0;
	if (exports &&
	    ((exports & 3) || exports < h->address + sizeof(*discovery) || exports - h->address > h->memorySize - 4))
		return 0;
	for (i = 0; i < h->relocationCount; ++i) {
		moduleRelocation_t r;
		u32 *word, value;
		if (!readExact(fd, &r, sizeof(r)) || (r.offset & 3) || r.offset < sizeof(moduleDiscovery_t) ||
		    r.offset >= h->imageSize || (i && r.offset <= previous))
			return 0;
		previous = r.offset;
		word = (u32*)(address + r.offset);
		value = address + r.value;
		switch (r.type) {
			case 2:
				*word = value;
				break; /* R_MIPS_32 */
			case 4:
				*word = (*word & 0xfc000000) | ((value >> 2) & 0x03ffffff);
				break;
			case 5:
				*word = (*word & 0xffff0000) | (((value + 0x8000) >> 16) & 0xffff);
				break;
			case 6:
				*word = (*word & 0xffff0000) | (value & 0xffff);
				break;
			default:
				return 0;
		}
	}
	if (!atEnd(fd))
		return 0;
	/* Linker LONG() has no ELF relocation record; all C exports use normal ones. */
	discovery->exports = exports ? address + (exports - h->address) : 0;
	return 1;
}

static int sameText(const char* a, const char* b)
{
	while (*a && *a == *b) {
		++a;
		++b;
	}
	return *a == *b;
}

static int endsWith(const char* text, const char* suffix)
{
	u32 n = strlen(text), m = strlen(suffix);
	return n >= m && sameText(text + n - m, suffix);
}

/* Accept name[.region][.bin]. Return 0 for another explicit region, -1 for
 * invalid input, or 1 with a canonical filename. Legacy modules/ is optional.
 * No arbitrary directories: all module images now live directly in mods/. */
static int resolveModuleName(const char* name, char* filename)
{
	char base[112];
#ifdef DL_CARD_BOOT
	const char* activeRegion = cardRegionName();
#else
	const char* activeRegion = DL_REGION_NAME;
#endif
	const char* region = activeRegion;
	u32 i;
	if (strlen(name) > 96)
		return -1;
	if (name[0] == 'm' && strlen(name) >= 8) {
		const char* prefix = "modules/";
		for (i = 0; i < 8 && name[i] == prefix[i]; ++i) {
		}
		if (i == 8)
			name += 8;
	}
	strcpy(base, name);
	if (endsWith(base, ".bin"))
		base[strlen(base) - 4] = 0;
	if (endsWith(base, ".ntscu"))
		region = "ntscu";
	else if (endsWith(base, ".pal"))
		region = "pal";
	else if (endsWith(base, ".ntscj"))
		region = "ntscj";
	else if (endsWith(base, ".ntsck"))
		region = "ntsck";
	else
		region = 0;
	if (region)
		base[strlen(base) - strlen(region) - 1] = 0;
	if (base[0] < 'a' || base[0] > 'z')
		return -1;
	for (i = 0; base[i]; ++i) {
		char c = base[i];
		if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'))
			return -1;
	}
	if (region && !sameText(region, activeRegion))
		return 0;
	strcpy(filename, base);
	strcat(filename, ".");
	strcat(filename, activeRegion);
	strcat(filename, ".bin");
	return 1;
}

/* Allocate, read, relocate, then publish. BSS is zeroed before initialization. */
static void loadModule(const char* name, u32 modes, char names[MODULE_LIMIT][112])
{
	char path[128], filename[112];
	u32 i;
	moduleHeader_t header;
	loadedModule_t* module;
	int fd, valid;
	u32 address;

	u32 contexts = (modes & NAMED_CONTEXTS) ? (modes & ~NAMED_CONTEXTS) : modeContexts(modes);
#ifdef DL_CARD_BOOT
	if (DL_LOADER_DISCOVERY_ADDRESS != CARD_EXPANDED_BASE)
		contexts &= DL_CONTEXT_CAMPAIGN | DL_CONTEXT_LOCAL;
	if (!contexts)
		return;
#endif
	if (modes & NAMED_CONTEXTS)
		modes = (contexts & 1 ? 1 : 0) | (contexts & 6 ? 2 : 0);
	if (!modes || (modes & ~(u32)3) || (contexts & ~DL_CONTEXT_ALL))
		return; /* Disabled entries never open a file or reserve memory. */
	valid = resolveModuleName(name, filename);
	if (!valid)
		return; /* Explicit entries for other regions are not errors. */
	if (valid < 0) {
		printf("loader: invalid module name: %s\n", name);
		return;
	}
	/* First successfully loaded, enabled entry wins; aliases cannot run twice. */
	for (i = 0; i < STATE->count; ++i) {
		if (sameText(filename, names ? names[i] : MODULE_TABLE->entries[i].name)) {
			printf("loader: duplicate module skipped: %s\n", name);
			return;
		}
	}
	if (STATE->count >= MODULE_LIMIT) {
		printf("loader: module limit reached: %s\n", name);
		return;
	}
	strcpy(path, DL_ROOT "/mods/");
	strcat(path, filename);
	fd = fileOpen(path, 1, 0);
	if (fd < 0) {
		printf("loader: open %s failed (%d)\n", path, fd);
		return;
	}
	if (!readExact(fd, &header, sizeof(header)) || !validHeader(&header)) {
		printf("loader: invalid module header/region or no free space: %s\n", name);
		fileClose(fd);
		return;
	}
	/* The list may narrow a binary's supported modes, never expand them. */
	if (modes & ~header.modes) {
		printf("loader: requested modes %u exceed supported modes %u: %s\n", modes, header.modes, name);
		fileClose(fd);
		return;
	}
	/* Reject RAM requirements before reserving or writing a large image. */
	if ((header.modes & DL_REQUIRE_EXTRA_RAM) && STATE->poolStart != EXTRA_RAM_START) {
		moduleRequirementsNotice(filename, header.modes & DL_REQUIRE_ALL);
		fileClose(fd);
		return;
	}
	address = nextModuleAddress(header.memorySize);
	if (address >= STATE->poolEnd || header.memorySize > STATE->poolEnd - address) {
		printf("loader: no free space: %s\n", name);
		fileClose(fd);
		return;
	}
#ifdef DL_CARD_BOOT
	/* OPL builds and per-game settings can occupy extra low memory. */
	for (i = 0; i < header.memorySize; ++i) {
		if (*(volatile u8*)(address + i)) {
			printf("loader: occupied memory, skipping %s\n", filename);
			fileClose(fd);
			return;
		}
	}
#endif
	memset((void*)address, 0, header.memorySize);
	valid = readExact(fd, (void*)address, header.imageSize) && relocateModule(fd, &header, address);
	if (fileClose(fd) < 0)
		valid = 0;
	if (!valid) {
		memset((void*)address, 0, header.memorySize);
		printf("loader: incomplete image or invalid relocations: %s\n", name);
		return;
	}
	module = &STATE->modules[STATE->count++];
	if (names)
		strcpy(names[STATE->count - 1], filename);
	module->address = address;
	module->size = header.memorySize;
	module->update = 0;
	module->modes = modes;
	module->requirements = header.modes & DL_REQUIRE_ALL;
	module->missing = 0;
	module->contexts = contexts;
	module->policy = DL_CONTEXT_ALL;
	module->initialized = 0;
	module->init = header.initOffset == DL_MODULE_NO_ENTRY ? 0 : (ModuleInit)(address + header.initOffset);
	if (header.updateOffset != DL_MODULE_NO_ENTRY)
		module->update = (ModuleUpdate)(address + header.updateOffset);
	strcpy(MODULE_TABLE->entries[STATE->count - 1].name, filename);
	MODULE_TABLE->entries[STATE->count - 1].address = address;
	MODULE_TABLE->entries[STATE->count - 1].size = header.memorySize;
	MODULE_TABLE->entries[STATE->count - 1].modes = modes;
	MODULE_TABLE->count = STATE->count;
	syncCode();
	printf("loader: loaded %s at %08x (%u bytes)\n", name, address, header.memorySize);
}

static int isSpace(char c)
{
	return c == ' ' || c == '\t' || c == '\r';
}

/* Grammar: name[.region][.bin] <contexts or legacy digit 0..3> [// comment].
 * Return 0 for a blank/comment line, 1 for an entry, -1 for invalid syntax.
 * Splitting in place keeps memory use small; paths cannot contain whitespace.
 * Full-line # comments remain accepted for existing comment-only lines.
 */
static int parseModuleLine(char* line, char** name, u32* modes)
{
	while (isSpace(*line))
		++line;
	if (!*line || *line == '#' || (line[0] == '/' && line[1] == '/'))
		return 0;
	*name = line;
	while (*line && !isSpace(*line))
		++line;
	if (!*line)
		return -1; /* Never assume a mode for an old bare-path entry. */
	*line++ = 0;
	while (isSpace(*line))
		++line;
	if (*line >= '0' && *line <= '3')
		*modes = *line++ - '0';
	else {
		u32 mask = 0;
		int special = 0;
		for (;;) {
			char *word = line, stop;
			u32 bit;
			while (*line && !isSpace(*line) && *line != ',' && *line != '/')
				++line;
			stop = *line;
			*line = 0;
			if (sameText(word, "campaign"))
				bit = DL_CONTEXT_CAMPAIGN;
			else if (sameText(word, "local"))
				bit = DL_CONTEXT_LOCAL;
			else if (sameText(word, "online"))
				bit = DL_CONTEXT_ONLINE;
			else if (sameText(word, "all")) {
				bit = DL_CONTEXT_ALL;
				special = 1;
			} else if (sameText(word, "disabled")) {
				bit = 0;
				special = 1;
			} else
				return -1;
			*line = stop;
			if ((mask & bit) || (special && mask))
				return -1;
			mask |= bit;
			while (isSpace(*line))
				++line;
			if (*line != ',')
				break;
			if (special)
				return -1;
			++line;
			while (isSpace(*line))
				++line;
		}
		*modes = mask ? (NAMED_CONTEXTS | mask) : 0;
	}
	while (isSpace(*line))
		++line;
	if (*line && *line != '#' && !(line[0] == '/' && line[1] == '/'))
		return -1;
	return validPath(*name) && strlen(*name) <= 96 ? 1 : -1;
}

static const loaderInfo_t* getLoaderInfo(void)
{
	loaderInfo_t* info = &STATE->info;
	u32 next = nextModuleAddress(1);
	info->table = MODULE_TABLE;
	info->root = DL_ROOT;
#ifdef DL_CARD_BOOT
	if (cardUsb)
		info->root = "mass:/dl";
#endif
	info->capacity = STATE->poolEnd - STATE->poolStart;
	info->available = next < STATE->poolEnd ? STATE->poolEnd - next : 0;
	info->contexts = DL_CONTEXT_ALL;
#ifdef DL_CARD_BOOT
	if (DL_LOADER_DISCOVERY_ADDRESS != CARD_EXPANDED_BASE)
		info->contexts &= ~DL_CONTEXT_ONLINE;
#endif
	info->parse = parseModuleLine;
	info->resolve = resolveModuleName;
	return info;
}

/* Accept LF/CRLF, blank lines and // comments. */
static int readModuleList(char* list, u32 capacity)
{
	u32 size = 0;
	const char* path = DL_ROOT "/config/modules.txt";
#ifdef DL_CARD_BOOT
	if (cardUsb)
		path = "mass:/dl/config/modules.txt";
#endif
	int fd = fileOpen(path, 1, 0);
	int count = 0, valid = 1;
	/* The config list wins; the root list is a fallback, never merged. */
	if (fd < 0) {
		path = DL_ROOT "/modules.txt";
#ifdef DL_CARD_BOOT
		if (cardUsb)
			path = "mass:/dl/modules.txt";
#endif
		fd = fileOpen(path, 1, 0);
	}
	if (fd < 0) {
		printf("loader: modules.txt unavailable (%d)\n", fd);
		return 0;
	}
	while (size < capacity - 1) {
		count = fileRead(fd, list + size, capacity - 1 - size);
		if (count < 0 || (u32)count > capacity - 1 - size) {
			valid = 0;
			break;
		}
		if (!count)
			break;
		size += count;
	}
	if (size == capacity - 1 && !atEnd(fd))
		valid = 0;
	if (fileClose(fd) < 0)
		valid = 0;
	if (!valid || memchr(list, 0, size)) {
		printf("loader: modules.txt read failed or exceeds 2047 bytes\n");
		return 0;
	}
	list[size] = 0;
	STATE->info.listPath = path;
	return 1;
}

static int loadModuleList(void)
{
	char* list = STATE->list;
	char names[MODULE_LIMIT][112]; /* Startup-only list and duplicate names. */
	char *line, *next, *name;
	u32 modes, lineNumber = 0;
	int parsed;
	if (!readModuleList(list, sizeof(STATE->list)))
		return 0;
	line = list;
	while (*line) {
		next = strchr(line, '\n');
		if (next)
			*next++ = 0;
		++lineNumber;
		parsed = parseModuleLine(line, &name, &modes);
		if (parsed < 0)
			printf("loader: invalid modules.txt line %u (expected path and contexts or 0..3)\n", lineNumber);
		else if (parsed && modes)
			loadModule(name, modes, names);
		if (!next)
			break;
		line = next;
	}
	return 1;
}

/* Validate the new list before dropping any hooks. The list stays in the
 * resident loader while the module pool is reused one image at a time. */
static int prepareReload(void)
{
	char* line = STATE->list;
	char filename[112];
	STATE->total = 0;
	if (!readModuleList(line, sizeof(STATE->list)))
		return 0;
	while (*line) {
		char *next = strchr(line, '\n'), *name;
		u32 modes;
		if (next)
			*next++ = 0;
		int parsed = parseModuleLine(line, &name, &modes);
		if (parsed < 0)
			return 0;
		if (parsed && modes) {
			int valid = resolveModuleName(name, filename);
			if (valid < 0)
				return 0;
			if (valid) {
				u32 i = STATE->total;
				if (i >= MODULE_LIMIT)
					return 0;
				STATE->offsets[i] = name - STATE->list;
				STATE->modes[i] = modes;
				++STATE->total;
			}
		}
		if (!next)
			break;
		line = next;
	}
	return 1;
}

static void clearModules(void)
{
	moduleRequirementsShutdown();
	for (u32 i = STATE->count; i; --i) {
		loadedModule_t* m = &STATE->modules[i - 1];
		STATE->currentModule = i;
		if (m->active && m->deactivate)
			m->deactivate();
	}
	STATE->currentModule = 0;
	for (u32 i = 0; i < STATE->count; ++i) {
		loadedModule_t* m = &STATE->modules[i];
		memset((void*)m->address, 0, m->size);
	}
	memset(STATE->modules, 0, sizeof(STATE->modules));
	memset(STATE->services, 0, sizeof(STATE->services));
	memset(STATE->guards, 0, sizeof(STATE->guards));
	STATE->reloadable = STATE->count = MODULE_TABLE->count = 0;
	memset(MODULE_TABLE->entries, 0, sizeof(MODULE_TABLE->entries));
	moduleRequirementsReset(STATE->poolStart == EXTRA_RAM_START);
	syncCode();
}

static int reloadTick(void)
{
	if (!STATE->progress) {
		if (!STATE->requested)
			return 0;
		STATE->requested = 0;
		if (!requestReload(0))
			return 0;
		STATE->failed = !prepareReload();
		if (!STATE->failed)
			clearModules();
		else
			STATE->total = 0;
		STATE->progress = 1;
		STATE->delay = 0;
	} else if (STATE->progress <= STATE->total) {
		u32 i = STATE->progress++ - 1;
		u32 before = STATE->count;
		loadModule(STATE->list + STATE->offsets[i], STATE->modes[i], 0);
		if (STATE->count == before)
			STATE->failed = 1;
	} else if (++STATE->delay >= (STATE->failed ? 120 : 35) || !platformReloadMenu(&loaderApi)) {
		moduleRequirementsShutdown();
		STATE->progress = 0;
		return 0;
	}
	moduleReloadDraw(STATE->progress, STATE->total + 1, STATE->failed);
	return 1;
}

/* Called after the original sync function returns through entry.S.
 * entry.S preserves its return registers. The busy flag prevents recursive
 * entry while file I/O or a module itself waits for the game/IOP.
 */
void loaderTick(u32 layout)
{
	u32 i, mode;
	if (STATE->magic == LOADER_MAGIC && STATE->busy)
		return;
	if (STATE->magic != LOADER_MAGIC) {
		memset(STATE, 0, sizeof(*STATE));
		memset(MODULE_TABLE, 0, sizeof(*MODULE_TABLE));
		MODULE_TABLE->version = 1;
		MODULE_TABLE->entrySize = sizeof(moduleInfo_t);
		MODULE_TABLE->magic = DL_MODULE_TABLE_MAGIC;
		selectModulePool(platformMemorySize());
#ifdef DL_CARD_BOOT
		if (STATE->poolStart == EXTRA_RAM_START)
			STATE->poolEnd = CARD_EXPANDED_BASE;
#endif
		moduleRequirementsReset(STATE->poolStart == EXTRA_RAM_START);
		STATE->magic = LOADER_MAGIC;
	}
	if (!platformReady(layout))
		return;
	/* Check the level against the resident SDK layout. The campaign main menu
     * (-1) is supported; unrecognized/pre-load states still defer callbacks.
     * The multiplayer lobby (0x27) is a valid multiplayer mode. */
	mode = platformMode(layout);
	if (!mode)
		return;
	STATE->busy = 1;
	STATE->mode = mode;
	platformApi(&loaderApi, mode);
#ifdef DL_CARD_BOOT
	loaderApi.open = cardOpen;
#ifdef DL_DISC_BOOT
	/* A direct disc boot never visits the card reader to mount USB. */
	static int storageStarted;
	if (!storageStarted) {
		storageStarted = 1;
		selectCardStorage();
		if (cardUsb && !hasCardList())
			STATE->retryTicks = 60;
	}
#endif
#endif
	loaderApi.size = sizeof(loaderApi);
	loaderApi.context = platformContext(mode);
#ifdef DL_CARD_BOOT
	if (mode == DL_MODE_CAMPAIGN)
		cardPrepareBoot(1);
	else if (mode == DL_MODE_MULTIPLAYER && (loaderApi.region != 1 || cardMenuId() == 0xff))
		cardPrepareBoot(0);
#endif
#if DL_MODULE_REGION == 1
	/* Local Play's in-game camera slider uses 64 units per 100%. */
	if (loaderApi.context == DL_CONTEXT_LOCAL && *(volatile int*)0x0021de10 > 0 &&
	    *(volatile u32*)0x00561bb8 == 0x24060040 && *(volatile u32*)0x00561bdc == 0x28430041) {
		*(volatile u32*)0x00561bb8 = 0x24060140;
		*(volatile u32*)0x00561bdc = 0x28430141;
		loaderApi.flushCache(0);
		loaderApi.flushCache(2);
	}
#endif
	loaderApi.setLifecycle = setLifecycle;
	loaderApi.restrictContexts = restrictContexts;
	loaderApi.publishService = publishService;
	loaderApi.findService = findService;
	loaderApi.loadConfig = moduleConfigLoad;
	loaderApi.saveConfig = moduleConfigSave;
#ifndef DL_CARD_BOOT
	installExceptionHandler();
#endif

	if (reloadTick()) {
		STATE->busy = 0;
		return;
	}
	if (!STATE->listLoaded && !STATE->retryTicks) {
		printf("loader: starting region %u, mode %u\n", loaderApi.region, mode);
		printf("loader: module pool %08x-%08x\n", STATE->poolStart, STATE->poolEnd - 1);
		if (loaderApi.warnings & DL_WARNING_EXTRA_RAM_BIOS)
			printf("loader: incompatible BIOS for expanded RAM. Disable 128 MiB RAM or select a newer BIOS and "
			       "restart; ELF switching can still crash with modules in normal RAM.\n");
		STATE->listLoaded = loadModuleList();
		STATE->retryTicks = 300;
	}
	if (STATE->retryTicks)
		--STATE->retryTicks;
	/* Clean up all departing modules before any newly active module runs. */
	for (i = STATE->count; i > 0; --i) {
		loadedModule_t* m = &STATE->modules[i - 1];
		int departing = !moduleAllowed(m);
#ifdef DL_CARD_BOOT
		departing |= cardResume;
#endif
		if (m->active && departing) {
			STATE->currentModule = i;
			if (m->deactivate)
				m->deactivate();
			m->active = 0;
		}
	}
#ifdef DL_CARD_BOOT
	if (cardResume) {
		printf("loader: resumed %u resident modules\n", STATE->count);
		cardResume = 0;
	}
#endif
	for (i = 0; i < STATE->count; ++i) {
		loadedModule_t* module = &STATE->modules[i];
		if (!(module->modes & STATE->mode) || !(module->contexts & module->policy & loaderApi.context))
			continue;
		module->missing = moduleRequirementsMissing(module->requirements);
		if (module->missing) {
			moduleRequirementsNotice(MODULE_TABLE->entries[i].name, module->requirements);
			if (module->active) {
				STATE->currentModule = i + 1;
				if (module->deactivate)
					module->deactivate();
				module->active = 0;
			}
		}
		if (!moduleAllowed(module))
			continue;
		STATE->currentModule = i + 1;
		if (!module->initialized) {
			int result = module->init ? module->init(&loaderApi) : 0;
			module->initialized = 1;
			if (result < 0) {
				printf("loader: init failed (%d) at %08x\n", result, module->address);
				u32 j;
				for (j = 0; j < 8; ++j)
					if (STATE->services[j].owner == i + 1)
						memset(&STATE->services[j], 0, sizeof(moduleService_t));
				if (module->deactivate)
					module->deactivate();
				module->policy = 0;
				module->update = 0; /* Keep its memory reserved after failure. */
			}
			syncCode();
			if (result >= 0 && !moduleAllowed(module) && module->deactivate)
				module->deactivate();
		}
		if (!moduleAllowed(module))
			continue;
		if (!module->active) {
			module->active = 1;
			if (module->activate)
				module->activate();
		}
		if (moduleAllowed(module) && module->update)
			module->update();
		if (module->active && !moduleAllowed(module)) {
			if (module->deactivate)
				module->deactivate();
			module->active = 0;
		}
	}
	STATE->currentModule = 0;
	moduleRequirementsTick();
	STATE->busy = 0;
}
