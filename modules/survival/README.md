# Survival

NTSC-U Local Play feasibility test. The module is disabled by default. It has no
Mod Menu, Forge, or expanded RAM requirement. Waves are not implemented yet.

## Native event test

Enable `survival local` in `modules.txt` and put the following in
`dl/config/survival.ntscu.ini` for a test session.

```ini
[settings]
probeSpawn=1
```

Start a Local Play Deathmatch on Sarathos. Stay still for the first few seconds.
The probe queues one retail weapon pack three units along X from player one.
It checks the new Guber by UID, class and horizontal position. The spawn
manager owns the event, so its ObjUID is not the spawned object's UID.
Remove the setting or set it to zero to stop the probe.

In PCSX2 with ExtraMemory off, the local host had no DME connection and the
pack received its position after 15 updates. This demonstrates native spawn
dispatch. Custom enemy events, damage, destruction and split-screen remain untested.

## PS2 constraints

The tested loader exposed 0x000a56c0 through 0x000fffff. Map Loader took
32,768 bytes, Survival took 24,512 bytes and the optional Forge test module
used 20,864 bytes. This left 292,864 bytes of resident space.
Recheck after any loader changes, including USB support.

Horizon develop 3fc7dc7 uses usbhdfsd.irx and usbserv.irx with rpcUSB and
mass: in patch/maploader.c. Offline boot needs those drivers available before
the first USB read. Do not reuse Horizon's pointer slots at 0x000cfff8 and
0x000cfffc inside the loader's module pool. PCSX2 currently uses host0:.

Build with STORAGE=usb for an already mounted mass:/dl directory. This
switches the loader, Map Loader and mapscan.irx together. The default is
host0:dl. USB driver startup and hardware compatibility are still pending.

## Geometry test

Enable maploader local and survival local. Set probeMaps=1 under [settings]
in survival.ntscu.ini and restart. Use trusted test maps only. The scan
checks forced mode 6 and the separate .code header without running that file.
The WAD itself can contain executable code, even with .code disabled.

Mountain Pass (16,824,320 bytes) loaded in NTSC-U Local Play with normal RAM.
Its embedded script at 0x01ef0000 dereferenced missing state at 0x01ef0018.
For this test only, skip the matching tail call at 0x00598ba0, preserving
the stack restore. This does not initialize Survival or implement waves.
Other map builds may use different entry points and remain untested.

## Enemy test

With probeMaps=1 and probeEnemy=1, Mountain Pass v19 uses a zeroed local
state buffer for the embedded script. Its complexity write (4000) and the
class callback are checked before spawning one idle robot zombie. This is
a direct moby spawn, without combat AI, rewards or wave management.

## Torval Ruins v35

Enable probeMaps=1 and probeTorval=1 for the NTSC-U Local Play script
test. Add probeEnemy=1 to spawn a single pursuing zombie after 180 gameplay
updates. Use the matching Map Loader and Survival modules (service v2).

This test runs trusted map code. The 157,608-byte .code image must match
CRC32 0xa1d406a9. The check identifies a build, not its authenticity.
The script loads at Horizon's normal 0x01b80000 address after map load.
The two gambit getters return no challenge because the online patch
configuration is absent. The script wrote complexity 5000 and its class
initializer ran for the zombie at spawn index 5 in PCSX2. This is a
minimal state buffer, not the full Survival mode. The test uses Torval targeting, pathing, movement and melee callbacks.
Local collision damage removes the zombie at zero HP. Rewards, player upgrades,
map transitions, split-screen and physical PS2 operation remain unverified.

## Shared mode and map code

- `game.c` handles rounds, player timers, rewards and damage. Like Horizon,
  it resets base speed and maximum health before calling the map each tick.
- `hud.c` handles the HUD, interaction colors and common radar markers.
- `rules.c` applies Horizon's release Survival settings to Local Play setup
  and active options when a Survival map is selected. Selecting a regular
  map restores the previous settings. Rebuild Map Loader and Survival together
  for version 3 of the map service.
- `vendor.c` upgrades local weapons through V10. The map owns the price,
  payment and weighted reward. Torval v35 awards one eligible Alpha Mod.
  The native lower popup shows each reward for 60 ticks, e.g. "Got Speed Mod!"
  Press Circle near the green vendor with a weapon equipped. Hold to repeat.
- `store.c` draws the map's shop and handles the optional override.
- `game.h` describes the shared state and map callbacks. The state offsets
  currently match Torval v35. Check the ABI before enabling other maps.
- `main.c` validates the map, binds its callbacks and runs the zombie adapter.
  Torval supplies upgrade effects, item data, purchases and relocation.
  Mountain Pass remains a separate legacy probe.

## Torval debug session

Use these settings in dl/config/survival.ntscu.ini. All switches default
to off. Reload the module after changing the file.

```ini
[settings]
probeMaps=1
probeTorval=1
probeEnemy=1
testWaves=1
shopAlwaysOpen=1
debugBrightness=12
infiniteHealth=1
infiniteAmmo=1
infiniteBolts=1
infiniteDreadTokens=1
```

With shopAlwaysOpen=1, the Torval shop stays available during waves.
Stand on the orange shop pad and press Triangle. Use L1/R1 for pages,
Up/Down to select, X to buy and Triangle to exit. The map supplies the
catalog, prices and purchase handlers. The setting defaults to 0 for the
map's normal round restrictions. Shopping does not pause enemies.

The test starts with three zombies, adds two per round up to 12, and limits
simultaneous enemies to four. It uses Torval's enemy spawn areas and waits
45 seconds between waves. After every 25th round the break is indefinite.
Press D-pad Up during a break to start the next wave immediately. These are test counts, independent of Horizon's
full difficulty rules. Disable testWaves to keep the single-zombie test.

debugBrightness draws a white overlay (0 off, 1-32 increasing intensity).
It can also lighten HUD elements. The health and ammo switches refill local
health and owned ranged weapons each update. They do not prevent instant
death or give unowned weapons. The optional currency
switches refill player one's Torval wallet to at least 9,999,999 bolts
and 999 Dread Tokens each update. Earned totals and XP stay separate.
All debug switches default to off.

The Torval test HUD shows elapsed game time, remaining enemies (including
queued spawns), round and the intermission countdown. Player one receives
the map's zombie rewards (330 bolts and 20 XP). The native bolt counter
replaces the scoreboard. The bar below health fills toward the next token
starting at 250 XP. Torval handles upgrade
purchases and placement. Hold Circle in range to buy every 15 ticks while
eligible. A station normally has 15 uses. The map suspends use depletion
during indefinite round breaks. Up to 16 owned passive
and automatic items, including Self Revive, are centered at the bottom.
This does not grant items or implement drops. The health and XP widgets use
Horizon's campaign layout. XP starts empty and fills after a kill.

Torval's spawn entries select the red enemy marker type (4 for a normal
zombie, 3 or 6 for other definitions). The map handles the green vendor,
aqua upgrades, yellow Mystery Box and owner-colored drops. The module adds
yellow Big Al, purple Prestige and green health markers. Purple and green
are local choices for Prestige and health. Markers do not enable purchases.
