#include "reload.h"
/* Standalone Custom Maps tab. Map selection is independent of menu internals;
 * file IO and game hooks live in files.c and multiplayer.c respectively. */
#include "dlstorage.h"
#include "modules/modmenu/include/modmenu.h"
#include "maploader.h"
#include "survival.h"
#include <libdl/gamesettings.h>
#include <libdl/map.h>

static u32 commandContext(void);
static u32 commandState(void);
static u32 commandError(void);
static int commandRequest(u32, const char*, u8);
static int setStagingGameMode(u8 gameMode);
static int reloadMap(void);
static const char* hopStatus(void);

static const modMenuApi_t* menu;
static int tab, dirty = 1, lastContext = -1;
static char status[48] = "Choose a map in multiplayer staging";
static const mapHopApi_t hopService = {
	FORGE_API_VERSION,
	sizeof(mapHopApi_t),
	mapHopAvailable,
	reloadMap,
	hopStatus,
	commandContext,
	commandRequest,
	commandState,
	commandError,
	setStagingGameMode
};
/* Shared asynchronous requests; usable without a menu service. */
static u32 jobState, jobError, jobCommand;
static u8 jobGameMode;
static char jobName[FORGE_FILENAME_SIZE];
static int lastEditable = -1;
static int playedGame;

static void copy(char* dest, const char* src, u32 cap)
{
	u32 i = 0;
	while (src[i] && i + 1 < cap) {
		dest[i] = src[i];
		++i;
	}
	dest[i] = 0;
}

void mapMessage(const char* message)
{
	copy(status, message, sizeof(status));
	dirty = 1;
}

static int selectRules(int index)
{
	if (mapApi->context != DL_CONTEXT_LOCAL || !mapApi->findService)
		return 0;
	const survivalMapApi_t* service = mapApi->findService(SURVIVAL_MAP_SERVICE, SURVIVAL_API_VERSION);
	return service && service->selectRules(index >= 0 && index < mapCount &&
	                                      mapRecords[index].forcedMode == SURVIVAL_MODE);
}

static int reloadMap(void)
{
	return mapHopRequest(mapSelection < 0 ? -(int)mapCurrentBase() : mapSelection);
}

static const char* hopStatus(void)
{
	return status;
}

static int choose(void* context)
{
	int index = (int)context - 1;
	if (mapScanActive())
		return 0;
	if (mapHopInGame())
		return mapHopRequest(index);
	if (!mapStaging() || !mapHooksReady() || mapLoading() || index < 0 || index >= mapCount)
		return 0;
	if (!mapValidate(&mapRecords[index])) {
		mapMessage("Map files changed; refresh custom maps");
		return 0;
	}
	mapSelection = index;
	mapMessage(mapChooseBase(mapRecords[index].base) ? "Selected; local base map updated"
	                                                 : "Selected; host must choose its retail base");
	return 1;
}

static int chooseRetail(u32 base)
{
	if (mapScanActive() || mapLoading() || !mapIdToMask(base))
		return 0;
	if (mapHopInGame())
		return mapHopRequest(-(int)base);
	return mapChooseRetail(base);
}

static u32 commandState(void)
{
	return jobState;
}

static u32 commandError(void)
{
	return jobError;
}

static u32 commandContext(void)
{
	if (mapApi->context != DL_CONTEXT_LOCAL || !mapForgeActive() || !mapHooksReady())
		return 0;
	return mapStaging() ? FORGE_CONTEXT_STAGING :
	       mapHopInGame() ? FORGE_CONTEXT_GAME : FORGE_CONTEXT_UNAVAILABLE;
}

static void commandFinish(u32 error)
{
	jobError = error;
	jobState = error ? FORGE_FAILED : FORGE_COMPLETE;
}

/* NTSC-U nwSetGameSetupFlagsForGameType resets the resident setup at 0x1737e8
 * from native defaults, then applies every mode-specific flag. Use it when
 * changing modes; a same-mode reload retains the user's existing game rules. */
