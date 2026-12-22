# Survival

NTSC-U Local Play feasibility test. The module is disabled by default. It has no
Mod Menu, Forge, or expanded RAM requirement. See CHECKLIST.md for verified map versions.
See [the cross-map checklist](CHECKLIST.md) and [item inventory](MAP_ITEMS.csv).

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
dispatch. See the checklist for later enemy and split-screen tests.

## PS2 constraints

The tested loader exposed 0x000a5700 through 0x000fffff. Map Loader took
32,768 bytes, Survival took 56,704 bytes and the optional Forge test module
used 20,864 bytes. This left 260,608 bytes of resident space.
Recheck after any loader changes, including USB support.

Horizon develop 3fc7dc7 uses usbhdfsd.irx and usbserv.irx with rpcUSB and
mass: in patch/maploader.c. Offline boot needs those drivers available before
the first USB read. Do not reuse Horizon's pointer slots at 0x000cfff8 and
0x000cfffc inside the loader's module pool. PCSX2 currently uses host0:.

Build with STORAGE=usb for an already mounted mass:/dl directory. This
switches the loader, Map Loader and mapscan.irx together. The default is
host0:dl. USB driver startup and hardware compatibility are still pending.

## Forge registration

Set probeMaps=1, probeEnemy=1, probeTorval=1 and testWaves=1 for all supported
maps. The largest supported WAD is Kavu Island at 17,403,904 bytes (0x01099000).
Use the matching NTSC-U .version, .code, .wad, .sound and .map files together.

The scripts list in main.c identifies trusted builds by version, base, size,
entry instruction and CRC32. CRC32 detects mismatches and does not authenticate
the publisher. Use only trusted files. An unknown revision needs review and
a new identity entry before it can run.

Forge registers its enemy, special round and item tables at runtime. The
module checks the table spans and special round indices, reads the callbacks,
and finds the probe zombie and Vox item by their definitions. The script's
own complexity and special wave schedule apply. Spawn areas may have holes
or repeated references. Only valid cuboid indices are considered.

The store, Mystery Box and gambit helpers are outside Forge's public table.
The loader checks their instruction patterns before patching the verified
image. If the patterns change, review the new build before enabling it.
Keep map-specific behavior such as the Mountain Pass bank separate.

## Oozla v42

Enable probeMaps, probeEnemy and testWaves for OozlaSurvival. The base is 46
and the external script is 161,312 bytes (CRC32 0x261ed3f4). The map registers
39 items including Fire Bolt. It has ten enemy definitions. Zombies and
Swampers start in round one. The Spiders wave starts at round 10 and
repeats every ten rounds with a 0.75 spawn count factor and no random drops.

## Mountain Pass v51

Enable maploader local and survival local, then set probeMaps=1, probeEnemy=1
and testWaves=1. Select Mountain Pass in Local Play. The map has a 16,879,616-byte
WAD and a 159,048-byte external script (CRC32 0x62d04d57, base 51).
The WAD also includes an obsolete update. Only the verified external script
should run. The offline adapter shares Torval's combat, wave, store, HUD,
upgrade and drop handling. The script supplies 27 item definitions and
seven enemy definitions.

The map spawns the bank and writes its pointer at state offset 0x0db0.
Hold Circle to deposit or Square to withdraw up to 10,000 bolts every
five ticks within five units. Disable infiniteBolts for wallet checks.
Interest uses 5% of the opening balance less withdrawals, capped at
500,000 per round. The bank caps at 99,999,999.

The special round table selects Reactor (slot 5) every 25 rounds.
Slot 0 contains Reactor Minion. The map script handles the three pillars,
teleporter and blessings. Verify the complete boss sequence in gameplay.

## Torval Ruins v35

Enable probeMaps=1 and probeTorval=1 for the NTSC-U Local Play script
test. Add probeEnemy=1 to spawn a single pursuing zombie after 180 gameplay
updates. Use the matching Map Loader and Survival modules (service v3).

