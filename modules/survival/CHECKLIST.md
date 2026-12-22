# Offline Survival verification checklist

Compared on 2026-12-22 with horizon-deadlocked-patch origin/develop 3fc7dc7, Horizon Forge rc4 Survival templates and the Torval Ruins v35 script (CRC32 0xa1d406a9). Scope is NTSC-U Local Play, one and two players. Each box is for a fresh gameplay check. An empty box does not mean the feature is missing.

**Observed** means the indicated behavior was seen in prior testing. **Wired** means the code path exists. **Partial** means only part of the mechanic is present. **Missing** means the offline mode has no equivalent handler. **Map check** means verify support and behavior in the individual map.

For economy and death tests disable infiniteBolts, infiniteDreadTokens, infiniteHealth and infiniteAmmo. Set shopAlwaysOpen to 0 for normal shop timing. Leave probeMaps, probeTorval, probeEnemy and testWaves enabled for Torval. A debug refill can hide a failed purchase, health change or reward.

## Cross-map audit

[MAP_ITEMS.csv](MAP_ITEMS.csv) lists the eight mode-6 packages in the DZO hostfs/dl cache. The scan read the 0xc8-byte item definitions and checked that every nonzero callback was aligned and inside the linked script. Weights are the stored values before runtime overrides. Bound means the offline module registered that script. Individual effects still need play checks.

| Map | Version | Base | Script CRC32 | Items | Enemies | Special rounds | Offline gameplay |
| --- | ---: | ---: | --- | ---: | ---: | ---: | --- |
| Torval Ruins | 35 | 50 | 0xa1d406a9 | 38 | 7 | 0 | Wave 1 spawned |
| Mountain Pass | 51 | 51 | 0x62d04d57 | 27 | 7 | 1 | Wave 1 spawned |
| Oozla | 42 | 46 | 0x261ed3f4 | 39 | 10 | 1 | Wave 1 spawned |
| Boldan | 15 | 46 | 0x7101eb1e | 43 | 9 | 1 | Wave 1 spawned |
| Orxon (survival v2 mf) | 52 | 48 | 0xdfde2d89 | 39 | 8 | 5 | Wave 1 spawned |
| Kavu Island | 12 | 53 | 0x45289d92 | 39 | 10 | 4 | Wave 1 spawned |
| Valix Lighthouse | 46 | 48 | 0x85be03b9 | 38 | 7 | 1 | Wave 1 spawned |
| Veldin | 45 | 48 | 0x06437c28 | 38 | 3 | 0 | Wave 1 spawned |

NTSC-U PCSX2 Local Play with standard RAM. Booted Kavu, then used Forge to hop through the other seven maps in one session. Each scheduled 20 enemies and spawned at least one. The table counts definitions, not enemies alive. Later rounds, individual item effects and physical USB loading were not part of this check.

Each defines Health, Move Speed, Damage and Critical Hit on walls and Max Ammo, Nuke, Double Bolts, Double XP, Freeze Mobs and Full Heal as drops. Item order differs. Boldan and Kavu have five positive vendor weights, the others six. Use the map's weights and callbacks when binding new revisions.

The older ISO packages use different scripts. Veldin v13, Orxon v18 and Valix v14 have no offline adapter. See Horizon cc726aa for classic behavior. Keep unverified scripts disabled. Each new binding needs its own image, callback and base-level checks.

| Shared path | Torval v35 | Mountain Pass v51 |
| --- | --- | --- |
| Waves, kills, XP, HP and damage numbers | Observed | Observed |
| Four upgrade stations | Map script | Four live markers and purchase observed. Verify relocation |
| Six drops | Forced consumption tested | Map roll and effects wired, verify timing |
| Vendor, Alpha Mods, Big Al and Prestige | Wired | V10 and Alpha Mod callbacks observed. Verify Al and Prestige |
| Store and inventory | Map store and 38 item records | Map store and 27 item records |
| Mystery Box and gates | Verify rewards | Partial. Check map rewards against the local wallet |
| Revives, intermissions and results | Wired | Wired, verify full run |
| Enemy scaling | Map callbacks | Map callbacks |
| Radar | Partial | Station and enemy markers observed. Check boss and teleporter states |
| Flail ammo and enemy sound limits | Wired | Wired, awaiting play check |