static void applyGameMode(u8 gameMode)
{
	GameSettings* settings = gameGetSettings();
	GameOptions* options = gameGetOptions();
	GameOptions* setup = (GameOptions*)0x1737e8;
	int chargeboots = options->GameFlags.MultiplayerGameFlags.SpawnWithChargeboots;
	int infiniteAmmo = options->GameFlags.MultiplayerGameFlags.UnlimitedAmmo;
	u32 i;
	if (selectRules(mapSelection))
		return;
	if (settings->GameRules != gameMode) {
		((void (*)(int))0x1608d0)(gameMode);
		for (i = 0; i < sizeof(options->GameFlags.Raw); ++i)
			options->GameFlags.Raw[i] = setup->GameFlags.Raw[i];
		/* A native mode preset must not reset Forge's independent toggles. */
		options->GameFlags.MultiplayerGameFlags.SpawnWithChargeboots = chargeboots;
		options->GameFlags.MultiplayerGameFlags.UnlimitedAmmo = infiniteAmmo;
	}
	settings->GameRules = gameMode;
	/* Start Game copies setup over active options. Keep both in sync while
	 * preserving the active weapon flags, point values and upgrade timers. */
	*setup = *options;
}

static int setStagingGameMode(u8 gameMode)
{
	if (gameMode > GAMERULE_JUGGY || commandContext() != FORGE_CONTEXT_STAGING ||
	    !gameGetSettings() || !gameGetOptions() || mapLoading() ||
	    *(volatile u32*)0x1608d0 != 0x27bdfff0)
		return 0;
	applyGameMode(gameMode);
	mapUpdateName();
	return 1;
}

static int commandSelect(void)
{
	int i, j;
	if (!commandContext() || !gameGetSettings() || !gameGetOptions())
		return FORGE_ERROR_CONTEXT;
	if (jobCommand == FORGE_SELECT_RETAIL) {
		if (jobName[0] < '4' || jobName[0] > '5' || jobName[1] < '0' || jobName[1] > '9' || jobName[2])
			return FORGE_ERROR_NAME;
		if (!chooseRetail((jobName[0] - '0') * 10 + jobName[1] - '0'))
			return FORGE_ERROR_LOAD;
		applyGameMode(jobGameMode);
		jobState = mapHopInGame() ? FORGE_LOADING : FORGE_COMPLETE;
		dirty = 1;
		return 0;
	}
	for (i = 0; i < mapCount; ++i) {
		for (j = 0; jobName[j] && jobName[j] == mapRecords[i].filename[j]; ++j)
			;
		if (!jobName[j] && !mapRecords[i].filename[j]) {
			if (!choose((void*)(i + 1)))
				return FORGE_ERROR_LOAD;
			applyGameMode(jobGameMode);
			jobState = mapHopInGame() ? FORGE_LOADING : FORGE_COMPLETE;
			dirty = 1;
			return 0;
		}
	}
	return FORGE_ERROR_NOT_FOUND;
}

static int commandRequest(u32 command, const char* name, u8 gameMode)
{
	u32 context = commandContext(), i;
	if (jobState == FORGE_SCANNING || jobState == FORGE_LOADING || mapScanActive() || mapLoading() || mapHopResult == 1)
		return FORGE_ERROR_BUSY;
	if (!context)
		return FORGE_ERROR_CONTEXT;
	if (command < FORGE_REFRESH || command > FORGE_RELOAD)
		return FORGE_ERROR_COMMAND;
	if (command != FORGE_REFRESH && gameMode > GAMERULE_JUGGY)
		return FORGE_ERROR_MODE;
	if (command != FORGE_REFRESH && (!gameGetSettings() || !gameGetOptions()))
		return FORGE_ERROR_CONTEXT;
	if (command != FORGE_REFRESH && *(volatile u32*)0x1608d0 != 0x27bdfff0)
		return FORGE_ERROR_LOAD;
	if (command == FORGE_RELOAD && context != FORGE_CONTEXT_GAME)
		return FORGE_ERROR_CONTEXT;
	if (command == FORGE_START_GAME && context != FORGE_CONTEXT_STAGING)
		return FORGE_ERROR_CONTEXT;
	if (command == FORGE_SELECT || command == FORGE_REFRESH_SELECT || command == FORGE_SELECT_RETAIL) {
		if (!name || !name[0] || name[0] == '.')
			return FORGE_ERROR_NAME;
		for (i = 0; i < sizeof(jobName) && name[i]; ++i) {
			u8 c = name[i];
			if (c < 32 || c > 126 || c == '/' || c == '\\' || c == ':' || c == '"' || c == '*' || c == '?')
				return FORGE_ERROR_NAME;
		}
		if (i == sizeof(jobName))
			return FORGE_ERROR_NAME;
		copy(jobName, name, sizeof(jobName));
	}
	jobCommand = command;
	jobGameMode = gameMode;
	jobError = 0;
	if (command == FORGE_REFRESH || command == FORGE_REFRESH_SELECT) {
		mapScanStart();
		if (!mapScanActive())
			return FORGE_ERROR_SCAN;
		jobState = FORGE_SCANNING;
	} else if (command == FORGE_RELOAD || command == FORGE_START_GAME) {
		if (!(command == FORGE_START_GAME ? mapStartGame() : reloadMap()))
			return FORGE_ERROR_LOAD;
		/* The transition runs on a later tick, after its request is validated.
		 * UI/shortcut reloads bypass this path and retain their current rules. */
		applyGameMode(jobGameMode);
		jobState = FORGE_LOADING;
	} else
		return commandSelect();
	return 0;
}