This test runs trusted map code. The 157,608-byte .code image must match
CRC32 0xa1d406a9. The check identifies a build, not its authenticity.
The script loads at Horizon's normal 0x01b80000 address after map load.
The two gambit getters return no challenge because the online patch
configuration is absent. The script wrote complexity 5000 and its class
initializer ran for the zombie at spawn index 5 in PCSX2. This is a
minimal state buffer, not the full Survival mode. The test uses Torval targeting, pathing, movement and melee callbacks.
Local collision damage removes the zombie at zero HP. Rewards, player upgrades,
map transitions and physical PS2 operation remain unverified.

## Shared mode and map code

- `combat.c` applies local hits through map callbacks. Torval adds 1% critical chance per point and triples critical damage. `bubble.c` displays critical hits in red and ordinary hits in yellow.
- `game.c` handles rounds, player timers and rewards. Like Horizon,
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
  use the Forge layout. Check the ABI before enabling other revisions.
- `main.c` validates the map, binds its callbacks and runs the per-class mob adapter.
  Torval supplies upgrade effects, item data, purchases and relocation.
  Mountain Pass uses the same path. Its bank logic lives in maps/mpass.c.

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
prestigeAlwaysOpen=1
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

With testWaves=1 the opening wave has 20 Swarmers. Regular waves add
10 enemies each, with up to 50 alive. The map supplies the ordered spawn
probabilities, limits, cooldowns, player-relative spawn areas and difficulty.
Horizon uses the same regular wave count regardless of party size. Local
players affect spawn targeting, drawing cost and round rewards.

| First eligible round | Torval v35 entry |
| --- | --- |
| 1 | Swarmer |
| 2 | Zombie |
| 5 | Reaper |
| 7 | Executioner |
| 11 | Leviathan |
| 16 | Reactor |
| 21 | King Leviathan |

These are minimums. Both rare entries roll at roughly 0.05% per eligible
selection. Torval registers zero scheduled special rounds. The shared
scheduler supports repeat intervals, type lists, spawn limits and unlimited
breaks for maps that supply a compatible table. Other maps still need
verified bindings.

All maps using the shared scheduler pause indefinitely after every 25th round.
Torval otherwise waits 45 seconds between waves.
Press D-pad Up during a break to start the next wave. Disable testWaves
to keep the single-zombie test.

debugBrightness draws a white overlay (0 off, 1-32 increasing intensity).
It can also lighten HUD elements. The health and ammo switches refill local
health and owned ranged weapons each update. They do not prevent instant
death or give unowned weapons. The optional currency
switches refill player one's Torval wallet to at least 9,999,999 bolts
and 999 Dread Tokens each update. Earned totals and XP stay separate.
All debug switches default to off.

The Torval test HUD shows elapsed game time, remaining enemies (including
queued spawns), round and the intermission countdown. Each player earns rewards independently.
The two-player Torval test confirmed separate kills, XP and earned bolts.
Retail Local Play supports four slots, but Torval provides two store panels.
Split-screen uses compact HP and XP text when native bars are unavailable.
In solo play the native bolt counter
replaces the scoreboard. The bar below health fills toward the next token
starting at 250 XP. Torval handles upgrade
purchases and placement. Hold Circle in range to buy every 15 ticks while
eligible. A station normally has 15 uses. The map suspends use depletion
during indefinite round breaks. Up to 16 owned passive
and automatic items, including Self Revive, are centered at the bottom.
The health and XP widgets use
Horizon's campaign layout. XP starts empty and fills after a kill.

Torval's spawn entries select the red enemy marker type (4 for a normal
zombie, 3 or 6 for other definitions). The map handles the green vendor,
aqua upgrades, yellow Mystery Box and owner-colored drops. The module adds
yellow Big Al, purple Prestige and green health markers. Purple and green
are local choices for Prestige and health. Markers do not enable purchases.

## Updating from Horizon