## Local Play and rules

- [ ] Observed â€” Selecting Survival overrides Forge and starts Team Deathmatch with Survivor, normal spawns, Chargeboots and all eight weapons enabled.
- [ ] Wired â€” No time or kill limit, zero respawn delay, fixed special pickups, no auto-spawn weapons or unlimited ammo. No nodes, flags, hills, Juggernaut or vehicles.
- [ ] Wired â€” Health orbs spawn without glass. Verify first spawn and respawn.
- [ ] Wired â€” Selecting a retail map restores prior options. Check leaving, restarting and switching maps.
- [ ] Missing â€” Other players' overhead health bars and full Survival-specific multiplayer end rules.
- [ ] Partial â€” Torval has playable test waves. Mountain Pass v51 also runs waves. Other map names in the catalog do not prove gameplay support.
- [ ] Map check â€” Physical PS2 USB startup, stock RAM, repeat loads and map transitions. PCSX2 hostfs is the tested path.

## Rounds and enemy behavior

- [ ] Observed â€” Robot zombies spawn, approach, attack and die. Confirm contact damage with infinite health off.
- [ ] Observed - 20 Swarmers scheduled for round one. Forced test reached 50 live enemies. Check regular increase of 10 per round.
- [ ] Wired â€” Clear a wave, wait 45 seconds or press D-pad Up. Check indefinite intermissions after rounds 25, 50 and 75 on all maps.
- [ ] Wired - Map difficulty, scaled stats, weighted selection, cooldowns, limits and spawn cuboids. Check pacing over a full run.
- [ ] Partial - All seven Torval entries spawned in a forced test. Check rare rolls in normal play. Torval has no special rounds. Verify special scheduling on a compatible map.
- [ ] Partial - Regular round bonus wired. Bank vesting and round 50 timing wired. D-pad Up replaces voting.
- [ ] Partial â€” Torval damage, kills, XP, bolts and floating numbers observed. Verify red critical hits, mod effects and attacks from later enemies.
- [ ] Partial - Class cleanup, respawn, sound throttling and distance-based drawing wired. Check performance on physical PS2.

## Player progression and survival

- [ ] Wired â€” Torval's basic zombie gives 330 bolts and 20 XP. Check total bolts, kills and XP rollover into Dread Tokens. Initial threshold is 250 XP.
- [x] Observed â€” Two players in round one. P2 earned 15 kills, 150 XP and 2,475 bolts independently of P1. Verify purchases and HUD changes separately.
- [ ] Wired â€” Self Revive uses the Torval item callback. Check one charge consumed and three seconds of protection.
- [ ] Wired â€” Downed state, timed proximity revive, respawn between rounds, weapon retention and all-players-dead game over.
- [ ] Observed â€” Local Play results show round reached, kills, deaths, earned bolts and revives. Verified one row with test values. Check split-screen row sorting separately.

## Shops and weapons

- [ ] Observed â€” Open the orange shop with Triangle, navigate pages, buy and exit. Verify locked during rounds with the override off.
- [ ] Partial â€” Check cost deduction, insufficient funds, limits and actual effects separately. A changed item count alone is insufficient.
- [ ] Wired â€” Move Speed, Health, Damage and Critical Hit upgrades. Hold Circle and verify relocation to an unoccupied spot after 15 uses.
- [ ] Observed â€” Green vendor upgrades equipped weapons through V10. Verify names, appearance, sound, ammo and V10 cap for each weapon.
- [ ] Partial â€” Vendor rolls Speed, Area, Impact, Ammo, Jackpot or XP. Check lower popup, actual Alpha Mod inventory, equipping and weapon effect separately.
- [ ] Map check â€” Random weapon acquisition, weapon pickup rerolls and Mystery Box outcomes. Vendor upgrades alone do not verify these.
- [ ] Wired â€” Big Al weapons menu, Alpha Mod management and closing the menu cleanly.
- [ ] Wired â€” Prestige / Pack-a-Punch eligibility, costs, reset, prestige bonuses and display.
- [ ] Partial â€” Mountain Pass bank transactions and interest passed standalone tests. Round integration wired. Pending live checks.
- [ ] Partial â€” Test Magma falloff, Arbiter explosions, Fusion penetration and radius, mines, Holoshields and Flail ammo.