static void commandTick(int scanResult)
{
	if (jobState == FORGE_SCANNING && !mapScanActive()) {
		if (scanResult < 0)
			commandFinish(FORGE_ERROR_SCAN);
		else if (scanResult > 0) {
			if (jobCommand == FORGE_REFRESH_SELECT) {
				int error = commandSelect();
				if (error)
					commandFinish(error);
			} else
				commandFinish(0);
		} else
			commandFinish(FORGE_ERROR_CONTEXT);
	}
	if (jobState == FORGE_LOADING && mapHopResult != 1)
		commandFinish(mapHopResult == 2 ? 0 : FORGE_ERROR_LOAD);
}

static void clear(void* context)
{
	(void)context;
	if (!mapStaging() || mapLoading() || mapScanActive())
		return;
	mapRestoreBase();
	mapSelection = -1;
	mapClearLoad();
	mapMessage("Retail map selected");
}

/* Custom rows keep their catalog index. Negative IDs identify vanilla maps. */
static short mapRows[1 + MAP_LIMIT + MAP_RETAIL_COUNT];

/* Build the merged order when publishing the list, never while drawing it. */
static int buildMapList(void)
{
	const char* names[MAP_RETAIL_COUNT];
	int target = mapSelection < 0 ? -(int)mapCurrentBase() : mapSelection;
	int count = mapCount + MAP_RETAIL_COUNT;
	int i, r, custom = 0, focus = 0;

	mapRows[0] = -1;
	for (i = 1; i <= count; ++i)
		mapRows[i] = 0;
	for (r = 0; r < MAP_RETAIL_COUNT; ++r)
		names[r] = mapRetailName(mapRetailMaps[r].base);

	for (r = 0; r < MAP_RETAIL_COUNT; ++r) {
		int position = 1;
		while (position <= mapCount && mapCompareText(mapRecords[position - 1].name, names[r]) < 0)
			++position;
		/* Localized vanilla names can sort differently from the ID table.
		 * Preserve table order for ties and put vanilla before custom. */
		for (i = 0; i < MAP_RETAIL_COUNT; ++i) {
			int order = mapCompareText(names[i], names[r]);
			if (order < 0 || (order == 0 && i < r))
				++position;
		}
		mapRows[position] = -(int)mapRetailMaps[r].base;
	}
	for (i = 1; i <= count; ++i) {
		if (!mapRows[i])
			mapRows[i] = custom++;
		if (mapRows[i] == target)
			focus = i;
	}
	return focus;
}

static const char* mapLabel(void* context, int index)
{
	static char label[48];
	const char* tag;
	int length;
	(void)context;
	index = mapRows[index];
	if (index == -1)
		return "None";
	if (index < 0)
		tag = MODMENU_TAG_AQUA "[Vanilla] ";
	else if (mapRecords[index].forcedMode == SURVIVAL_MODE)
		tag = MODMENU_TAG_PURPLE "[\x09Survival\x08] ";
	else
		return mapRecords[index].name;
	for (length = 0; tag[length]; ++length)
		label[length] = tag[length];
	copy(label + length, index < 0 ? mapRetailName(-index) : mapRecords[index].name, sizeof(label) - length);
	return label;
}