The shared handler baseline is [Horizon Survival at 3fc7dc7](https://github.com/Horizon-Private-Server/horizon-deadlocked-patch/tree/3fc7dc7/survival).
Compare these functions when updating. Local Play calls the handlers directly
and tracks kill and round rewards per local player.

| Horizon source | Offline code |
| --- | --- |
| main.c, resetRoundState, spawnCanSpawnMob, spawnGetRandomMobParams, spawnRandomMob, populateSpawnArgsFromConfig | game.c, same names. Torval uses default, near and semi-near cuboids. Spawn config stays local. |
| mob.c, mobUpdate and mob creation | main.c, updateTorvalMob and spawnMob. Call class behavior directly. game.c owns the active list and respawns. |
| main.c, setRoundStart, onSetRoundStart, onSetRoundComplete, getRoundBonus | game.c, same names. D-pad Up replaces voting. Torval supplies regular waves. |
| mob.c, kill payouts and main.c, playerRewardXp | game.c, creditKill and playerRewardXp. main.c resolves the killer and calls the map drop selector once. |
| interop.c, getBoltMultiplier and getXpMultiplier | game.c uses the map callbacks registered in main.c, with Horizon's 1x fallback. |
| main.c, mapUpgradePlayerWeaponHandler, onPlayerUpgradeWeapon, onPlayerPrestigeWeapon, customBangelizeWeapons | vendor.c uses the same names. Both events share one gadget reset. The station handles prestige payment after success. |

Each installed XP mod adds 10 XP and each Jackpot mod adds 50 bolts per
weapon kill before map scaling. Timed doubles apply to base rewards only.
The regular round bonus uses the completed wave's zero-based index times
100 bolts per player, capped at 10,000 before map scaling. The first wave pays zero.
Torval keeps activated Demon Bells on across rounds. For active fraction f,
the spawn timing factor is 1 - (1 - f)^2. Bank vesting and multiplayer
payout sharing remain outside this test.

## Local Play results

NTSC-U uses menu slot 24 for Local Play results. Online slot 18 shares
the same active ID (0x15c) but uses a different layout. The local screen
has five text columns starting at child 7 and ten rows starting at child 12.
The player ID order at menu + 0x468 determines which stats go in each row.
The first header shows the highest round started this match. Kills, earned
bolts and teammate revives come from Survival. Time and deaths stay native.
Debug refills and purchases do not change earned bolts.

## Local revival

The Torval item script consumes Self Revive and calls `playerRevive` in
`revive.c`. After a one-second grace period, a downed player has 60 seconds
for rescue, reduced by 10 seconds per prior revival that round, down to 10.
Stay within 2.5 units for five seconds. A rescue already underway may finish
after the timer expires. Grounded revivals push enemies back. Unsafe ground
uses a normal spawn point. Protection lasts three seconds.

At wave completion, players still eligible for rescue revive in place when
safe. Expired players respawn with upgraded weapons reduced by one level.
If all local players are down after the grace period, the match ends.
These paths have been built but have not been tested in gameplay.

## Torval v35 enemy drops

With testWaves enabled, kills by local players call Torval's drop
selector before removing the enemy. The map rolls 1% per eligible kill,
sets a 10 to 60 second cooldown and expires unclaimed drops after 30 seconds.
Its own Guber events handle spawning and collection. The Local Play adapter
forwards item events to the map. The six enemy drops use indices 32?37.

- Max Ammo and Full Heal use the map's player routines.
- Nuke clears live wave enemies without rolling more drops.
- Double Bolts and Double XP multiply kill rewards for 20 seconds.
- Freeze Mobs stops enemy AI for 10 seconds. Frozen enemies still take damage.

These item indices and probabilities belong to this script revision.

## Torval weapon stations

- Face Big Al within five units and press Triangle to manage Alpha Mods.
- Equip a V10 weapon and press Circle within five units of Prestige.
  Torval opens the machine during breaks after rounds 25, 50, 75 and so on.
  Set prestigeAlwaysOpen=1 for testing during any wave. This defaults to 0
  and leaves the V10 requirement, price and maximum tier intact.
  Torval charges 100,000, 200,000, 400,000, 700,000 and 1,000,000 bolts.
  Each tier resets the weapon to V1. The damage multiplier is 1 + 2 ? tier.
- Press Circle at the Mystery Box to roll and again to claim a displayed
  reward. The Vox head explodes automatically with no second Circle input.
  The box returns at the next round break. If it explodes during a break,
  it stays hidden through the following wave.
  For held items, use D-pad Right to cycle and Down to activate.
- The bank belongs to Mountain Pass only.