## Drops and item effects

Torval owns the roll, cooldown, weighting, pickup and expiration. The kill path uses the recorded killer and damage source class. Check delayed projectile kills after swapping weapons.

- [ ] Partial â€” Each eligible kill gets Torval's 1% roll. A repeated-selector test produced a Nuke and verified expiry. Confirm a natural kill, pickup sound, icon, 30-second expiry and 10â€“60 second cooldown.
- [ ] Wired â€” Max Ammo refills depleted weapons.
- [ ] Wired â€” Nuke clears active enemies without recursive drops. Check wave continuation.
- [ ] Wired â€” Double Bolts doubles kill payout for 20 seconds and expires.
- [ ] Wired â€” Double XP doubles kill XP for 20 seconds and expires.
- [ ] Wired â€” Freeze Mobs pauses AI for 10 seconds while enemies can still take damage.
- [ ] Wired â€” Full Heal restores lost health. All six consumption handlers ran in forced pickup tests. Individual results still need gameplay checks.
- [ ] Partial â€” Check manual use, auto-use, cooldowns and immediate purchases beyond the six drop items.
- [ ] Map check â€” PDA, Quad, Shield, Infinite Ammo, Invisibility Cloak, Health Tornado, Randomize Weapon Pickups, Upgrade Equipped Weapon, Vox and Dread Token. These are entries in Torval's table. Availability varies by source.
- [ ] Map check â€” Berserker, Extra Jump, Double Shot, Hoverboots, Speed Mod, Impact Mod, Area Mod, Ammo Mod, Vampire, Will o' the Wisp and Earthquake perks. Check stacking and actual benefits individually.

## HUD and map-specific features

- [ ] Observed â€” Campaign health and XP, bolt counter, elapsed time, round and enemy count. Check token count and icon, intermission countdown and skip prompt.
- [ ] Wired â€” Owned passive and automatic items, stack counts, lower reward popup queue and pickup prompts. Check that zero-count items stay hidden.
- [ ] Partial â€” Enemy and station blips. Check color and size for enemies, Big Al, Prestige, health, vendor, shop, upgrades, Mystery Box and drops. A radar marker does not implement interaction.
- [ ] Missing â€” Full difficulty, pause, vote, revive, round announcement, Double Bolts and Double XP displays.
- [ ] Map check â€” Gates, power, objectives, traps, ammo supplies, separate ammo drops, Demon Bells, pools, blessings, stackables, gambits and other scripted mechanics. Verify the map includes each feature before counting it as missing. Torval's online gambit getters are currently bypassed.
- [ ] Outside local scope â€” Online synchronization, lobby negotiation, DZO reporting and server leaderboards.

## Source guide

- Local module â€” interop.c for script binding, main.c for wave and reward logic, rules.c for settings, hud.c for UI, store.c and vendor.c for purchases.
- Horizon patch â€” survival/main.c, survival/mob.c, survival/include/interop.h, survival/stats.c and patch/gamerules.c.
- Forge map templates â€” codegen/rc4/survival/interop.c, items/, mobys/ and survival.c. Verify compiled callbacks for each map revision.

## Mountain Pass v51

- [ ] Reactor every 25 rounds, no random drops.
- [ ] Verify Reactor shots and charges against each pillar, duplicate hits and reset on the next round.
- [ ] Verify teleporter after all three pillars and boss defeat, one blessing slot per successful boss round up to three.

## Oozla v42

- [x] Verified the 39-item table, ten spawn definitions, round one Zombies and Swampers, native health and XP widgets, four upgrade markers and two store markers.
- [ ] Check Fire Bolt and perk purchases, both shops, gates and the Mystery Box.
- [ ] Verify Spiders on round 10, the break and the next normal wave.