static int pendingMap = -1, confirmYes;
static u32 pendingRevision;

static int confirmSurvival(u32 pressed)
{
	int index = pendingMap;
	if (!mapStaging() || mapApi->context != DL_CONTEXT_LOCAL || !mapHooksReady() ||
	    mapLoading() || mapScanActive() || pendingRevision != mapCatalogRevision ||
	    index < 0 || index >= mapCount || (pressed & 0x1000)) {
		pendingMap = -1;
		return 0;
	}
	if (pressed & 0x00f0)
		confirmYes = !confirmYes;
	menu->drawBox(0, 0, 1, 1, 0x50000000);
	menu->drawBox(.16f, .33f, .68f, .34f, 0x80404040);
	menu->drawBox(.17f, .34f, .66f, .32f, 0x80202020);
	menu->drawText(.21f, .38f, 0x80ffffff, "Switch Game Mode?");
	menu->drawText(.21f, .46f, 0x80ffffff, "Switch to Survival and its rules?");
	menu->drawBox(confirmYes ? .26f : .54f, .55f, .20f, .07f, 0x80000060);
	menu->drawText(.33f, .56f, 0x80ffffff, "Yes");
	menu->drawText(.62f, .56f, 0x80ffffff, "No");
	if (!(pressed & 0x4000))
		return 1;
	pendingMap = -1;
	if (confirmYes && choose((void*)(index + 1))) {
		selectRules(index);
		mapUpdateName();
		menu->close();
	}
	return 0;
}

static void selectMap(void* context, int index)
{
	(void)context;
	if ((!mapStaging() && !(mapForgeActive() && mapHopInGame())) || !mapHooksReady() || mapLoading() || mapScanActive())
		return;
	if (!index && mapHopInGame()) {
		mapMessage("None is only available in staging");
		return;
	}
	if (index) {
		index = mapRows[index];
		if (mapStaging() && mapApi->context == DL_CONTEXT_LOCAL && index >= 0 && index < mapCount &&
		    mapRecords[index].forcedMode == SURVIVAL_MODE &&
		    (mapSelection < 0 || mapSelection >= mapCount || mapRecords[mapSelection].forcedMode != SURVIVAL_MODE)) {
			if (menu->setModal(confirmSurvival)) {
				pendingMap = index;
				pendingRevision = mapCatalogRevision;
				confirmYes = 0;
			}
			return;
		}
		if (!(index < 0 ? chooseRetail(-index) : choose((void*)(index + 1))))
			return;
		if (mapHopInGame()) {
			const forgeApi_t* forge = mapForgeApi();
			/* UI choices stay pending until this hop. Mailbox requests use
			 * their own mode byte and never pass through this menu callback. */
			if (forge && forge->gameMode && *forge->gameMode >= FORGE_MODE_CQ &&
			    *forge->gameMode <= FORGE_MODE_JUGGY && gameGetSettings() && gameGetOptions() &&
			    *(volatile u32*)0x1608d0 == 0x27bdfff0)
				applyGameMode(*forge->gameMode);
		}
	} else
		clear(0);
	selectRules(mapSelection);
	menu->close();
}

static const char* mapInfo(void* context, int index)
{
	static int cached = -2;
	static u32 revision;
	static char text[292];
	char author[32], description[256];
	u32 i, p = 0;
	(void)context;
	if (revision != mapCatalogRevision) {
		revision = mapCatalogRevision;
		cached = -2;
	}
	index = mapRows[index];
	if (index < -1)
		return "Retail map";
	if (index == cached)
		return text;
	cached = index;
	text[0] = 0;
	if (index == -1) {
		copy(text, "Restore the original retail map.", sizeof(text));
		return text;
	}
	if (!mapReadInfo(&mapRecords[index], author, description) || !description[0])
		copy(description, "No description available for this map.", sizeof(description));
	if (author[0]) {
		text[p++] = 'b';
		text[p++] = 'y';
		text[p++] = ' ';
		for (i = 0; author[i]; ++i)
			text[p++] = author[i];
		text[p++] = '\n';
		text[p++] = '\n';
	}
	for (i = 0; description[i] && p + 1 < sizeof(text); ++i)
		text[p++] = description[i];
	text[p] = 0;
	return text;
}

static int add(const char* label, int type, ModMenuCallback callback, void* context, int enabled)
{
	modMenuItem_t item;
	int handle;
	item.label = label;
	item.type = type;
	item.value = 0;
	item.minimum = item.maximum = item.step = 0;
	item.callback = callback;
	item.context = context;
	handle = menu->addItem(tab, &item);
	if (handle > 0 && !enabled)
		menu->setItemEnabled(handle, 0);
	return handle > 0;
}

/* Local refresh does not require Forge; in-game use still requires Forge. */
static void refreshMaps(void* context)
{
	(void)context;
	if (mapApi->context != DL_CONTEXT_LOCAL || mapLoading() || mapScanActive() || mapHopResult == 1 ||
	    jobState == FORGE_SCANNING || jobState == FORGE_LOADING ||
	    (mapStaging() != 1 && !(mapForgeActive() && mapHopInGame())))
		return;
	mapScanStart();
	dirty = 1;
}

static void browseRetailMaps(void* context)
{
	(void)context;
	if (mapScanActive() || !mapHooksReady() || mapLoading())
		return;
	menu->setList(tab, mapCount + MAP_RETAIL_COUNT + 1, mapLabel, selectMap, 0, buildMapList());
	menu->setListInfo(tab, mapInfo);
}

static int rebuild(int context)
{
	int ok = 1, editable = (context > 0 || (mapForgeActive() && mapHopInGame())) && mapHooksReady() && !mapLoading() &&
	                       !mapScanActive();
	int focused = tab > 0 && menu->getActiveTab() == tab;
	lastEditable = editable;
	if (tab > 0)
		menu->removeTab(tab);
	tab = menu->addTab("maploader", "Custom Maps", DL_MODE_BOTH);
	if (tab < 0)
		return 0;
	menu->setTabVisibility(
	    tab, mapForgeActive() ? MODMENU_SHOW_EVERYWHERE : (MODMENU_SHOW_MAIN_MENU | MODMENU_SHOW_CAMPAIGN));
	if (mapApi->mode == DL_MODE_CAMPAIGN) {
		ok &= add("Campaign loading backend not available", MODMENU_LABEL, 0, 0, 1);
		ok &= add("Existing map packs require multiplayer", MODMENU_LABEL, 0, 0, 1);
	} else {
		int canRefresh = mapApi->context == DL_CONTEXT_LOCAL &&
		                 (context == 1 || (mapForgeActive() && mapHopInGame())) && !mapLoading() &&
		                 !mapScanActive() && mapHopResult != 1 && jobState != FORGE_SCANNING && jobState != FORGE_LOADING;
		if (canRefresh)
			ok &= menu->setTabAction(tab, "REFRESH", refreshMaps, 0) == 0;
		if (editable) {
			if (mapCount) {
				ok &= menu->setList(tab, mapCount + MAP_RETAIL_COUNT + 1, mapLabel, selectMap, 0, buildMapList()) == 0;
				ok &= menu->setListInfo(tab, mapInfo) == 0;
			} else {
				ok &= add(mapCatalogReady ? "No custom maps found" : status, MODMENU_LABEL, 0, 0, 1);
				ok &= add("Refresh Custom Maps", MODMENU_ACTION, refreshMaps, 0, canRefresh);
				ok &= add("Browse Retail Maps", MODMENU_ACTION, browseRetailMaps, 0, 1);
			}
		} else {
			ok &= add(status, MODMENU_LABEL, 0, 0, 1);
			ok &= add(context == 1 && !mapHooksReady() ? "Map loading hooks unavailable" :
			          "Select maps from the staging screen", MODMENU_LABEL, 0, 0, 1);
			if (canRefresh)
				ok &= add("Refresh Custom Maps", MODMENU_ACTION, refreshMaps, 0, 1);
		}
	}
	if (!ok) {
		menu->removeTab(tab);
		tab = 0;
		return 0;
	}
	if (focused)
		menu->focusTab(tab); /* Status updates keep this tab open. */
	return 1;
}

static void deactivate(void)
{
	if (menu) {
		if (pendingMap >= 0) {
			menu->setModal(0);
			pendingMap = -1;
		}
		menu->setProgress(0, 0, 0);
		if (tab)
			menu->removeTab(tab);
	}
	tab = 0;
	menu = 0;
	dirty = 1;
	lastContext = -1;
	playedGame = 0;
	commandFinish(FORGE_ERROR_INACTIVE);
	mapHopCancel();
	selectRules(-1);
	mapRestoreBase();
	mapDisableHooks();
	mapScanRelease();
}

static int canReload(void)
{
	return !mapScanActive() && !mapLoading() && mapHopResult != 1 && mapDirectoryIdle();
}

int moduleInit(const moduleApi_t* api)
{
	if (api->version < DL_API_VERSION || api->size < sizeof(*api))
		return -1;
	mapApi = api;
	api->setLifecycle(0, deactivate);
	const moduleReload_t* reload = moduleReloadFind(api);
	if (reload)
		reload->allow(canReload);
	/* Explicit opt-in for a future server without Horizon. Missing/invalid
	 * configuration remains disabled; read once at boot. */
	{
		char flag = 0;
		int fd = api->open(DL_ROOT "/maploader-online.txt", 1, 0);
		if (fd >= 0) {
			if (api->read(fd, &flag, 1) == 1 && flag == '1')
				mapAllowOnline = 1;
			api->close(fd);
		}
	}
	api->publishService(MAP_HOP_SERVICE_ID, FORGE_API_VERSION, &hopService);
	mapMessage("Enter Local Play staging to scan custom maps");
	return 0;
}

void moduleUpdate(void)
{
	const modMenuApi_t* found;
	int context, scanResult = 0, scanAllowed;
	mapHopTick();
	if (mapLoading())
		return; /* Hostfs/RPC may yield through the loader hook. */
	mapInstallHooks();
	context = mapStaging();
	if (mapHopInGame())
		playedGame = 1;
	if (context == 1 && playedGame) {
		/* Create Game owns the new session's base. Do not carry a custom
		 * selection or its previous base backup over from the finished game. */
		mapChooseRetail(mapCurrentBase());
		playedGame = 0;
		dirty = 1;
	}
	if (mapOnlineDisabled()) {
		if (tab && menu) {
			menu->removeTab(tab);
			tab = 0;
		}
		lastContext = -2;
		dirty = 1;
		return;
	}
	/* The successful catalog stays on the multiplayer heap until deactivation. */
	if (context == 1 && lastContext != 1 && !mapCatalogReady)
		mapScanStart();
	scanAllowed = context == 1 || (mapForgeActive() && mapHopInGame());
	if (!scanAllowed && mapScanActive()) {
		mapScanRelease();
		if (menu)
			menu->setProgress(0, 0, 0);
	}
	if (scanAllowed && mapScanActive()) {
		int result = mapScanTick();
		scanResult = result;
		found = modmenuFind(mapApi);
		if (found)
			found->setProgress(mapScanActive() ? "Scanning custom maps..." : 0, mapScanCurrent(), mapScanTotal());
		if (result)
			dirty = 1;
	}
	commandTick(scanResult);
	if (context == 1 && !mapScanActive())
		selectRules(mapSelection);
	if (context == 1 && mapSelection < 0)
		mapRestoreBase();
	if (context == 1 && mapSelection >= 0)
		mapChooseBase(mapRecords[mapSelection].base);
	mapUpdateName();
	if (mapApi->mode == DL_MODE_CAMPAIGN) {
		context = -1;
		if (mapSelection >= 0) {
			mapSelection = -1;
			mapClearLoad();
			dirty = 1;
		}
	}
	if (context != lastContext) {
		lastContext = context;
		dirty = 1;
	}
	found = modmenuFind(mapApi);
	if (!found)
		return;
	menu = found;
	/* Hooks may become ready after the staging screen first appears. */
	if (lastEditable !=
	    ((context > 0 || (mapForgeActive() && mapHopInGame())) && mapHooksReady() && !mapLoading() && !mapScanActive()))
		dirty = 1;
	if (dirty || !tab) {
		if (rebuild(context))
			dirty = 0;
	}
}
