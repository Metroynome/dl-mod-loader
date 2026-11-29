# Moby name audit

Audited 2026-11-22 against the library lists, the available prototype decompilation, and the clean NTSC-U Catacrom co-op EE dump. This is an evidence-based correction pass, not a claim that all labels are verified. No runtime behavior, oClass values or implementation statuses were changed.

## Sources and method

- `game_dl/projectgui/menu/menustats.cpp`, `MenuStats_OClassTagLookup`: direct oClass-to-message-tag mapping.
- Retail dump `ntscu.22.Catacrom.bin`: HelpMsg records are 16 bytes, with text pointer at 0x00 and tag at 0x04. The matching English enemy labels occupy entries 0x01b09600 onward. Tags and pointed-to strings were checked together; names were not inferred from color.
- `game_dl/tables.cpp`, `TBL_EnemySkinDefTable`: paired legs and torso variants map to their base Striker classes. Torso variant names follow those verified pairs; the Stats menu counts the legs actor.
- `game_dl/globals.cpp`, `GetMobySkinBase`: Qwark torso/legs map to the regular or Ghost Striker pair depending on level.
- Native spawn/helper code listed below identifies effects and helper classes. Several decompilation bodies are incomplete, so a descriptive function name alone is not enough to identify a different class. Explicit CreateMoby IDs and call sites were checked for the renamed helpers.
- Online references were searched, including [MobyViewer](https://github.com/CreepNT/MobyViewer). Display names found online do not establish an oClass mapping by themselves. The verified changes below rely on local game evidence.

## Confirmed corrections and additions

Both library headers use the same canonical names and values. Previous identifiers remain enum aliases for source compatibility; they are historical labels, not additional classes. CSV rows use one canonical display name per oClass. Component IDs remain identified as components even when Stats displays the whole enemy name.

| oClass | CSV name | Canonical identifier | Evidence |
| --- | --- | --- | --- |
| 0x03ef | Camera Collision / Reserved Weapon Helper | `MOBY_ID_CAMERA_COLLISION_HELPER` | camera.cpp: Camera_handleCollWithHero; update/moby1007.cpp: CreateMoby(0x3ef); weapons.cpp: WPN_DeleteMoby |
| 0x1a50 | Rock / Smoke Plume | `MOBY_ID_EFFECT_ROCK_SMOKE_PLUME` | update/moby6736.cpp: Spawn_Moby6736 and smoke fields; moby6736.h: smoking/non-smoking types |
| 0x2008 | Beam Turret | `MOBY_ID_ENEMY_BEAM_TURRET` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3219 |
| 0x2039 | 70 Millimeter Stalker Turret | `MOBY_ID_ENEMY_STALKER_TURRET_70MM` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x321d (Landstalker component) |
| 0x2051 | Tri-spike Swarmer | `MOBY_ID_ENEMY_TRI_SPIKE_SWARMER` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x320c |
| 0x205c | DreadZone Dropship | `MOBY_ID_ENEMY_DREADZONE_DROPSHIP` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x321e |
| 0x20c4 | Leviathan (Tail / Stats Actor) | `MOBY_ID_ENEMY_LEVIATHAN_TAIL` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x321f; retain existing part identifier |
| 0x23ff | Shrieker | `MOBY_ID_ENEMY_SHRIEKER` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3210 |
| 0x242c | Pincer Ray | `MOBY_ID_ENEMY_PINCER_RAY` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x320f |
| 0x2463 | Ghost Robot Zombie | `MOBY_ID_GHOST_STATION_ENEMY_GHOST_ROBOT_ZOMBIE` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x362b |
| 0x2468 | DZ Ghost Executioner | `MOBY_ID_ENEMY_GHOST_EXECUTIONER` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x362a |
| 0x246a | DZ Ghost Striker Torso | `MOBY_ID_ENEMY_GHOST_DZ_STRIKER_TORSO` | globals.cpp: GetMobySkinBase pairs 0x2726/0x2727 with 0x246a/0x246d; stats tag 0x3629 |
| 0x246d | DZ Ghost Striker Legs | `MOBY_ID_ENEMY_GHOST_DZ_STRIKER_LEGS` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3629 |
| 0x2473 | Pincer Ray Variant 2473 | `MOBY_ID_ENEMY_PINCER_RAY_VARIANT_2473` | menustats.cpp: MenuStats_AddKillCount merges 0x2473 into 0x242c; exact variant name unconfirmed |
| 0x24d3 | Tremor | `MOBY_ID_ENEMY_TREMOR` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x32b8 |
| 0x24f9 | Laser Back | `MOBY_ID_ENEMY_LASER_BACK` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x32bc |
| 0x2570 | Reaper | `MOBY_ID_ENEMY_REAPER` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3220 |
| 0x2695 | Claw Tooth Swarmer | `MOBY_ID_ENEMY_CLAW_TOOTH_SWARMER` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x320d |
| 0x26ce | DZ Berserker Torso | `MOBY_ID_ENEMY_DZ_BERSERKER_TORSO` | tables.cpp: TBL_EnemySkinDefTable; stats mapping for the matching legs; 0x26ce -> base torso 0x2133 |
| 0x26cf | DZ Berserker Legs | `MOBY_ID_ENEMY_DZ_BERSERKER_LEGS` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3212 |
| 0x26d0 | DZ Viper Torso | `MOBY_ID_ENEMY_DZ_VIPER_TORSO` | tables.cpp: TBL_EnemySkinDefTable; stats mapping for the matching legs; 0x26d0 -> base torso 0x2133 |
| 0x26d1 | DZ Viper Legs | `MOBY_ID_ENEMY_DZ_VIPER_LEGS` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3213 |
| 0x26d3 | DZ Stinger Torso | `MOBY_ID_ENEMY_DZ_STINGER_TORSO` | tables.cpp: TBL_EnemySkinDefTable; stats mapping for the matching legs; 0x26d3 -> base torso 0x2133 |
| 0x26d4 | DZ Stinger Legs | `MOBY_ID_ENEMY_DZ_STINGER_LEGS` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3214 |
| 0x26d6 | DZ Annihilator Torso | `MOBY_ID_DREADZONE_STATION_ENEMY_DZ_ANNIHILATOR_TORSO` | tables.cpp: TBL_EnemySkinDefTable; stats mapping for the matching legs; 0x26d6 -> base torso 0x2133 |
| 0x26d7 | DZ Annihilator Legs | `MOBY_ID_DREADZONE_STATION_ENEMY_DZ_ANNIHILATOR_LEGS` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3215 |
| 0x26e0 | Rhyno Swarmer | `MOBY_ID_ENEMY_RHYNO_SWARMER` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x320e |
| 0x26e1 | Overlord | `MOBY_ID_ENEMY_OVERLORD` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x3217 |
| 0x2722 | Landstalker (Base / Stats Actor) | `MOBY_ID_VEHICLE_LANDSTALKER_BASE` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x32b7; preserve component distinction |
| 0x2730 | Missile Turret | `MOBY_ID_ENEMY_MISSILE_TURRET` | projectgui/menu/menustats.cpp: MenuStats_OClassTagLookup; retail HelpMsg text; tag 0x321b |
| 0x2758 | Swarmer Variant 2758 | `MOBY_ID_GHOST_STATION_ENEMY_SWARMER_VARIANT_2758` | menustats.cpp: MenuStats_AddKillCount merges 0x2758 into 0x2051; exact variant name unconfirmed |
| 0x027f | Point Light Effect | `MOBY_ID_EFFECT_POINT_LIGHT_EFFECT` | update/moby639.cpp: CreateMoby(0x27f), pointlight/radius/color fields |
| 0x13a1 | Explosion Effect | `MOBY_ID_EFFECT_EXPLOSION_EFFECT` | update/moby5025.cpp: SpawnMoby_5025 creates 0x13a1 and explosion/damage/FX components |

## Retail enemy text

These strings were read from the retail dump rather than copied from an enemy guide. Plural labels are made singular in the checklist.

- Message 0x320c: Tri-spike Swarmers
- Message 0x320d: Claw Tooth Swarmers
- Message 0x320e: Rhyno Swarmers
- Message 0x320f: Pincer Rays
- Message 0x3210: Shriekers
- Message 0x3211: DZ Strikers
- Message 0x3212: DZ Berserkers
- Message 0x3213: DZ Vipers
- Message 0x3214: DZ Stingers
- Message 0x3215: DZ Annihilators
- Message 0x3216: Executioners
- Message 0x3217: Overlords
- Message 0x3219: Beam Turrets
- Message 0x321b: Missile Turrets
- Message 0x321d: 70 millimeter Stalker Turrets
- Message 0x321e: Dropships
- Message 0x321f: Leviathans
- Message 0x3220: Reapers
- Message 0x32b7: Landstalkers
- Message 0x32b8: Tremors
- Message 0x32b9: Robot Zombies
- Message 0x32bb: Blade Balls
- Message 0x32bc: Laser Backs
- Message 0x32bd: Cycloids
- Message 0x3629: DZ Ghost Striker
- Message 0x362a: DZ Ghost Executioner
- Message 0x362b: Ghost Zombies

## Unresolved labels

The remaining unknown classes and visual descriptions still need identification. In particular, `BIGASS_ROCK` (0x1a53), `VERY_SMALL_SQUARE` (0x1a2f), `DARK_BLUE_SPIKE_RING` (0x0ceb), its taller variant (0x0cec), `WHITE_ORANGE_FLASH` (0x0cfa), `FLAT_SQUARE` (0x20ba), and the brown-circle classes (0x333d/0x3341) have not been assigned new semantic names without a verified spawn/update path. A simple mesh seen in a viewer can be an effect, placeholder or helper; it is not sufficient evidence to call it scenery. Their existing names are retained provisionally.

The Stats menu merges 0x2473 into Pincer Ray and 0x2758 into Tri-spike Swarmer, but does not label those variants separately. They are explicitly named variants rather than assuming their exact appearance or Ghost behavior.

The `MOON` class (0x0070) is spawned as a colored timed effect by `Spawn_Moby112`, including from explosion code. Its exact visual role remains unresolved; do not infer a literal astronomical moon from the old label. Weapon/model variants and unused legacy classes likewise retain their existing names unless a native use was verified. Category labels are provisional and do not prove a class requires synchronization.

## Additional Sarathos effect

`MOBY_ID_EFFECT_FIRE_PILLAR_EFFECT` (`0x1f8c`): `game_dl/update/moby8076.cpp`, `SpawnMoby_8076`, explicitly creates this class. `initStruct8076` contains sphere/pillar fire colors, pillar direction/speed/density, gravity and damage parameters. CSV name: Fire Pillar / Sphere Effect. Other newly observed classes 0x0d4e and 0x20b8 remain unidentified.

## Retail code and asset identification (2026-11-27)

Reviewed 332 placeholder or uncertain entries. The [identification worksheet](../MOBY-IDENTIFICATION.csv) records a concrete next step, example map, native updater when recovered, and model/texture paths for every reviewed entry. Wrench PVar-layout headers are included as leads where available; named common variable groups do not establish an enemy or gadget identity by themselves. 12 roles were identified; the rest remain explicitly unresolved. Names describe supported roles, not necessarily official in-game names.

Native `SetupMobyFunctions` in the clean NTSC-U multiplayer Sarathos overlay at `0x0051f288` reads 12-byte `(oClass, update, interface)` records from `0x003a0180`. The table has 191 entries. Matching the class ID to its update pointer is stronger evidence than a nearby symbol or the filename alone. The same table structure was recovered and validated in 40 of the 47 extracted overlays (432 distinct registered classes). The remaining seven overlays need separate table-location work; a missing lead here is not proof of no behavior. Update addresses in the worksheet belong only to the named overlay.

Retail disassembly and CreateMoby arguments were checked against the extracted ELF, with prototype source providing structures and semantic context. Ghidra decompilation currently fails with `SleighLanguageDescription`; disassembly/xrefs and the local EE objdump were used instead. Automatic/FID names can be incorrect: for example, a KOTH-related symbol is attached to class `0x2604`, whose texture resembles a striped missile. That conflict was not used to rename it. An asset alone also does not prove that its class owns collision, damage, or network state.

| oClass | Identified role | Canonical identifier | Evidence and limits |
| --- | --- | --- | --- |
| 0x0c41 | Organic Death Effect Controller | `MOBY_ID_EFFECT_ORGANIC_DEATH_EFFECT_CONTROLLER` | update/moby3137.cpp: MB_RegisterOrganicDeathEffect creates 0x0c41 and manages death smoke/soot/ash/ice; retail CreateMoby call 0x003b01e0 and registered UpdateMoby_3137 at 0x003aebd0. |
| 0x0ce7 | Player Health Effect Controller | `MOBY_ID_EFFECT_PLAYER_HEALTH_EFFECT_CONTROLLER` | update/moby3303.cpp/.h: HPVALIDTABLE, hpToGain, pHero, health-validity check and sparkle/dust/energy effects; retail factory creates 0x0ce7 at 0x003b1110 and registers UpdateMoby_3303 at 0x003b0300. Exact upgrade/health-event coverage remains to verify. |
| 0x1869 | Holoshield Damage Beam | `MOBY_ID_EFFECT_HOLOSHIELD_DAMAGE_BEAM` | update/moby6249.cpp: SpawnMoby6249 creates 0x1869 with start/end positions, damage and beam drawing. update/moby4265.cpp: the Holoshield projectile calls it while attacking a target. Retail CreateMoby call 0x00405fd4; updater 0x004059f0. |
| 0x189a | Health Transfer Orb | `MOBY_ID_PICKUP_HEALTH_TRANSFER_ORB` | update/moby6298.cpp: creates 0x189a; targettedHeroIndex, hpToGive, health-on-the-way tracking, attraction and M6298_HealthToGive. Retail factory call 0x0040ce1c; updater 0x0040c0b8. Do not assume it is exclusively Nano-Leech or the ordinary health-box pickup. |
| 0x1c9e | Ground Impact / Rock Plume Effect | `MOBY_ID_EFFECT_GROUND_IMPACT_SHOCKWAVE_EFFECT` | update/moby7326.cpp: ground normal, expanding radius, impact/expand timers, damage, rock/concrete/smoke effects. Retail factory creates 0x1c9e at 0x0041b2f0; native table links it to UpdateMoby_7326 at 0x0041c3d8. |
| 0x2047 | Lightning Ring / Impact Effect | `MOBY_ID_EFFECT_LIGHTNING_RING_IMPACT_EFFECT` | update/moby8263.cpp: SpawnMoby_8263 creates 0x2047 with center/impact positions, targets, lightning ring, flash and particle stages. Native table links it to UpdateMoby_8263 at 0x00424d10. Specific weapon ownership is not established. |
| 0x20b6 | Napalm Blob | `MOBY_ID_EFFECT_NAPALM_BLOB` | update/moby8374.cpp: SpawnMoby_8374 creates 0x20b6, with blob master/tracker, damage, velocity and weapon source. update/moby4249.cpp spawns it from the mine post-effect path. Retail creation 0x004503c4. |
| 0x24ee | Weapon Upgrade Effect Controller | `MOBY_ID_EFFECT_WEAPON_UPGRADE_EFFECT_CONTROLLER` | guber/GadgetBox.cpp: GadgetBox::UpgradeGadget calls SpawnMoby_9454. update/moby9454.cpp creates 0x24ee and stores the weapon, weapon-switch lock, light and sparkle emitters. Retail creation 0x0043ef2c; updater 0x0043ec20. |
| 0x24f0 | Weapon Chain-Lightning Controller | `MOBY_ID_EFFECT_WEAPON_CHAIN_LIGHTNING_CONTROLLER` | update/moby9456.cpp: creates 0x24f0, retaining Sticky state, user, gadget ID, lightning timer and hit targets; retail updater 0x0043fb90 uses sphere queries, two-point lightning and damage. Creation 0x0043fab4. Exact retail Omega-mod mapping remains to verify. |
| 0x2503 | Mine Launcher Helper | `MOBY_ID_GADGET_MINE_LAUNCHER_HELPER` | update/moby8340.cpp: mine-launcher update creates a child via SpawnMoby_9475. update/moby9475.cpp creates 0x2503, sets pParent and follows parent lifetime. Retail creation 0x00440a30; updater 0x00440ab0. Do not label it a projectile or reticle without further evidence. |
| 0x2507 | Freezing Ice Shard Debris | `MOBY_ID_BREAKABLE_FREEZING_ICE_SHARD_DEBRIS` | move.cpp: freezing damage path invokes SpawnMoby_9479s. update/moby9479.cpp: samples the frozen parent surface and creates 0x2507 chunks with velocity, fading and no collision. Retail creation 0x004511ac; updater 0x00451308. |
| 0x253c | Fire Pillar / Sphere Effect 253c | `MOBY_ID_EFFECT_FIRE_PILLAR_SPHERE_EFFECT_253C` | update/moby9532.cpp: SpawnMoby_9532 creates 0x253c with per-pillar data, fire colors, density, sphere/pillar emission and damage. Retail creation 0x00441e38; updater 0x004435c8. Separate class from the existing 0x1f8c effect. |

### Magma Cannon example

The native table associates `0x1087` with the Magma Cannon updater at `0x003ef118`. Its call at `0x003ef41c` reaches the shot factory at `0x00449ab8`, which creates `0x262b` at `0x00449adc`. A separate call at `0x003ef640` reaches the shell factory `0x0043c110`, creating `0x2455` at `0x0043c150`. Those are distinct shot/effect and ejected-shell classes, not extra weapons. Existing Magma Cannon names were retained. Do not assume the visual shell needs the same synchronization as the damaging shot.

Existing identifiers remain available as aliases and retain their original values. Implementation statuses, oClasses, maps, and mission evidence are unchanged. Labels were updated together in the checklist and locations CSV; no new synchronization or runtime hooks were added.

### Model review and enum naming (2026-11-27)

The second review assigns 74 additional role/model labels: one code-confirmed Battle Bot head, eight model-family matches (including the reused hex-nut bolt model), and 65 visual identifications. The worksheet now contains 13 identified roles, eight model-family identifications, 65 visual identifications and 246 unresolved entries. Visual descriptions identify geometry, not verified gameplay behavior; uncertain effects and helpers remain unresolved.

`horizon-forge-v2/src/Forge.Host/Games/UYA/MobyDex/dataset.json` contains 75 UYA entries, not a Deadlocked index. Its IDs were not copied into Deadlocked without evidence of a shared identity. The Deadlocked importer supplies numeric class aliases rather than a name dictionary.

Canonical enum names use planet, category, then object name, for example `MOBY_ID_KRONOS_BOSS_SHELLSHOCK`. Planet scope comes from all extracted placed-instance, model-definition and class-reference evidence across single player, cooperative and multiplayer, combining split-screen variants with their planet. A single-planet prefix describes this NTSC-U extraction; it does not prove that global or dynamically spawned code can never use the class elsewhere. Known selectable skins retain SKIN_, and collectible cards use EXTERMINATOR_CARD_, rather than a planet restriction inferred from their menu assets. Shared classes omit planet prefixes.

Both library enums use matching canonical names and lowercase hexadecimal values. Existing identifiers remain aliases with unchanged numeric values. The checklist and identification worksheet include a Moby Enum column for the canonical identifier. Maps, mission evidence and implementation status are unchanged; only Blade Ball is marked implemented.

### Legacy descriptive names revisited

Model inspection of `0x1c59` supports **Spotted Egg Model** (`MOBY_ID_PROP_SPOTTED_EGG_MODEL`), not a verified duck species. Inspection of `0x1e0b` shows box fragments, now **Box Debris Model** (`MOBY_ID_CRATE_BOX_DEBRIS_MODEL`). Both have asset references across multiple planets; neither receives a planet prefix. These are visual descriptions, not newly verified behavior or synchronization implementations. The former names remain compatibility aliases.

### Character and animation variants (2026-11-27)

| oClass | Identity | Joints | Nonempty animation slots | Evidence |
| --- | --- | ---: | ---: | --- |
| 0x1bc5 | Courtney Gears | 103 | 3 | Extracted model; Station mission assets 32/34/35/41/42. |
| 0x2510 | Ace Hardlight | 94 | 27 | Extracted model and Station updater 0x00507260. |
| 0x2689 | Ace Hardlight Clone | 94 | 10 | Same texture as Ace; separate updater 0x0050d520, parent linkage and main Ace child-list checks. |
| 0x263d | Gleeman Vox Upper Body Model | 86 | 5 | Extracted upper-body mesh; control-level mission asset 4. Vehicle/AI linkage not established. |

Animation counts use the native core.bin header (joint count at 0x08, sequence count at 0x0c, sequence offsets at 0x48), following RatchetPs2.Core/Moby/MobyModelReader.cs. Every counted slot has a valid nonzero sequence offset. These counts describe the inspected asset, not a guarantee that all mission-local copies of a class contain identical animations. The two Ace variants have identical texture PNGs but distinct meshes and animation tables; matching frame counts do not prove the animations are interchangeable. No semantic names such as attack/run/death were inferred from frame counts.

The selectable Ace skin (0x2525), Torval statue (0x24ec), and Exterminator card (0x26fd) remain separate identifiers. Class 0x2570 has 94 joints too, but it has different model/textures and retains its pre-existing Reaper name; that identity was not re-verified in this pass, and it was not renamed to Ace on skeleton size alone. Character-reference comparisons used the Ratchet Galaxy Courtney Gears page and the Models Resource Ace Hardlight (Battle) / Gleeman Vox previews, with actual oClasses and animation counts obtained from the local PS2 assets.

Reference images: [Courtney Gears](https://ratchet-galaxy.com/en/games/ps2/ratchet-deadlocked/encyclopedia/characters/courtney-gears), [Ace Hardlight (Battle)](https://models.spriters-resource.com/playstation_3/ratchetdeadlockedhd/asset/289545/), [Gleeman Vox](https://models.spriters-resource.com/playstation_3/ratchetdeadlockedhd/asset/312372/). These establish visual character appearance, not PS2 class IDs or runtime roles.

### Remaining-class investigation (2026-11-27)

The next pass adds 31 previously unresolved role/model descriptions and upgrades the spotted-egg description to the morph-animal egg role. It does not mark any additional synchronization implementation complete. Role names are based on native factory calls and registered parent updaters; model descriptions remain explicitly visual.

| oClass | Name | Result |
| --- | --- | --- |
| 0x007a | Impact Fragment | Identified role |
| 0x24ea | Bolt Pickup Template | Identified role |
| 0x18e1 | Swingshot Component | Identified role |
| 0x1a7b | Bot Grind Cable Helper | Identified role |
| 0x1b79 | Turret Shot | Identified role |
| 0x1862 | Magma Shot Visual Effect | Identified role |
| 0x1888 | EMP Secondary Projectile | Identified role |
| 0x201d | EMP Lightning Ring Effect | Identified role |
| 0x20b8 | Gunfire Effect | Identified role |
| 0x2070 | Landstalker Chassis Model | Identified role |
| 0x2457 | B6 Secondary Projectile | Identified role |
| 0x1c59 | Morph Animal Egg | Identified role |
| 0x2738 | Landstalker Chassis Model Variant 2738 | Model family identified |
| 0x20a7 | Cargo Container Model | Visual identification |
| 0x209d | Spoked Wheel Model | Visual identification |
| 0x20b0 | Notched Ring Model | Visual identification |
| 0x20b1 | Sector Panel Model 20b1 | Visual identification |
| 0x20b2 | Sector Panel Model 20b2 | Visual identification |
| 0x20d7 | Segmented Sphere Model | Visual identification |
| 0x2142 | Recessed Circular Pad Model | Visual identification |
| 0x214a | Hex Bolted Dome Model | Visual identification |
| 0x214b | Caged Sphere Model | Visual identification |
| 0x214c | Inset Sphere Model | Visual identification |
| 0x214d | Multi Port Sphere Model | Visual identification |
| 0x2516 | Grid Channel Model | Visual identification |
| 0x2517 | Grid Channel Bend Model | Visual identification |
| 0x2518 | Grid Ring Model | Visual identification |
| 0x26a8 | Four Blade Rotor Model | Visual identification |
| 0x2673 | Ribbed Sphere Model | Visual identification |
| 0x1d37 | Missile Model 1d37 | Visual identification |
| 0x1d85 | Missile Model 1d85 | Visual identification |
| 0x2604 | Striped Missile Model | Visual identification |

The egg correction is now supported by the retail call at `0x003a6f2c` in `M3709_LayEgg`, calling `SpawnMoby_7257` (`0x0041a2b0`), which creates `0x1c59` at `0x0041a2e8`. The prototype animal updater is shared across morph animals, so no duck-only species is asserted.

Other native evidence refers specifically to the clean NTSC-U multiplayer Sarathos overlay. Parent associations were traced through direct MIPS calls and checked against the native class dispatch table, rather than accepted solely from automatic function names. Secondary projectile names describe verified creation relationships, not unverified upgrade names. Gunfire effects are not labelled muzzle flashes or tracers without further evidence. The bolt template changes its model through MB_SetOClass, so it remains separate from the decorative bolt meshes.

The two Landstalker lower-assembly models (0x2070/0x2738) share an exact POSITION/index fingerprint over 2840 vertices; this establishes a geometry family, not identical runtime behavior.

All 32 previously failed inspection meshes were rendered after a temporary default material was supplied to material-less exports. Most contain only generic planes/cubes or minimal geometry. Those remain unresolved and now have a code-tracing next step in the worksheet. A temporary inspection material does not reproduce their native runtime appearance. No original assets were modified.

### Explicit enum values and CTF flag names

Every MobyId entry now uses its explicit lowercase hexadecimal class ID, including retained legacy identifiers; no entry assigns another enum name. Canonical flags are MOBY_ID_CTF_FLAG_RED (0x1c2f), MOBY_ID_CTF_FLAG_BLUE (0x1c31), MOBY_ID_CTF_FLAG_GREEN (0x26bc), and MOBY_ID_CTF_FLAG_ORANGE (0x26bd). Historical references to compatibility aliases above mean duplicate identifiers with the same explicit numeric value.

Legacy CONTROLLER_ category identifiers have been removed entirely, including planet-prefixed forms. They are not retained as compatibility identifiers. GAME_CONTROLLER remains an object name, not a category prefix. CTF flags use only the CTF_FLAG_ canonical naming in the checklist.

### Rifle identity correction

`0x1088` is now `MOBY_ID_GADGET_PULSE_RIFLE`, based on the extracted gray/green legacy rifle mesh and [Pulse Rifle model reference](https://sketchfab.com/3d-models/pulse-rifle-2e4e6e3773a245baa069bea12ac88708). It is distinct from both the separately rendered UYA Flux Rifle and Deadlocked Fusion Rifle. The Deadlocked GadgetBox::g_GadgetDefs entry selects class 4246 (`0x1096`) for the active Fusion Rifle. No normal weapon-definition entry for class 4232 (`0x1088`) was found. This identifies its model without claiming the legacy class is available or fully functional.

### PROP naming review

Reviewed every canonical PROP entry. Sixty names were revised for consistent vocabulary and concise component/location descriptions; already clear names were kept. Renamed PROP identifiers and awkward legacy variants were removed rather than kept as duplicate aliases. All remaining declarations retain explicit lowercase hexadecimal IDs.

The 0x20e8/0x20e9/0x20ea extracted meshes show a bridge support, deck and deck section. Their asset/placement evidence spans Catacrom and Sarathos (plus Station assets for 0x20e9), so no Sarathos-only prefix is applied. The two display models are named Al Workshop Display (0x20fb) and Clank Room Display (0x243d). The 0x245d model is described as a ribbed housing; the prior light description was not established by its mesh.

Speculative legacy labels for 0x2103, 0x261e and 0x26ea are now UNKNOWN identifiers; no scenery, fake-island or Harbinger role is claimed without evidence. Historical descriptions remain in the identification worksheet Previous Name column. Known morph animals and feather debris were moved out of the PROP category in the enum.

| oClass | Canonical identifier |
| --- | --- |
| 0x010e | `MOBY_ID_MORPH_CHICKEN` |
| 0x01ac | `MOBY_ID_DEBRIS_FEATHER` |
| 0x02f6 | `MOBY_ID_PROP_GREEN_ORB_MODEL` |
| 0x0ceb | `MOBY_ID_PROP_SPIKED_RING_BLUE` |
| 0x0cec | `MOBY_ID_PROP_SPIKED_RING_BLUE_TALL` |
| 0x0e7d | `MOBY_ID_MORPH_SHEEP` |
| 0x1935 | `MOBY_ID_PROP_DIRECTION_ARROW` |
| 0x19af | `MOBY_ID_PROP_HOVEN_BRIDGE_SIDE_PANEL` |
| 0x19b2 | `MOBY_ID_PROP_HOVEN_BRIDGE_DEBRIS` |
| 0x1a29 | `MOBY_ID_PROP_HOVEN_BRIDGE_CENTER_PANEL` |
| 0x1a53 | `MOBY_ID_PROP_LARGE_ROCK` |
| 0x1bc3 | `MOBY_ID_MORPH_DUCK` |
| 0x2023 | `MOBY_ID_PROP_TELEPORT_PAD_MODEL` |
| 0x2031 | `MOBY_ID_MARAXUS_PROP_FLAG_BANNER` |
| 0x2076 | `MOBY_ID_PROP_BRIDGE_COMPONENT_2076` |
| 0x2083 | `MOBY_ID_PROP_BATTLE_BOT_PRISON_CELL` |
| 0x209c | `MOBY_ID_CATACROM_PROP_CIRCULAR_PLATFORM_RED` |
| 0x209f | `MOBY_ID_MARAXUS_PROP_RIBBON_BANNER` |
| 0x20c5 | `MOBY_ID_PROP_CONTAINMENT_WALKWAY` |
| 0x20c8 | `MOBY_ID_DREADZONE_STATION_PROP_CONTAINMENT_UPPER_GLASS_RING` |
| 0x20c9 | `MOBY_ID_PROP_CONTAINMENT_GLASS_TUBE` |
| 0x20e8 | `MOBY_ID_PROP_BRIDGE_SUPPORT` |
| 0x20e9 | `MOBY_ID_PROP_BRIDGE_DECK` |
| 0x20ea | `MOBY_ID_PROP_BRIDGE_DECK_SECTION` |
| 0x20f0 | `MOBY_ID_PROP_RED_LIGHT_PLATFORM` |
| 0x20fb | `MOBY_ID_DREADZONE_STATION_PROP_AL_WORKSHOP_DISPLAY` |
| 0x2103 | `MOBY_ID_UNKNOWN_2103` |
| 0x2105 | `MOBY_ID_PROP_CONTAINMENT_GLASS_PANEL` |
| 0x211e | `MOBY_ID_SARATHOS_PROP_LEVIATHAN_LAIR_GLASS_ASSEMBLY` |
| 0x211f | `MOBY_ID_SARATHOS_PROP_LEVIATHAN_LAIR_GLASS_PANEL` |
| 0x2126 | `MOBY_ID_DREADZONE_STATION_PROP_BATTLEDOME_SHUTTLE` |
| 0x212b | `MOBY_ID_DREADZONE_STATION_PROP_AMBIENT_SHIP_GRAY_LARGE` |
| 0x212c | `MOBY_ID_DREADZONE_STATION_PROP_AMBIENT_SHIP_GRAY` |
| 0x212d | `MOBY_ID_PROP_AMBIENT_SHIP_GRAY_SEGMENTED` |
| 0x212e | `MOBY_ID_DREADZONE_STATION_PROP_AMBIENT_SHIP_RED` |
| 0x241a | `MOBY_ID_PROP_CAMERA_LIGHT_STAND` |
| 0x243d | `MOBY_ID_DREADZONE_STATION_PROP_CLANK_ROOM_DISPLAY` |
| 0x245a | `MOBY_ID_DREADZONE_STATION_PROP_FLOOR_LIGHT_PAIR` |
| 0x245b | `MOBY_ID_DREADZONE_STATION_PROP_FLOOR_LIGHT_STRIP` |
| 0x245d | `MOBY_ID_DREADZONE_STATION_PROP_RIBBED_HOUSING_MODEL` |
| 0x245e | `MOBY_ID_DREADZONE_STATION_PROP_CLAW_LIGHT_BLUE` |
| 0x24ab | `MOBY_ID_DREADZONE_STATION_PROP_CLANK_CHAIR` |
| 0x24d8 | `MOBY_ID_SHAAR_PROP_TEMPLE_FLAG_BANNER` |
| 0x2509 | `MOBY_ID_STYGIA_PROP_AMBIENT_FLYING_BOT` |
| 0x250f | `MOBY_ID_TORVAL_PROP_GLASS_CORRIDOR_FLOOR` |
| 0x2607 | `MOBY_ID_DREADZONE_STATION_PROP_ELEVATOR_RED` |
| 0x261e | `MOBY_ID_UNKNOWN_261E` |
| 0x2639 | `MOBY_ID_PROP_CIRCULAR_BARRICADE` |
| 0x2659 | `MOBY_ID_GHOST_STATION_PROP_AMBIENT_SHIP` |
| 0x2667 | `MOBY_ID_CATACROM_PROP_FLAGPOLE` |
| 0x2677 | `MOBY_ID_DREADZONE_STATION_PROP_LIFT_RED` |
| 0x2692 | `MOBY_ID_MORPH_PIG` |
| 0x269c | `MOBY_ID_KRONOS_PROP_AMBIENT_SHIP` |
| 0x26ab | `MOBY_ID_PROP_GRIND_RAIL_END_CAP` |
| 0x26ea | `MOBY_ID_UNKNOWN_26EA` |
| 0x2720 | `MOBY_ID_DREADZONE_STATION_PROP_AMBIENT_SHIP_BLUE` |
| 0x2739 | `MOBY_ID_PROP_CONTAINMENT_BUILDING_SECTION_2739` |
| 0x273a | `MOBY_ID_PROP_CONTAINMENT_BUILDING_SECTION_273A` |
| 0x2766 | `MOBY_ID_DREADZONE_STATION_PROP_INTERPLANETARY_TRANSPORT_VARIANT_2766` |
| 0x2789 | `MOBY_ID_SHAAR_PROP_TEMPLE_SIDE_POSTS` |

### Body-part and FX interface identification

This pass identifies 13 previously unresolved entries and refines three earlier model/effect labels. Body-part names are model-family identifications, not verified implementations of dismemberment or network synchronization. Every former identifier for these revised classes is removed rather than retained as another UNKNOWN or obsolete model alias. Numeric class values are unchanged.

| oClass | Name | Result |
| --- | --- | --- |
| 0x2470 | Ghost Robot Zombie Torso | Model family identified |
| 0x2471 | Ghost Robot Zombie Legs | Model family identified |
| 0x24da | Robot Zombie Head Model | Model family identified |
| 0x2123 | DZ Striker Legs Model Variant 2123 | Model family identified |
| 0x2125 | DZ Striker Torso Model Variant 2125 | Model family identified |
| 0x20de | Battle Bot Prison Cell Base Model | Model family identified |
| 0x26af | Blue Column Fragments Model | Model family identified |
| 0x20af | Spoked Wheel Fragments Model | Model family identified |
| 0x1d5c | Hex Nut Model Variant 1d5c | Model family identified |
| 0x20be | Reactor | Identified role |
| 0x200f | Large Gun Flash Effect | Identified role |
| 0x2018 | Two Point Lightning Effect | Identified role |
| 0x2760 | Vehicle Player Teleport Effect | Identified role |
| 0x1e29 | Decloak Effect | Identified role |
| 0x276e | Vehicle Spawn Teleport Effect | Identified role |
| 0x20b8 | Machinegun Muzzle Flash Effect | Identified role |

The FX roles are supported by prototype `game_dl/FXSpawn.cpp`, the matching native interface queries/factories in the NTSC-U multiplayer Sarathos overlay, and local Horizon references. `payload/game.c` checks `0x2018` after `gfxDrawSimpleTwoPointLightning`; `survival/include/game.h` identifies Reactor as `0x20be`, used in the render-cost dispatch in `survival/mob.c`. Relevant native wrapper addresses and factory calls are in the worksheet evidence column.

The former missile-shaped model descriptions for `0x1e29` and `0x276e` did not establish their gameplay purpose: the FX interface now identifies them as decloak and vehicle-spawn teleport effects. Stored geometry can therefore mislead runtime-role identification.

Body comparisons used the full Robot Zombie/Ghost Robot Zombie/Striker meshes and exact texture PNG fingerprints. The cell base shares ten distinct texture fingerprints with the cell; texture sharing alone was not treated as enough without a matching model component. Animation differences were retained: Ghost Zombie torso 42 joints/four slots versus normal torso three slots; Striker torso variant `0x2125` has 34 joints/three slots versus `0x2133` with 38 joints/17 slots. No slot-to-action labels were guessed.

Global online model folders are storage-slot numbers, not oClasses, and their numbers were not used to identify skins in this pass. No live gameplay verification was performed and no additional synchronization status was marked complete.

### Native gameplay-system interfaces

This pass identifies eight previously unresolved entries and replaces two earlier stored-model descriptions with verified interface roles. All ten results are code-backed; no additional live gameplay or synchronization implementation was tested. Their numeric IDs and map/mission evidence are unchanged.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x0ae0 | Ammo Pickup Spawner | mobyutil.cpp defines M2784_AmmoSpawnInterface_t::SpawnAmmo. MB_standardDeath queries class 0x0ae0 and invokes the callback after calculating enemy ammo drops. Retail NTSC-U multiplayer Sarathos queries occur at 0x003e503c and 0x00501aac; registered updater 0x003ac050 handles GetGadgetAmmo/GetGadgetMaxAmmo/GadgetAmmoAdd. This identifies the ammo-spawning/pickup class without naming a specific weapon ammo model. |
| 0x1cd7 | Debris Particle Effect | mobyutil.cpp MB_BlowCorn creates destruction chunks and queries M7383_Interface_t for class 0x1cd7, passing the generated chunk list to its Spawn callback. Native Sarathos factory 0x0041c7f0 creates 0x1cd7 at 0x0041c840; its helper 0x0041cb38 emits particles and updater 0x0041cef0 tracks lifetime/positions. Identified as chunk-associated particle FX; exact flame-versus-electrical subtype is deliberately left unassigned. |
| 0x26a9 | Infection Effect | move.cpp obtains post-effect definition 6 (MOD_PFX_INFECTION in guber/Mods.cpp), sets infection reaction state, queries M9897_Interface_t for 0x26a9, and creates or extends pInfectionMoby via CreateMoby/SetLifetime callbacks. Retail Sarathos interface lookup at 0x00517ee8-0x00517ef4 and create/extend calls at 0x00517f2c and 0x00517f3c match this flow. No unverified retail Omega-mod marketing name is assigned. |
| 0x265b | Multiplayer Holoshield Manager | weapons.cpp M9819_Interface_t exposes InitHoloShields/AddHoloShield/RemoveHoloShield/TurnOnHoloShields/TurnOffHoloShields. WPN_TurnOnHoloShields and WPN_TurnOffHoloShields explicitly query class 0x265b only when g_gameType is multiplayer. Retail Sarathos lookups include 0x005a3904 and 0x005a39e0. This is the shield-management interface class, not the shield projectile. |
| 0x2682 | Skill Point Tracker | stats.cpp and move.cpp use ST_SkillPointMobyInterface callbacks obtained from class 0x2682 for enemy kills, vehicle/bot kill attribution and reaction events. Retail Sarathos ST_RegisterStatKill queries include 0x005b7dec, 0x005b8244 and 0x005b832c. This names the shared tracking interface, not a collectible or an individual planet skill point. |
| 0x2052 | Landstalker Shot | Retail Sarathos factory 0x004898d0 creates 0x2052 at 0x00489944 and is called from the Landstalker weapon-code region at 0x0047c194. stats.cpp ST_RegisterStatKill explicitly recognizes 0x2052 and increments killsWithVehicleWeaps[0]/killsWhileInVehicle; the corresponding source position resolves via the firing player ancestry. Updater 0x00488ae8 performs collision/damage. Projectile role is verified; laser-versus-shell terminology is not inferred. |
| 0x2120 | Camera Training Manager | freeze.cpp mode_freezeInit/mode_freezeUnInit and projectgui menu code query CameraTrainingInterface at class 0x2120. The interface receives pause/unpause callbacks and gates controller-option editing during training. Retail Sarathos queries at 0x004df200 and 0x004df340 match the freeze functions; MenuMain_StartOptions queries at 0x005606a8. The class uses minimal stored geometry, which did not reveal this role. |
| 0x20a3 | Mission Control | Wrench underlay/dl_moby_classes.asset explicitly names class 8355 (0x20a3) Mission Control. projectgui/menu/menuplanet.cpp queries its 0x10 interface with size 0x1c when changing Station missions, consistent with the LevelControllerInterface methods in missionfunc.h. Retail Sarathos menu lookups include 0x00567ee4, 0x00567ef8 and 0x00568258. This is mission control rather than an unidentified Catacrom object. |
| 0x2022 | Environment Weather Manager | posteffects.cpp M8226_Interface_t exposes outdoor/indoor status, doorway visibility/clip geometry, lightning strikes and rain particles. PE_UpdateEnvEffectsForCameraWarp requests class 0x2022 and calls CameraWasTeleported before rebuilding snow particles. Retail Sarathos call at 0x005b3114 loads 0x2022 in its delay slot at 0x005b3118. The prior Mountain label described stored geometry, not the verified runtime system. |
| 0x2604 | King of the Hill Highlight | mobyfunc.cpp ProcessMobyShadows requests M9732_Interface_t from class 0x2604 and calls IsHillHighlightOnScreen/BuildHillHighlightPrimList/GetHillHighlightColor/GetHillHighlightAlpha. Retail Sarathos ProcessMobyShadows loads 0x2604 at 0x004f8724; the registered updater at 0x00444170 corresponds to M9732_KOTHHillUpdate. The prior striped-missile label was only a mesh description and is superseded by interface evidence. This does not assert that the cut/native KOTH mode is selectable. |

The generic stored meshes were misleading for `0x2022` (formerly Mountain) and `0x2604` (formerly Striped Missile Model). `posteffects.cpp` and `mobyfunc.cpp` expose weather/doorway methods and KOTH hill-highlight methods respectively, corroborated by retail interface queries. The earlier decision to discount the KOTH function label based on its mesh was overly cautious about the symbol and gave the mesh too much weight; the interface resolves that ambiguity.

The infection name follows the code enum MOD_PFX_INFECTION rather than guessing a retail mod name. The debris effect is deliberately called Debris Particle Effect: chunk-list spawning and particle emission are established, but a specific flame/electrical subtype has not been assigned. Skill Point Tracker is the shared interface class, not an assumption that every planet-specific helper serves the same purpose.

`underlay/dl_moby_classes.asset` supplies the explicit Mission Control name for class 8355 (0x20a3); the corresponding planet-menu interface use is consistent with it. Obsolete identifiers for revised classes are removed rather than retained as UNKNOWN/model aliases.

### Context help, lightning and gameplay cleanup

Eight previously unresolved classes now have code-backed role names. Native class-dispatch tables establish the update function for each overlay; unique normalized MIPS call signatures and the surrounding native code support the called-function identities. No runtime behavior or synchronization implementation changed.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x0c24 | Catacrom Context Help | Native class-dispatch update 0x00478960 in levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf: 0x00478a48 queues Help_QueueMessageOnce; repeated calls queue Help_QueueMessageOncePerLevel and delayed contextual help. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |
| 0x0c26 | Sarathos Context Help | Native class-dispatch update 0x004781e8 in levels/campaign/24_sarathos_swamp_splitscreen/overlay.elf: 0x00478464 calls Help_QueueMessageOncePerLevel after checking a linked gameplay object. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |
| 0x0c28 | Shaar Context Help | Native class-dispatch update 0x004c45f8 in levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf: 0x004c46b0 calls Help_QueueMessageOncePerLevel after gameplay-interface checks. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |
| 0x0c30 | Ghost Station Lightning Emitter | Native class-dispatch update 0x003d27b8 in levels/campaign/14_ghost_station/overlay.elf: 0x003d2aa0 calls Lightning_SimpleTwoPoint after randomized direction/position and visibility checks. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |
| 0x275c | Stygia Lightning Emitter (0x275c) | Native class-dispatch update 0x00407cf8 in levels/campaign/11_tempus_station/overlay.elf: 0x00407ef0 and 0x00408080 call Lightning_SimpleTwoPoint. Distinct emission path; exact variant semantics remain unassigned. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |
| 0x275e | Stygia Lightning Emitter (0x275e) | Native class-dispatch update 0x004084c8 in levels/campaign/11_tempus_station/overlay.elf: 0x00408608 calls Lightning_SimpleTwoPoint. Distinct emission path; exact variant semantics remain unassigned. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |
| 0x2146 | Temporary Weapon Reset | Native class-dispatch update 0x00460e10 in levels/campaign/10_torval_ruins/overlay.elf: 0x004610a0 calls CleanTemporaryWeapons and 0x004610c4 calls VoidTemporaryWeaponList. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |
| 0x1a2f | HUD Interaction Prompt | Native class-dispatch update 0x004109b8 in levels/multiplayer/41_battledome_tower/overlay.elf: 0x00411164 and 0x004111f0 call GUI_PrintPrompt; paired HudInfo_SetPromptLerp calls and contextual help checks establish the HUD prompt role. Called-function identities use unique normalized MIPS signatures corroborated by native call context. |

The two Stygia lightning emitters retain class-ID suffixes because their exact behavioral differences are not established. Similar nearby numeric IDs are not sufficient evidence to name other planet helpers. The thruster and mission-result sequence candidates remain unresolved pending stronger identification. Existing implementation status and placement evidence are preserved.

### Thruster effects and mission helpers

Three more unresolved roles are identified from native update paths and prototype definitions. No runtime synchronization behavior changed.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x00a7 | Thruster Effect | Prototype update/moby167.cpp defines update167 with thruster and pPack fields, SpawnMoby_167(int thruster), and _167_CreatePartFx; its update checks HERO_STATE_JET. Retail Torval class-dispatch update 0x003f4d28 checks hero movement states, attachment joints and emits particles; 0x003f52a4 calls the uniquely matched _167_CreatePartFx at 0x003f46a8. Broad thruster-effect role only; no specific gadget or vehicle assignment is claimed. The prototype factory body is incomplete. |
| 0x2102 | Mission Weapon Manager | Native Shaar Cooperative update 0x004c5908 in levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf manages per-player mission weapons. Init 0x004c5a70 saves and clears 32 gadget inventory entries; registered cleanup callback 0x004c5ef8 restores those same entries and the saved equipped weapon. Helpers use uniquely matched SetGadgetAmmo, GetGadgetMaxAmmo, GadgetHasAmmo, GadgetHasInfiniteAmmo and GetGadgetAmmo. Prototype mobyutil.cpp MB_standardDeath queries class 0x2102 to suppress ordinary enemy ammo drops while its override is active. This is a temporary mission weapon/inventory manager, not a physical pickup. |
| 0x2779 | DreadZone Station Context Help | Native class-dispatch update 0x004ec6a0 in levels/campaign/15_control_level/overlay.elf queues Help_QueueMessageOnce at 0x004ec7d4, 0x004ec7e8, 0x004ec844 and 0x004ec854. It chooses help from linked object states and health ratios. Help function identity is corroborated by unique normalized MIPS signatures; the object is placed in mission asset slot 4 in single-player and Cooperative Station Interior. No specific boss/tutorial title is assumed. |

The thruster identification is deliberately broad: the prototype factory body is incomplete, while its named fields, particle helper and retail update agree on the effect role. Mission Weapon Manager saves, temporarily replaces and restores inventory; it is separate from the Temporary Weapon Reset class. The Station help name describes verified behavior without guessing which encounter its messages describe. Mission-result sequencing remains under investigation.

### Elimination and Catacrom pylon objectives

Native objective callbacks and localized text distinguish two more unknown classes and correct one earlier visual-only name. The English text table uses 16-byte records containing a string offset and tag; tags 0x255c and 0x255d resolve to SCORE and TIME.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x20ed | Elimination Objective | Native Catacrom Cooperative updater 0x004cef08 uses timer PVar+0xac and SCORE/TIME HUD tags 0x255c/0x255d. Helper 0x004cf218 counts enemy classes from native table 0x003b0440 and queued enemies in wave class 0x2112; completion helper 0x004cf350 compares progress PVar+0xa8 with total/difficulty-scaled thresholds. Pylon 0x2402 also reports completion through its interface at 0x004bf860, so Elimination Objective deliberately covers more than direct enemy kills. Localized English strings are decoded from globals/misc/boot/english.bin. |
| 0x274c | Catacrom Pylon Completion Objective | Native Catacrom Cooperative updater 0x004cf760 counts placed pylons of class 0x2402 at initialization, then calls that class interface 0x14 callback +0x04 for each pylon and counts completed entries. Pylon callback 0x004bf960 returns true exactly in state 4. Objective success predicate 0x004cf980 checks completed count against total and optional remaining time; failure predicate 0x004cf9b8 checks time expiry. SCORE/TIME fields use decoded English tags 0x255c/0x255d. No specific retail challenge title is assigned. |
| 0x2402 | Catacrom Enemy Wave Pylon | Correction to earlier visual-only Stone Pylon Model. Native Catacrom update 0x004bf5a0 checks a linked moby group and class 0x26eb completion interfaces, waits a configured delay, deactivates linked objects, emits destruction effects and reports completion to 0x20ed before entering state 4. Callback 0x004bf960 exposes that completed state to objective 0x274c. Render confirms the stone-pylon appearance, but native behavior establishes an active wave-related gameplay object rather than scenery. Exact retail challenge terminology remains unassigned. |

The prior stone-pylon name described its mesh but missed its native objective behavior. Elimination is used instead of Enemy Kill because pylons can report progress through the same interface. Exact retail challenge names are not assumed. Class 0x2116 also displays SCORE/TIME, but those generic strings alone do not distinguish its scoring rules, so it remains unresolved. No synchronization implementation or implementation-status flags changed.

### Vox encounter and native gameplay managers

Six more unresolved classes are identified. Update addresses below are paired with their actual source overlay; compiled code availability alone does not establish a placed object on every map.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x2606 | Gleeman Vox | Retail Station Interior class-dispatch updater 0x004d7308 in levels/campaign/15_control_level/overlay.elf and its behavior helpers control the Vox combat vehicle seen in the extracted model. Attack call 0x004da9f0 invokes 0x004e4db0 to launch the linked spider-bot group, while 0x004dba44 invokes the 0x26b0 attack factory. Class 0x263d remains the separate upper-body model. Visual model, mission placement and attack behavior corroborate the boss identity; exact phase-specific names are not asserted. |
| 0x2608 | Vox Spider Bot | Extracted 0x2608 model is the small three-legged robot used in the Vox encounter. Retail Station Interior updater 0x004e3f40 processes damage, turns/moves toward targets, transitions animations and updates reaction effects. Group-launch helper 0x004e4db0 is called from Vox behavior at 0x004da9f0. The spider-bot attack is also described in the Deadlocked walkthrough: https://gamefaqs.gamespot.com/ps2/927167-ratchet-deadlocked/faqs/41057 . No claim that this is a generic robot enemy outside the Vox encounter. |
| 0x199d | Camera Settings Volume | Retail Battledome updater 0x0040dab8 in levels/multiplayer/41_battledome_tower/overlay.elf loops player positions, checks a configured area via MB_IsPntInArea, and applies per-camera overrides through 0x0049c538/0x0049c648/0x0049c590/0x0049c890. Those helpers index the native 0x470-byte camera records and write the active camera settings/flags. This is a regional camera-settings volume, not a visible prop; exact individual tuning-field names remain unassigned. |
| 0x2672 | Countdown Objective | Retail Station Interior updater 0x004a0a50 decrements PVar+0x70, plays countdown beeps and draws the TIME label (English string tag 0x255d) through uiShowTimer at 0x004a0d40. Init 0x004a0d80 converts configured seconds to 60 Hz ticks. Predicate 0x004a0e30 tests expiry; the Station Interior branch additionally starts repeated nearby explosion effects after expiry. Countdown objective role is established without assuming a specific challenge title. |
| 0x0f6e | Cinematic Sequence | Retail Torval updater 0x003c9608 waits for valid player/gameplay states, queues and plays configured movies at 0x003c9894/0x003c98ac, changes player presentation/control state, and restores visibility at 0x003c9d8c. Its continuation can warp players at 0x003c9c34 and invoke memcard_Save at 0x003c9ce0. This supports a configurable cinematic-sequence object rather than a specific movie or planet transition. The cached atof name at 0x00594d48 is not used as semantic evidence. |
| 0x106a | Multiplayer Rules Manager | Retail multiplayer updater 0x003bd5a8 in levels/multiplayer/41_battledome_tower/overlay.elf initializes native game-controller state through 0x0061e808, converting GameOptions.Timelimit minutes to milliseconds and passing its conquest/CTF/deathmatch data blocks. Prototype guber/GameController.h defines that GB_InitGameController argument contract; the native callee initializes the corresponding shared game-state fields. The update handles multiplayer team/node counters, queries the bolt-crank interface and calls the ongoing game-controller update. Shared multiplayer role; no Station-only prefix is appropriate despite limited placed-instance evidence. |

The Vox spider-bot identity combines native animation/damage and group-launch code with the extracted model. The walkthrough corroborates the attack terminology; it does not supply the numeric oClass. Camera Settings Volume deliberately leaves its individual camera tuning fields unnamed. Countdown Objective and Cinematic Sequence describe verified behavior without guessing challenge/movie titles. Native destructor/atof labels from earlier automatic matching are not treated as semantic evidence. No synchronization implementation changed.

### Missing boss dispatch entries, lift and fire emitter

Four previously unresolved roles and one model correction are added. Individual class/update/getter triples recovered in overlays omitted by the earlier whole-table scan establish the boss actor addresses. No claim is made that every missing table is now recovered.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x20b5 | Shellshock | Recovered native dispatch entry 0x003c09bc in levels/campaign/5_dark_cathedral/overlay.elf (also Cooperative 25_dark_cathedral_splitscreen): class 0x20b5, updater 0x004d6dc0, interface getter 0x003c1450. Extracted green armored boss model has 76 joints and 26 populated animation slots; native update/attack logic spans 0x004d6dc0-0x004d9fa8. Model and Kronos encounter context match Shellshock (https://ratchet-galaxy.com/en/games/ps2/ratchet-deadlocked/encyclopedia/characters/shellshock). This is the combat actor; 0x24d5 is a separate model. |
| 0x24ba | The Eviscerator | Recovered Station native dispatch entry 0x003c6b8c in levels/campaign/1_dreadzone_station/overlay.elf: class 0x24ba, updater 0x00504d48, interface getter 0x003c79cc. Extracted blade-armed boss model has 111 joints and 33 populated animation slots; native actor has initialization, damage/state and attack behavior helpers. The model and encounter match the Eviscerator (https://ratchet-galaxy.com/en/games/ps2/ratchet-deadlocked/encyclopedia/characters/eviscerator). No inference that the multiplayer skin is the same oClass. |
| 0x24d5 | Shellshock Model | Correction: 0x24d5 is the separate Shellshock model at moby_classes/unsorted/9429, with 73 joints and one animation slot; rendered model confirms Shellshock appearance. The native combat actor recovered in Kronos is 0x20b5 with 76 joints, 26 populated slots and updater 0x004d6dc0. Retain the separate class/model identity rather than aliasing these numeric IDs. Exact use of the one-slot model remains unverified. |
| 0x26f2 | Orxon Fire and Smoke Emitter | Native Orxon Cooperative update 0x003ca3a0 in levels/campaign/28_mining_facility_splitscreen/overlay.elf emits SpawnPart_127 calls at 0x003ca514 and 0x003ca590. First call selects texture slot 7 (smoke); second selects slot 5 or 6 (flames). Prototype partupd.cpp confirms texID indexes PartClassTexs[127]; inspected extracted particle_textures/127/5.png, 6.png and 7.png confirm flame/smoke sprites. Update uses visibility gating, randomized lifetime/scale and upward velocity. No contact-damage hazard claim. |
| 0x202a | Catacrom Lift Platform | Native Catacrom update 0x0047e110 checks player proximity/contact and carries a circular platform through staged movement. In 0x0047e650-0x0047e6cc it sets a 120-tick movement interval, interpolates between the configured height and linked transform height, and writes the result to moby position Z; corresponding reverse-motion path is at 0x0047e7d0-0x0047e884. Extracted circular pad model corroborates a lift platform. Exact challenge-specific title is not assigned. |

The earlier Shellshock identifier at 0x24d5 described a separate one-animation model, not the newly recovered combat actor. It is renamed explicitly rather than sharing a numeric alias. The actual use of that model is still unverified. Fire/smoke identification uses the particle-class texture table, not a guess from the emitter mesh. Lift identification uses native position-Z interpolation and the circular platform model. No new synchronization implementation was tested.

### Swingshot and Station training systems

Five more unknown roles are identified. Recovered Station dispatch entries expose several previously unscanned systems. English tutorial text provides direct Swingshot and weapon-training evidence.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x00bf | Swingshot Target | Retail Torval updater 0x004129a8 resolves optional linked/parent mobys, aligns to gravity and passes the active target into per-camera helper 0x004e76c0. Its proximity/orientation branch calls Help_QueueMessageOnce at 0x00412f44 with text tag 0x3543. Decoded English text reads: Jump towards swing targets and hold down [Circle] to latch on with the Swingshot. Native target behavior and explicit hint identify the role; class 0x19c4 remains the separate Swingshot orb model. |
| 0x0c23 | DreadZone Station Context Help (0x0c23) | Recovered Station dispatch maps class 0x0c23 to updater 0x003d8858 in levels/campaign/1_dreadzone_station/overlay.elf. It checks tutorial/gameplay conditions and queues many Help_QueueMessageOnce/RepeatDelay/Delay calls. Native tags 0x3544 and 0x25b5 resolve in English text to gadget selection/use and EMP hints. It also performs Station tutorial setup such as SwitchArmor, so the name does not imply a message-only side-effect-free object. Distinct from Station Interior class 0x2779. |
| 0x2148 | DreadZone Station Weapon Training Manager | Recovered Station updater 0x0045ed88 in levels/campaign/1_dreadzone_station/overlay.elf coordinates delayed tutorial help, per-level hints and weapon checks including HandGadgetID. At 0x0045f30c it queues text tag 0x309e, decoded as Try using the Magma Cannon on the next set of enemies. Other weapon-state checks and staged tutorial progression support weapon training rather than a generic renderer or physical pickup; exact retail challenge title is not assumed. |
| 0x20d9 | DreadZone Station Forced Weapon Manager | Recovered Station updater 0x004aee00 in levels/campaign/1_dreadzone_station/overlay.elf iterates player records and enforces the gadget ID configured at PVar+0x00. It checks equipped weapon at Hero+0x2318, queries GetGadgetLevel, grants a missing gadget via SetGadgetLevel, requests its equip and optionally fills ammunition through SetGadgetAmmo using the gadget definition. Its inactive state clears corresponding player restrictions. This is distinct from 0x2102, which snapshots and restores whole mission inventories. |
| 0x2670 | DreadZone Station Ammo Rate Manager | Recovered Station updater 0x004ca450 in levels/campaign/1_dreadzone_station/overlay.elf iterates players and gadget IDs 2-19, skips gadgets that are not quick-selectable or have infinite ammo, and derives a frame interval from configured signed rate PVar+0x00 and gadget maximum ammo. Positive configured rate calls GadgetAmmoSub; negative rate calls GadgetAmmoAdd. Identified as configurable ammo drain/regeneration, not a weapon model. |

Two different Station context-help objects remain separate: 0x0c23 handles main-Station tutorial/gameplay hints and setup; 0x2779 is the Interior help object. The forced-weapon and ammo-rate classes are separate from the inventory-preserving mission manager 0x2102. No runtime synchronization behavior or implementation flags changed.

### Timed checkpoint routes and Vox model attachments

Three more unknowns and one visual-only description are resolved. The checkpoint pairing is established by direct callbacks between the two classes, rather than generic SCORE/TIME labels alone.

| oClass | Name | Evidence |
| --- | --- | --- |
| 0x2116 | Timed Checkpoint Objective | Native Catacrom init 0x004cc170 in levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf counts checkpoint class 0x2117 and its required flag via 0x004cd488, initializes a difficulty-scaled timer and links checkpoint dependencies. Callback 0x004cc318 adds configured seconds to the timer; 0x004cc378 increments reached count and decrements required checkpoints. Success predicate 0x004cc2f0 checks remaining required checkpoints; failure predicate 0x004cc300 checks expired time. Updater 0x004cbfb8 draws SCORE/TIME. This supports timed checkpoint routes across maps, not a specific named challenge. |
| 0x2117 | Race Checkpoint | Correction to visual-only DreadZone Emblem Model. Native Catacrom updater 0x004cc3c0 in levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf checks player crossing/proximity helpers, calls objective 0x2116 timer-add callback 0x004cc318 and score/required-count callback 0x004cc378 when reached, then transitions its visible state and manages linked next checkpoints. Callback 0x004cd488 exposes the required flag PVar+0x0e. The emblem mesh is the visible checkpoint marker, not merely scenery. |
| 0x260b | Vox Combat Rig Model (0x260b) | Native Vox setup in Station Interior overlay explicitly creates class 0x260b at 0x004d9684, stores it in boss PVar+0x108, assigns the boss as parent, and copies its transform/draw settings. Companion models are upper body 0x263d and rig 0x260c. Render shows the articulated black/red combat-rig body; core has 64 joints and 35 populated animation slots. Boss attachment is verified; exact phase-specific retail terminology is not established. |
| 0x260c | Vox Combat Rig Model (0x260c) | Native Vox setup in Station Interior overlay explicitly creates class 0x260c at 0x004d96dc, stores it in boss PVar+0x10c, assigns the boss as parent, and copies its transform/draw settings. Render shows a distinct articulated red/black rig; core has 42 joints and 36 populated animation slots. It is separate from 0x260b and the main actor 0x2606; exact phase-specific retail terminology is not established. |

The Vox rig models retain ID suffixes because their attachment to the boss is established but exact phase names are not. Both are separate animated model objects; neither aliases the main boss actor. Race Checkpoint corrects an earlier scenery classification. No synchronization implementation or status was changed.

### Kronos context help

- 0x0c27 � Kronos Context Help: Recovered Kronos native dispatch maps class 0x0c27 to update 0x003ca490 in levels/campaign/5_dark_cathedral/overlay.elf (same address in Cooperative 25_dark_cathedral_splitscreen). It checks each player position against configured area PVar+0x00, tests the stored help-record timestamp with a 216000 ms interval, then queues message tag 0x2f9c/help record 0x0672 at 0x003ca524 through wrapper 0x00546db0. The wrapper reads the native help-record table and forwards to the help queue at 0x00546a28. Message content is not decoded; regional context-help role follows actual area/message logic, not neighboring class numbers.

The help wrapper had only an automatic FUN label in the cached function list. Its own table access and queue call were inspected before naming the object. Exact message wording remains unassigned.

### Linked-object and native Juggernaut leads

- `0x00a6`: User suggests Dark Cathedral doors moving during a cutscene. The Torval updater at `0x00405778` resolves four linked objects and, on a timer, moves one from state `0x50` to `0x51` at the parent position. It also has a three-hit/cooldown path. No placed instance or linked door class has been established, so retain the unknown enum pending confirmation. Do not infer that states `0x50`/`0x51` universally mean door states.
- `0x2751`: Native multiplayer Juggernaut setup creates a shared object, and later paths copy a hero moby position into it before calls using that object. Investigate the apparent effect/audio attachment before naming it as a manager. Native source is `levels/multiplayer/44_sarathos_swamp/overlay.elf`; the audited create call is `0x005d0e10`.

These are investigation leads, not new confirmed names or synchronization implementations.

### Pickup groups and native Juggernaut audio

- `0x261e` — **Pickup Group Manager**: Native multiplayer Sarathos creation 0x00445920 initializes sixteen linked-index slots to -1 and stores group key at PVar+0x40. Scan 0x00445e10 gathers pickup pads (0x261f, key PVar+0x80) and turret-shield upgrades (0x2628, key PVar+0x00) matching that key. Functions 0x00445a00, 0x00445b18 and 0x00445c30 change linked object settings, disable them and restore them, using class-specific callbacks when available. Updater 0x00445ee8 removes the manager when both Nodes and SpecialPickups options are off; otherwise it rescans every ten timer units. This is a pickup group manager, not a visible pickup model.
- `0x2751` — **Multiplayer Juggernaut Sound Source**: Native multiplayer Sarathos creates one shared class 0x2751 object at 0x005d0e10 only when GameOptions.Juggernaut (+0x32) is enabled. At 0x005dc444..0x005dc458 the hero moby position is copied into this object and sound_MobyPlay(0, 0, object) is called. At 0x005ed314..0x005ed334 the same object follows the hero and is passed to SOUND_PLAY_LOOP with sound index 1. Inspected sound_MobyPlay implementation at 0x0058f6d0 reads the object class sound table and associates its sound handle with that moby; loop wrapper 0x0058ceb8 calls it and maintains the handle. The established role is a positional sound source for native multiplayer Juggernaut, not its game-rules manager.

Addresses above refer to `levels/multiplayer/44_sarathos_swamp/overlay.elf`. These names describe observed native roles; neither marks synchronization as implemented. The native multiplayer Juggernaut sound source is separate from any Horizon custom mode.

### Cooperative warp, backpack and mission settings roles

- `0x211a` — **Cooperative Area Partner Warp**: Native updater is restricted to Cooperative and removes itself otherwise. It compares both player positions against area PVar+0x00. When exactly one is inside, it selects the other player as the warp subject, optionally checks exclusion area PVar+0x04, then uses the inside player to obtain a destination and calls Warp at 0x0049b1e0. Cooldown comes from PVar+0x08. Distinct from 0x250d, which selects the inside player instead. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x250d` — **Cooperative Area Exit Warp**: Native updater checks Cooperative context and both player positions against area PVar+0x00. When exactly one is inside, XOR selection at 0x004bf334 chooses that inside player as the warp subject; the other player supplies the destination. It rechecks the area before Warp at 0x004bf3d8 and applies configured cooldown. This is the opposite selection direction from 0x211a, not an alias. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x246b` — **Backpack Model 246b**: Hero_UpdatePlayerMoby creates class 0x246b at 0x005ddcd0 in non-multiplayer contexts and stores it at Hero+0x23e0. Native PlayBackpackIdle at 0x005f0660 reads exactly Hero+0x23e0/+0x23e4 as its two backpack models and transitions their animations. Prototype Hero.cpp PlayBackpackIdle and TransBackpackAnim identify this as gadgets[3].pMoby; dltypes.txt Gadget pMoby offset 0x20 and Hero gadgets offset 0x22d0 give 0x22d0+3*0x50+0x20=0x23e0. The model is thus a backpack-slot attachment, not an unidentified actor or an assumed armor pickup. Exact branded gadget identity remains unspecified. Source: `levels/multiplayer/44_sarathos_swamp/overlay.elf`.
- `0x268c` — **Target Stats Override Manager**: Updater iterates target mobys and matches up to twenty class-keyed sixteen-byte settings records. It obtains TargetVars through helper 0x00595da0, overrides hitPoints/maxHitPoints at +0x00/+0x04, attackDamage bytes +0x08..+0x0a, moby XP at +0xb6 and bolts at +0xb4, skipping fields configured as -1. A conditional scaling path applies global multipliers from PVar+0x140..+0x14c. TargetVars and moby field meanings are confirmed by prototype dltypes.txt, not the erroneous FID name nwGotSystemMessage on an unrelated call. It also has a dropship-specific interface path. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x20c1` — **Eliminate Linked Targets Objective**: Helper 0x004d5b78 walks configured linked targets and grouped moby lists, calls MB_IsDead on each and returns the surviving count. Initialization saves that count as current and original totals at PVar+0x75/+0x76. Updater refreshes the count and objective HUD; exposed completion callback 0x004d5d20 returns true when the surviving count is zero. Native objective state/progress callbacks and TargetVars death checks establish an elimination objective, not a generic visual object. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x2745` — **DreadZone Station Mission Completion Sequence**: The mission-4 instance waits for a linked moby destruction flag, updates mission completion/result counters, then progresses through native movie and transition states. Movie IDs 0x15 and 0x16 are queued/played at 0x004ec0c8/0x004ec0d0 and 0x004ec180/0x004ec188. Subsequent states wait for transition availability and initiate the next stage/menu. Name describes its observed result/cinematic role without assigning an unverified cutscene title or boss name. Source: `levels/campaign/15_control_level/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added. Backpack model retains its ID suffix because the exact gadget variant is not established.

### Geometry animation, Valix platform and gameplay help

- `0x0ce9` — **Level Geometry Color Animator**: Updater resolves a linked level-geometry group at PVar+0x00 and interpolates configured RGB endpoints at +0x20..+0x25 using time/sine or view-angle-dependent paths. At 0x003c88dc and 0x003c8af8 it passes RGB components to helper 0x005ecfb8 for each linked thirty-two-byte TieInstance. That helper updates the packed six-bit colors, TieInstance.flags, cache location and cached rendered colors. The object also registers a draw callback at 0x003c8c10. Name states the verified color-animation role without treating its minimal mesh as physical scenery or assuming that every path only changes texture UVs. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x1671` — **Valix Moving Disc Platform**: Rendered model is a circular metal platform. Native updater compares each player Hero+0x02ec against this moby and tracks standing time; prototype HeroGround at Hero+0x0250 names +0x009c as the standing ground pMoby, confirming that interpretation. Its state machine selects configured path/position records, saves/restores transform data and changes motion/animations with cosine, swing and movement callbacks. The class is placed in Valix mission asset slot 5 in both campaign and Cooperative. Moving disc platform is established; exact challenge-specific title is not assigned. Source: `levels/campaign/27_valix_lighthouse_splitscreen/overlay.elf`.
- `0x26c2` — **Conditional Gameplay Help Manager**: Updater snapshots player health, decrements message cooldowns and invokes helper 0x00405818. That helper evaluates 81 condition records, including recent damage, low health, equipped gadget, vehicle state, mission/progression flags and prior-message timestamps. It selects an eligible record with random/probability gating and queues up to two configured message tags at 0x00406178 through 0x00522210, matched to Help_QueueMessage. Registered callbacks and long cooldowns manage subsequent messages. This is conditional gameplay help/dialogue selection, not a Cooperative revival manager; checking health alone did not establish respawning. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Station countdown and safety teleport

- `0x2618` — **DreadZone Station Countdown Timer**: Initialization converts configured seconds at PVar+0x00 to a 60-Hz countdown at +0x04. The active state decrements it through FastDecTimer, formats native TIME text tag 0x255d and sends the remaining count to the timer HUD at 0x004d9b84..0x004d9b98. Expiry writes native result value 2 at 0x0021ebdc and enters completed state; an external completion flag also stops it. Countdown role is verified without assigning an unverified challenge title. Separate from 0x2672, which has an explosion sequence. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x265e` — **DreadZone Station Low Height Teleport**: Initialization clamps configured height PVar+0x00 to at least zero. Active update iterates player records, compares Hero position Z (+0x00a8) against that height, optionally checks configured area PVar+0x04, and invokes the hero state-change virtual method with state 0x92. Prototype HERO_STATE_ENUM and librac4 player.h identify 146 as MAGIC_TELEPORT. This is a low-height teleport safety trigger, not a damage/death plane. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Empty-update classes

The following remaining classes have a verified `jr ra; nop` update in the listed overlay. This does not prove they are unused: class models can be drawn or manipulated by parent code. Their next identification step is asset/creation-path or live-use evidence.

| Class | Update | Overlay |
| --- | --- | --- |
| 0x18a7 | 0x003d45e0 | levels/campaign/11_tempus_station/overlay.elf |
| 0x20e5 | 0x004b6658 | levels/campaign/28_mining_facility_splitscreen/overlay.elf |
| 0x2149 | 0x004c8448 | levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf |
| 0x2438 | 0x004b8190 | levels/campaign/28_mining_facility_splitscreen/overlay.elf |
| 0x24a1 | 0x004d33a8 | levels/campaign/15_control_level/overlay.elf |
| 0x24c9 | 0x004020d8 | levels/campaign/24_sarathos_swamp_splitscreen/overlay.elf |
| 0x254c | 0x00471e60 | levels/campaign/10_torval_ruins/overlay.elf |
| 0x2668 | 0x003f8f78 | levels/campaign/15_control_level/overlay.elf |
| 0x2680 | 0x00477f30 | levels/campaign/10_torval_ruins/overlay.elf |
| 0x2740 | 0x004ca130 | levels/campaign/1_dreadzone_station/overlay.elf |

### Torval statue and shuttle escape

- `0x26ec` — **Torval Statue and Shuttle Escape Sequence**: The mission asset slot 7 instance links through PVar+0x0c to mission Moby 524 (class 0x24ec, Ace Hardlight Statue) and through +0x10 to base-level Moby 168 (class 0x256d, Torval Escape Shuttle). Native states wait for configured group destruction, trigger linked objects and area conditions, move players/bots to the staging point, hide the statue, reveal the shuttle and finally animate shuttle departure. Last state advances linked shuttle position and height through 0x004dc42c..0x004dc558. The linked model identities establish statue/shuttle escape sequencing without guessing from a placeholder model. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x26ed` — **Torval Escape Countdown Objective**: Torval mission asset slot 7 contains this objective beside sequence 0x26ec; that sequence links to its mission Moby index 531 at PVar+0x08. Initialization converts PVar+0x74 seconds into the +0x76 frame counter and registers the native objective. It can start immediately or wait for its trigger flag, decrements the counter in state 2, displays TIME through native HUD call 0x004dcc3c and exposes expiry through callback 0x004dcce8. This establishes an escape countdown objective distinct from the statue/shuttle sequence and general Station timer. Source: `levels/campaign/10_torval_ruins/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Mission interfaces, geometry and shared effects

- `0x0c66` — **Level Geometry Transform Animator**: Native initializer loads configured level-model animation records with an 80-byte stride. Update evaluates animated rotations/motion, composes matrices and writes the linked level geometry transform records. At 0x003c84b0..0x003c8504 it copies those transforms into dynamically created collision-proxy mobys and posts their updates. This establishes level geometry transform animation, distinct from color animator 0x0ce9. Matching libuya name LEVEL_MODEL_ANIMATION is supporting evidence, not the sole basis. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x0d4e` — **Generic Explosion Effect**: Native factory 0x003e6e10 creates class 0x0d4e at 0x003e6e44. Its callers include explosive-crate code and weapon code. Torval updater 0x003d11e8 manages explosion growth, randomized debris/particles and timed removal, including SpawnPart_023 and radial vectors. Libuya independently labels the same legacy class EXPLOSION. Name deliberately describes the shared explosion effect rather than assigning it to one weapon. Source: `levels/multiplayer/44_sarathos_swamp/overlay.elf`.
- `0x0d1b` — **Enemy Laser Beam**: Native factory 0x00405fe0 creates class 0x0d1b at 0x00406014 and retains firing-parent, start/end vectors, damage and beam length data. Direct calls at 0x004660c8/0x004661c4 are in Cycloid class 0x243f code; calls at 0x004711d8/0x0047133c are in Laser Back class 0x24f9 code. Updater uses a damaging line/collision query, handles holoshield interception and registers the beam draw path. Shared enemy laser beam role is established; no exclusive enemy ownership is implied. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x20c0` — **Activate All Bolt Cranks Objective**: Initialization 0x004d9b38 scans mobys for interface 5 with size 0x10, retaining them in PVar+0x6c with count +0x8c. Callback 0x004d9bf8 requires every retained object completion fraction to reach 1.0. Native registrations for campaign bolt crank class 0x0b57 at 0x00482158 and node-base crank class 0x2075 at 0x004c5df0 expose that exact interface. The updater registers and completes a native objective when this all-cranks predicate succeeds. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x20cf` — **Hack Required Targets Objective**: Initialization 0x004a2c98 queries interface 0x0c with size 0x28 on level mobys and retains targets whose interface callback +0x20 marks them required. Completion callback 0x004a2d70 requires +0x0c to report activation for each retained target. Prototype Gadget_HackerRayTargetInterface_t explicitly names +0x20 IsTargetRequredForObjective and +0x0c IsTargetFullyActivated. It is the required hacking-target objective, distinct from crank completion. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x210f` — **Score Target Objective**: Native objective stores current score at PVar+0x88 and difficulty-dependent targets at +0x74 onward. Updater draws SCORE text tag 0x255c for both players, optionally displays a combo timer and advances objective state. Completion predicates 0x004c82e8/0x004c8338 compare current score against the selected target with timer/linked-object gates. Callback 0x004c83e8 adds weighted points, doubles them while the combo timer is active, and callback 0x004c8430 adds 600 timer ticks. Score-target objective is established without assigning one challenge name. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x211c` — **Shaar Linked Moby Removal Trigger**: Updater iterates three configured direct moby indices and configured moby-group lists, calling native DeleteMoby 0x005315c0 on each valid target. It then deletes itself at 0x004c45c0. This is a linked-object removal trigger, not a physical object or an enemy model. Instance appears in Shaar mission asset slot 3. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x24cf` — **Dark Cathedral Door Motion Control**: Dark Cathedral base-level instance Moby 150 references mobys 145 and 146, both class 0x2467 Dark Cathedral Door. Native open/close state machine advances a normalized fraction and helper 0x00476310 moves those two linked panels along their own matrix axes using an interpolated displacement. Exposed callbacks set the desired open flag. Mission links establish the exact door identity; shared-code inspection uses the Battledome overlay address pair. Source: `levels/multiplayer/41_battledome_tower/overlay.elf`.
- `0x2485` — **Shaar Landstalker Script Control**: Initialization resolves configured vehicle moby PVar+0x00, requests its 0x48-byte native interface and invokes callback +0x28 with this object as the controller. Prototype SpiderTankMainInterface_t (Landstalker) names callback +0x28 SetControllerMoby and size 0x48. Binding an external script controller to the Landstalker is verified; no unsupported enemy AI or player-driver behavior is assumed. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Endzone, health and movement constraints

- `0x24b5` — **DreadZone Station No Damage Objective**: Initialization clears a per-player health high-water array at PVar+0x6c. Success/failure predicates 0x004ae578 and 0x004ae5f8 wait for initial loading frames, update each active player maximum observed hitPoints, and return opposite results when current health falls below it. Update calls native objective-state handling 0x00585d40. This is a no-damage objective; it does not grant invulnerability or change player health. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x2145` — **DreadZone Station Defend Endzone Objective**: Native objective initializes a mission timer and an endzone timer from configured seconds. Helper 0x004de058 scans enemy/target mobys in configured area PVar+0x6c and drains the endzone timer while qualifying enemies occupy it. It draws the resulting percentage with English tag 0x363c, which decodes to Endzone Time, and draws the main TIME countdown separately. This establishes an endzone-defence objective rather than a generic progress graphic. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x2741` — **DreadZone Station Arena Boundary Field**: Helper 0x004e5e50 resolves two configured cuboid positions, uses their separation as a radius and checks every player distance from the first. For players at or beyond that radius it computes a vector toward the centre and submits a damage/momentum event. The updater also registers a native draw callback at 0x004e6080. The established role is an arena containment boundary field; no exact challenge title is assigned. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x247c` — **Movement Area Constraint**: Updater enables the object through PVar+0x0c. Query callback 0x004c5740 checks an incoming position against configured area PVar+0x00; positions already inside are accepted. Outside positions are clamped to the closest configured path/area point by helper 0x004c56b8, and the callback returns a distinct correction status. Additional callbacks expose its enabled state. The role is movement-area constraint; the evidence does not restrict callers to players, bots or vehicles. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Projectiles, spawner selection and support posts

- `0x1939` — **Cycloid Projectile**: Cycloid class 0x243f attack callback invokes factory 0x00431b30 at 0x004663b0, passing its owner, shot direction, position and configured damage. Factory creates class 0x1939. Updater advances the shot position, performs native line collision/damage tests, reflects from designated shield classes and emits trail particles before deletion. This establishes a Cycloid projectile, without assigning an unverified weapon name. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x274e` — **DreadZone Station External Spawner Selector**: Initialization resolves sixteen configured moby/condition pairs and validates interface 0x0b, size 0x10. Prototype Group_External_Spawner_Interface_t identifies its four callbacks as ActivateExternalSpawner, IsActive, IsFinishedSpawning and SpawnUpdate. Selection helper 0x004e4f78 filters valid pairs by the configured condition mode, chooses a random eligible entry and records its index. Activation wrapper 0x004e4eb8 calls the selected external spawner. This is a conditional external-spawner selector, not an assumed sequential wave manager. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x20e1` — **Shaar Support Post Reset Trigger**: On activation the updater iterates a configured moby group and calls 0x004016f0 on each linked support post. That callback clears its movement target at PVar+0x08 and selects state 2. The 0x2092 support-post updater interpolates toward that target; helper 0x00401350 computes Z as the saved starting height minus eleven times its movement fraction. Clearing the fraction therefore restores the original raised position. The trigger then enters its completed state 2. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Vehicle paths, gadget pickups and group activation

- `0x20e0` — **Landstalker Path Control**: Resolves a configured vehicle and path, requests SpiderTankMainInterface_t (interface zero, size 0x48), and binds itself through SetControllerMoby at interface+0x28. Its controller callbacks expose a normalized horizontal vector toward the current path vertex and command bits derived from that vertex. The updater advances vertices when the vehicle reaches them, supports reversal/looping and timed pauses, and can wait for the driver. This is a Landstalker path controller shared across multiple planets. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x2104` — **Gadget Pickup Spawner**: Factory 0x004c62f8 creates class 0x2104 with a gadget ID and quantity. Helper 0x004c6950 obtains the corresponding gadget information and creates the pickup display from its model class. The updater detects a player within two units, hides the display and invokes inventory helper 0x004c5d38 with that player, gadget ID and quantity. It then supports a configured respawn delay or deletes the pickup. The inventory helper reads and updates the player gadget data and selects the acquired gadget; no specific weapon or ammo subtype is assumed. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x211d` — **Maraxus Area Group Activation Sequence**: Waits for an active player to enter configured area PVar+0x18. Activation callback 0x0046d408 sets or clears trigger bit 0x04 on several configured moby groups through native group helper 0x00556ea0. It then waits for group PVar+0x1c to have no live members, using counter 0x00556d90, before callback 0x0046d498 applies the completion group-trigger settings. This establishes an area-initiated group activation/completion sequence without assigning an unverified mission title. Source: `levels/campaign/13_maraxus_prison/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Shooting challenge target and its display model

- `0x210d` — **Shooting Challenge Target**: Creates visible target components 0x2149..0x214d according to configured style, and positions them around its own transform. It supports movement between cuboids or around an elliptical path. Damage handling at 0x004c7ad0 tracks six hit stages, shrinks the target components, advances the shared score objective through 0x004c83e8, and plays hit/completion sounds. Landstalker projectiles can complete all stages at once. This establishes a moving, damageable shooting-challenge target rather than ordinary platform geometry. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x2149` — **Shooting Challenge Target Model 2149**: The class updater is a verified no-op, but shooting target 0x210d explicitly creates class 0x2149 for configured style 1 through helpers 0x004c73f0/0x004c7518. The parent retains the resulting moby in its component array, updates its transform and scale and processes target hit stages for it. This establishes a parent-managed shooting target model; its specific visual subtype is not guessed. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Cuboid motion, idle triggers and enemy awareness

- `0x255c` — **Progress Linked Cuboid Mover**: Requests linked object interface 0x14, size 0x08, and uses its first callback as a progress fraction clamped between zero and one. It optionally smooths that value over configured seconds. Four configured output cuboids then receive positions interpolated between paired start and end cuboid centres. The class moves area/cuboid records, not ordinary moby geometry. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x2750` — **Kronos Area Force Idle Trigger**: Checks active player positions against configured area PVar+0x00 and latches each player entry separately. On first entry, calls Hero virtual method +0x38 (ZeroMovement) and +0x3c (InitBodyState) with state zero, identified as HERO_STATE_IDLE by prototype dltypes.txt. Players in HERO_STATE_VEHICLE (49) are excluded. This is a one-shot-per-entry forced idle trigger, not a damage or teleport volume. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.
- `0x2712` — **Kronos Enemy Alert Range Override**: Walks active mobys, skips class 0x268b and obtains BogeyVars using native helper 0x00578270. It writes 48.0 to BogeyVars+0x34 and +0x38, identified as alertRadius and alertZDiff by prototype dltypes.txt, and raises those mobys update distance to 128. This is a map-wide enemy alert-range override; its name does not imply a new enemy type. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Progression hints, area objectives and Vox deployment

- `0x26c8` — **DreadZone Station Progression Hint Manager**: Initializes a 2700-frame delay before running hint selector 0x00514d68. That selector evaluates six configured records against mission/challenge completion data and queues eligible help messages; randomized candidates use Help_QueueMessageDelay at 0x00570058. The direct Help_QueueMessage call at 0x0056fae8 matches the named retail multiplayer function. Startup helper 0x00515160 also queues progression-dependent messages. Exact spoken lines are not inferred from placeholder voice tags. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x20b7` — **Enter Area Objective**: Uses the native objective initialization and completion helpers. Its completion predicate 0x00487f78 tests configured area PVar+0x6c: when PVar+0x70 names a moby it tests that moby position, otherwise it tests the active player positions. A matching area test completes the objective and advances state from 1 to 2. Name preserves its generic enter-area role without guessing a mission-specific destination. Source: `levels/campaign/14_ghost_station/overlay.elf`.
- `0x26b2` — **DreadZone Station Vox Enemy Deployment Projectile**: Gleeman Vox class 0x2606 launches it through factory 0x004ea890 at attack call 0x004da620. Factory creates class 0x26b2 and stores a deployment payload class at PVar+0x68 and allocation pool at +0x6c. Updater follows an upward then downward arc to the configured landing height; on landing it invokes deployment helper 0x004eabb8 with the saved payload and position, stops its sound and deletes itself. The helper creates the payload enemy mobys, with a dedicated multi-spawn path for Tri-Spike Swarmer 0x2051. This is an enemy-deployment projectile, not an ordinary damage grenade. Source: `levels/campaign/15_control_level/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Health drain, platform triggers and Vox attacks

- `0x24b6` — **DreadZone Station Periodic Health Drain**: Maintains a countdown from configured interval PVar+0x00/+0x0c. Each expiration walks active players and subtracts either a fixed configured amount (PVar+0x04) from Hero hitPoints at +0x2e20, or a configured percentage (+0x08) of maximum health at +0x2f24. It also updates a corresponding warning display and starts its associated sound. This establishes periodic health drain, not an enemy attack or pickup. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x2140` — **DreadZone Station Conditional Platform Trigger**: Requires all configured links at PVar+0x30..+0x3c to pass their interface 0x14 completion callback, or accepts its explicit activation latch. Action helper 0x00498210 activates configured groups of class 0x20f0 platforms via 0x00497860, using configured movement selection PVar+0x40. It also triggers linked class 0x24ae barricades and can recursively activate another 0x2140. Optional reset clears linked completion state and permits reuse. This is a conditional platform/action trigger, not a new physical platform model. Source: `levels/campaign/15_control_level/overlay.elf`.
- `0x26b0` — **DreadZone Station Vox Steering Projectile**: Vox attack code calls factory 0x004e7b30 at 0x004dba44; factory creates class 0x26b0 with position, destination, damage and lifetime arguments. Updater steers its yaw/pitch toward the configured destination, advances its position, tracks prior positions for its visible trail and processes collision damage. Owner-chain tests explicitly exclude Vox class 0x2606. The role is a steering Vox projectile; an exact branded attack name is not asserted. Source: `levels/campaign/15_control_level/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Shared count-threshold trigger

- `0x250e` — **Count Threshold Trigger**: Initializes an integer target at PVar+0x00 (minimum one) and clears current count +0x04. Exposed callbacks 0x004c8fb0/0x004c8fd8 increment or decrement the enabled counter, clamping decrements at zero. Progress callback 0x004c9050 returns current count divided by target; completion callback 0x004c9078 returns current >= target. The class exposes the standard progress/completion interfaces and is shared across several planets. It is a count-threshold trigger, not a specific enemy or collectible. Source: `levels/campaign/15_control_level/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Remaining leads after the 143-to-112 pass

- `0x0d06`: Tempus updater `0x003c5068` continues beyond its first return through `0x003c5240`. It advances and wraps two floating-point values at offsets `0x30` and `0x34` in a selected 64-byte global record. Texture scrolling is a lead, but the global record type is not established. Do not identify it from the arithmetic alone.
- `0x2630`: Kronos updater `0x004d06d8` obtains four configured cuboid pairs, draws a field and submits directional damage/momentum events for nearby players. The exact field identity still needs its draw callback and placement checked.
- `0x2119`: Shaar draw callback `0x004c8e10` builds a 17-segment cylindrical strip, six units tall, with radius from PVar+`0x00`. Its gameplay purpose is not established.
- `0x26b1`: Vox-area class has a substantial updater, but no immediate class-ID factory call was found in the Station Interior overlay. A parent or data-driven creation path still needs tracing.
- `0x2551`: Tempus updater reacts to damage, pulses color and creates a destruction effect; the exact object identity needs its model and placement checked.

The audited unresolved count is 112. Reaching below 100 requires at least 13 further supported identifications. Ghidra HTTP program listing works, but decompilation currently fails with `SleighLanguageDescription`; the above pass used native overlay disassembly and prototype type definitions.

### Reaper projectiles and shared breakable props

- `0x2081` — **Breakable Prop Control**: Initialization 0x003e73f0 reads the visual class from PVar+0x1b4, defaults it to barricade 0x2073, switches the moby model and initializes TargetVars health from the configured maximum. Its updater handles collision damage, hit feedback and optional parent-dependent collision; at zero health it creates a destruction effect, emits debris and deletes the object. Other supported visuals include circular barricade 0x2639 and battle-bot prison-cell base 0x20de. This is the shared breakable-prop control class, not a unique barricade mesh. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x267f` — **Reaper Spike Projectile**: Reaper class 0x2570 attack helper calls factory 0x00490cd8 at 0x00489bcc, passing itself, the muzzle position, shot direction and attack damage. The factory explicitly creates 0x267f and stores the Reaper as parent. Its updater moves and collision-tests the shot. The exported model is the pointed spike already recorded by the visual audit. Both native ownership and the spike model support this name. Source: `levels/campaign/13_maraxus_prison/overlay.elf`.
- `0x268a` — **Reaper Splitting Blob Projectile**: Reaper class 0x2570 calls factory 0x004918a8 at 0x00489f08, which creates 0x268a, assigns the Reaper parent and stores velocity, size and damage. Updater applies gravity, detects impacts and calls split helper 0x004919c8. That helper creates two or three randomized smaller 0x268a shots through the same factory at 0x00491bec while incrementing their split generation. The green blob mesh and native recursive splitting establish a Reaper splitting-blob projectile; no unsupported elemental damage name is assigned. Source: `levels/campaign/13_maraxus_prison/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Cooperative separation rule and conditional radar markers

- `0x247b` — **Cooperative Player Separation Limit**: The updater deletes itself outside Cooperative context. It reads both active players, checks configured inclusion/exclusion areas and compares their horizontal separation with PVar+0x00 (optionally doubled by the active-player conditions). Excess separation starts the configured countdown at +0x18, displays warning geometry and plays a warning sound. When the countdown expires, native code kills or destroys the affected player/vehicle through the health/damage path. Returning within range clears warning flags and resets the timer. This is the Cooperative stay-together/separation-limit rule, not a generic help-message trigger. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x247a` — **Conditional Radar Marker**: Waits for configured condition/trigger settings, then positions itself at a linked moby, the centroid of a moby group, or configured XY coordinates. It registers the configured icon (default 17) through wrapper 0x00566530 -> 0x00594ff8 -> 0x005a8e20. The final helper writes the native 0x1c-byte HudRadar_Blip_s records: type +0x00, team +0x04, XY +0x08/+0x0c, rotation +0x10, moby pointer +0x14 and lifetime +0x18, matching prototype dltypes.txt. Separate conditions stop the marker. This proves a conditional radar marker rather than the misleading destructor FID label on its wrapper. Source: `levels/campaign/10_torval_ruins/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Conditional help and Landstalker combat AI

- `0x2437` — **Conditional Help Message Trigger**: Updater evaluates area and configured game conditions, selects a text/speech pair through 0x00481b58, and dispatches it through 0x00481ff0. Dispatch mode zero calls Help_QueueMessage at 0x0052e258; the other modes use the related native help-message paths. It tracks accepted messages, configured repeat count and cooldown, and can activate a linked moby on completion. This identifies the conditional message trigger without assigning unverified dialogue contents. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x20ec` — **Landstalker AI Control**: Initializer 0x004b6fd8 resolves a configured vehicle and requests its 0x48-byte SpiderTankMainInterface. The updater binds itself as controller via interface+0x28 (SetControllerMoby). Setup 0x004b7068 disables respawn through +0x30, configures BogeyVars target acquisition, alert areas and combat damage, and initializes vehicle health. Combat states select targets, supply movement and aim, query charged mortars through +0x2c, and reset the mortar weapon through +0x34. These offsets match the prototype SpiderTank interface and distinguish this combat AI from the separate Landstalker path-control class. Source: `levels/campaign/10_torval_ruins/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Damage boundaries and objective interactions

- `0x2630` — **Kronos Damage Boundary**: The updater resolves up to four configured cuboid pairs through 0x004d09c8, relative to an origin cuboid initialized at 0x004d11c8. Helper 0x004d07d0 projects each player onto the resulting boundary direction and applies a native damage packet with damage 5 and knockback when the player is on its positive side. Draw callback 0x004d0ae8 renders the same configured boundaries. This establishes a damaging level boundary, without guessing a specific visual effect or door identity. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.
- `0x26eb` — **Triggered Objective Marker**: Initialization enables native collision/interaction settings and enters state 1. While active, updater registers radar icon 17 through 0x00566530. Receiving trigger bit 0x04 disables the active collision behavior and enters state 2. Completion callback 0x004dbef8 returns true exactly in state 2, and progress callback returns 0 or 1. Catacrom enemy-wave pylon 0x2402 also checks this class completion interface. This is a trigger-completed objective marker rather than an unidentified mesh. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x272f` — **Plant Bomb Interaction**: For a player within five horizontal units, updater requests native interaction 16 with English text tag 0x3500, which decodes to the Triangle glyph followed by Plant Bomb. When that interaction owns focus and its input bit is pressed, state 1 starts a 300-frame countdown; expiration sets trigger bit 0x04 on its parent. Factory 0x004dced8 creates class 0x272f, copies its parent transform and stores the parent pointer. The child deletes itself when the parent is destroyed, and its draw callback changes appearance during the countdown. Native text identifies the bomb-planting interaction directly. Source: `levels/campaign/10_torval_ruins/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Station speed, weighted-count and damage-cloud roles

- `0x2725` — **DreadZone Station Player Speed Control**: Native updater finds the elimination objective 0x20ed and optionally derives a speed multiplier from its progress. In active state it iterates Hero records and writes the multiplier to Hero+0x2fc0, identified as movementSpeedModifier in both prototype dltypes.txt and librac4 player.h. It also manages movement-related effects. Deactivation explicitly restores movementSpeedModifier to 1 for every player. Initial settings clamp the configured multiplier to 0.15 through 2. This is player movement-speed control, not an enemy-speed or animation-speed assumption. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x2740` — **DreadZone Station Weighted Moby Count Condition**: The per-frame updater is empty; behavior is exposed through its native condition/progress interface. Progress callback 0x004ca158 visits up to four configured class-0x2037 records and sums their tracked mobys via 0x004ca338. Weight lookup 0x004ca280 uses an optional fourteen-entry class table and eight configured class overrides, defaulting to weight 1. The total is divided by configured PVar+0x60 and clamped to 0 through 1; completion callback 0x004ca240 succeeds at 1. The name describes the verified weighted moby-count condition without assuming whether the tracked list represents living or eliminated targets. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x2707` — **DreadZone Station Damage Cloud Effect**: Updater applies DamageSphereAtPos at 0x00592d18 around its position, with radius 0.75 and damage from PVar+0x04. That helper is matched against the named multiplayer implementation. The effect emits randomized particles around the same position, maintains its positional sound, and deletes itself after frame 360 while releasing the sound handle. This proves a temporary particle-cloud area-damage effect. No unsupported weapon, elemental or mission-specific identity is assigned. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Current identification status - 2026-11-28

The latest pass identifies 13 additional classes, reducing the unresolved audit entries from 112 to 99. The earlier 143-to-112 section is historical; resolved leads in that section are superseded by the evidence above. Across both passes, 44 previously unresolved classes now have evidence-backed names.

Both library enums contain the same 675 unique class IDs, with no aliases or duplicate identifiers. The checklist retains 674 classes; all numeric IDs, 53,201 placed instances and synchronization implementation statuses are unchanged. Enum, checklist, location and audit consistency checks passed, as did the NTSC-U EE syntax check for the headers and affected consumers. These are naming/identification changes, not new object synchronization implementations.

Remaining leads include Torval actor 0x209a, scrolling-record controller 0x0d06, Tempus destructible 0x2551, Shaar cylinder effect 0x2119 and Vox-area effect 0x26b1. Their exact identities remain unresolved rather than inferred from appearance alone.

### Orxon hacking conditions and vehicle selection

- `0x2438` — **Orxon Hacker Ray Group Condition**: The empty updater is accompanied by condition/progress callbacks 0x004b81b8 and 0x004b82c0. Up to four configured groups are evaluated by 0x00670e70, which obtains interface 0x0c of size 0x28 and calls offset 0x0c, IsTargetFullyActivated in the prototype Gadget_HackerRayTargetInterface_t. It returns activated and total target counts; the condition combines their completion ratios using configured minimum/maximum behavior and succeeds at full completion. This identifies a Hacker Ray group condition, not a health condition. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.
- `0x211b` — **Orxon Occupied Landstalker Selector**: Walks its configured vehicle group and finds the Landstalker whose VehicleBase has a driver (vehicle PVar+0x2e0, VehicleBase+0x2b8). It disables the other group vehicles, using SpiderTankMainInterface+0x44 to remove their legs where configured, and writes the occupied vehicle index into PVar+0x00 of every linked object in its second group. It then deletes this one-shot selector. The 0x48-byte vehicle interface and driver test establish occupied-Landstalker selection and linking. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Player AI, Tremor attack and Stygia weather effects

- `0x20d2` — **Player AI Control**: Native updater keeps a Hero pointer at PVar+0xe0 and a synthetic pad record at +0xe4. It cycles owned weapons via helper 0x0042e398; helper 0x0042e438 selects a nearby player and computes stick axes toward that player. Helper 0x0042e888 centers the synthetic sticks, initializes pad fields and invokes the movement/combat input helpers. The moby copies its Hero body position, rotation and basis each frame. These native Hero/pad operations establish a player AI controller rather than a separate enemy body. Source: `levels/multiplayer/44_sarathos_swamp/overlay.elf`.
- `0x2605` — **Tremor Ground Wave Projectile**: Tremor class 0x24d3 calls factory 0x004d6630 from attack helper at 0x004d4e38. The factory explicitly creates 0x2605, stores the Tremor parent and damage, and starts its positional attack sound. Updater moves along its basis, applies a radius-0.7 damage sphere, raycasts vertically every fourth frame to follow the ground and deletes the projectile when ground is absent or its 180-frame lifetime expires. Ownership and ground-following behavior establish the Tremor ground-wave attack. Source: `levels/campaign/15_control_level/overlay.elf`.
- `0x26ee` — **Stygia Falling Debris Effect**: Environment Weather Manager 0x2022 requests class 0x26ee spawn interface at 0x0046cbbc only when level is 11 (Stygia). Factory 0x00496910 creates the effect in a randomized configured world region. Its updater advances a falling trajectory through height/fade stages, collision-tests its path, emits impact debris/particles through 0x004966f8, and manages a positional sound. The effect is weather-spawned falling debris; no unverified meteor mineral or weapon identity is assigned. Source: `levels/multiplayer/44_sarathos_swamp/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Sequential triggers, rail wreckage and scripted relocation

- `0x23fe` — **Maraxus Sequential Trigger Router**: The class exposes interface 0x13 of size 0x0c through 0x004be490. Its callback table at 0x00221fe0 references 0x004be4c8. That callback uses the invocation counter in moby+0x67 to select configured linked targets at PVar+0x00/+0x04/+0x08, additionally signals +0x0c during the third stage, sets their trigger bit 0x04 and increments the counter. The updater resets the sequence counter and disables normal drawing/collision flags. This establishes a sequential trigger-routing helper rather than a visible prop. Source: `levels/campaign/13_maraxus_prison/overlay.elf`.
- `0x2668` — **DreadZone Station Rail Assembly Wreckage**: The destruction path for class 0x2666 (rectangular rail assembly) passes 0x2668 to native replacement-model helper 0x0056f578 at 0x003f8f24. That helper creates the replacement class and copies the original position, rotation, scale and model-related data before the original assembly is deleted. The exported model consists of the separated broken pieces, and its own updater is empty. Native replacement ownership confirms rail-assembly wreckage. Source: `levels/campaign/15_control_level/overlay.elf`.
- `0x20ac` — **Orxon Scripted Player Relocation Control**: Waits on a linked progress interface and associated group state, starts the configured transition effect, then iterates active players. It resolves a chain of up to three linked destination objects, chooses an available side around a destination, probes ground height at 0x00546110, and calls native Warp at 0x00636710 with the resulting position. Helpers 0x004cc9f8 and 0x004ccab0 manage the transition location, delay and repeated effects before triggering the linked completion object. The name describes verified scripted relocation without inventing a vehicle or challenge identity. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Grind-rail objects and controls

- `0x2678` — **Ghost Station Retractable Grind Rail**: The exported model is a straight grind rail. Initialization resolves its configured 0x20-byte GrindPath record from PVar+0x90 and writes inactive at record+0x18, matching prototype GrindPath. Activate/deactivate callbacks 0x003e9dd8/0x003e9d90 switch the same inactive flag and select movement states. The updater smoothly retracts or extends the rail along its local basis using a clamped progress/acceleration pair at PVar+0x98/+0x9c. Native grind-path toggling and the rail mesh establish a retractable grind rail. Source: `levels/campaign/14_ghost_station/overlay.elf`.
- `0x275d` — **Shaar Grind Rail Disable Control**: While in its initial state, the updater walks four configured grind-path indices at PVar+0x00 through +0x0c, skips -1 entries, indexes the native records at stride 0x20 and sets +0x18 to 1. Prototype GrindPath identifies that exact field as inactive. This is a simple controller disabling the selected grind rails, not a visible mesh or a generic light control. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Grind-path morphing and conditional crank control

- `0x2617` — **Ghost Station Grind Path Morph Control**: Helper 0x00492a40 resolves up to four native 0x20-byte GrindPath records, then linearly interpolates every path point between two configured source paths, recalculating point segment lengths. Helper 0x00492870 finds Heroes in grind states 39/42 on the affected path and updates their path-following positions. Progress is obtained from one configured interface or the average of a group via 0x00492c50. This changes the actual grind-path geometry, rather than moving arbitrary mobys. Source: `levels/campaign/14_ghost_station/overlay.elf`.
- `0x2771` — **Kronos Conditional Node Crank Control**: The updater resolves four configured NodeBase mobys and follows NodeBase PVar+0x0c to their bolt cranks, matching prototype update8309. After initialization it clears crank PVar+0x58, then writes a short duration of 10 when the corresponding configured condition object passes helper 0x004dbbb0. That helper checks the configured areas against active Heroes and bots. The established role is conditional control of node cranks; the exact internal name of the crank duration field remains unclaimed. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Lighthouse beam and conditional trigger sequence

- `0x2701` — **Valix Lighthouse Beam Effect**: This single placed effect is centered at the lighthouse, directly below controller 0x2770. The latter stores its moby index 713 in PVar+0x00 and removes it during the scripted lighthouse sequence. Its updater constructs a long tapered four-corner beam (near width 10, far width 510), updates rotation from the configured controller and toggles drawing with triggers. Draw callback 0x004075f0 renders the textured beam three times at different rotations. Placement, the explicit lighthouse-controller reference and beam geometry establish the lighthouse beam effect. Source: `levels/campaign/27_valix_lighthouse_splitscreen/overlay.elf`.
- `0x2079` — **Orxon Conditional Trigger Sequence**: The updater waits on either of two configured group conditions (PVar+0x08/+0x0c), selects one of two sequence paths based on the optional third condition, consumes the input conditions and advances through three timed substates. The first stage invokes interface 0x13 trigger callbacks on the two configured target mobys at PVar+0x00/+0x04; later stages invoke the configured cuboid particle helper and fade its animation progress before finishing. This is a conditional timed trigger sequence, not an enemy. No specific mission title is assigned. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Training hologram and Maraxus energy mechanisms

- `0x2129` — **DreadZone Station Training Hologram**: All placed instances occur in Station mission 0, the tutorial. The humanoid training-target mesh is rendered with animated translucent opacity and a second same-class shell, whose transform and animation follow the target. Helper 0x00456e48 explicitly checks whether a Hero targets this moby and faces it; the updater reports that targeting state. Damage processing requests the death state, fades both layers and deletes them. This establishes a tutorial training hologram, without assigning an unsupported named enemy species. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x2141` — **Maraxus Hacker Ray Group Mover**: On entry the updater turns off every Hacker Ray target in the configured group via interface 0x0c callback +0x04. It waits for the configured trigger group, then interpolates the position of a second moby group between two cuboid centers over a configured duration. On completion it triggers that group and a linked target, turns the Hacker Ray targets back on through callback +0x08, and transitions collision/drawing states. Native group movement and Hacker Ray gating establish the role; no specific platform model is assumed. Source: `levels/campaign/13_maraxus_prison/overlay.elf`.
- `0x20a0` — **Maraxus Timed Energy Barrier**: Initialization takes position, orientation and bounds from a configured cuboid. The state machine switches its collision pointer between null and the model collision data, plays enable/disable sounds and ramps an energy-effect opacity in and out. Draw helper 0x00458878 renders the cuboid face as two counter-scrolling textured layers. A configured timer and group conditions control when the barrier turns off. The combined collision gating and animated energy surface identify a timed energy barrier, rather than a generic invisible controller. Source: `levels/campaign/13_maraxus_prison/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Grind-rail segment manager and attached particle emitter

- `0x1be5` — **Grind Rail Segment Manager**: Initialization 0x003cdb18 resolves a configured 0x20-byte GrindPath record, or finds it by matching its first point to the moby position. Helper 0x003cd5c0 creates one 0x1a7b bot grind-cable helper per path segment and sets each helper position, orientation and length from consecutive path points. Helper 0x003ce380 recalculates segment lengths and updates those helpers when the path changes. Deactivation helper 0x003cda90 deletes the helpers. The updater also manages GrindPath.inactive and trigger-gated active states. Placement spans Ghost Station and DreadZone Station, so no planet prefix is used. Source: `levels/campaign/14_ghost_station/overlay.elf`.
- `0x1bc6` — **Joint Attached Particle Emitter**: The updater follows its parent moby joint 0 through GetMobyJointWorld, placing itself at that joint before emitting particles. It continuously produces particle type 44 with two different textures/colors and randomized size/offset, followed by two type-111 directed particles from randomized nearby points. It has no placed map instances, no enemy AI, no damage application and no gameplay-condition state machine in this updater. The established role is a joint-attached particle emitter; the specific weapon/enemy effect or fire/smoke interpretation is deliberately not claimed. Source: `levels/campaign/10_torval_ruins/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Influence map, moving props and planet mechanisms

- `0x2036` — **AI Influence Map Manager**: The updater initializes native helper 0x00532510 and then calls 0x00532470 each frame. Initialization constructs a 4096-entry hash table and 2048 0x30-byte sectors, with 0x0801 as the free-list sentinel. Sector offsets +0x24 timeLastUpdatedBitmask, +0x26 bucketLink, +0x28 chainLink, +0x2a flags and +0x2e lastAccessorHash exactly match prototype IM_Sector in influence.h/dltypes.txt. The prototype declares IM_SectorHash[4096], IM_SectorSpace[2048], IM_Initialize and IM_CleanHashes. The periodic helper removes stale sectors after 180 frames. This is the AI influence-map manager, not a visible object. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x1768` — **Path Following Destructible Prop Control**: Initialization resolves a configured path from PVar+0x0e8 and either creates the configured model oClass at +0x114 or binds an existing model by index +0x118, storing the model at +0x11c. Helper 0x003c68b8 advances along the path using point index/progress at +0x0e0/+0x0e4; the updater copies its transform to the bound model. It checks that model for damage, hides its collision/drawing, produces an explosion and flaming fragments, and optionally restores it after a 240-frame delay. This is a reusable path-following destructible-prop controller; individual model types vary. Source: `levels/campaign/11_tempus_station/overlay.elf`.
- `0x2084` — **Orxon Tethered Balloon**: The extracted model is a hovering disc-shaped balloon. Initialization builds three tether chains and eight attached decorative models. While anchored, helper 0x004d0fa8 polls the linked anchor progress through interface 0x14 and releases tether segments in thirds; after release the updater accelerates upward, fades the balloon and attached pieces, then deletes them. It is placed only in Orxon mission slot 6 in single-player and co-op. Its native tether construction/release and ascent establish a tethered balloon, independent of the exact challenge title. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.
- `0x2770` — **Valix Lighthouse Activation Sequence**: This single placed controller sits at the lighthouse and stores beam 0x2701 (instance 713) plus the two 0x269f beam reflectors (instances 681/682). Its state machine reacts to a linked condition, removes the initial beam, interpolates the configured reflector/beam position and angle through multiple timed stages, plays the native sequence sounds and queues a draw callback. Initialization chooses different sequence states according to the current mission slot. The linked lighthouse beam, reflector identities, central placement and timed transform sequence establish a lighthouse activation sequence; no specific cinematic title is assumed. Source: `levels/campaign/27_valix_lighthouse_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Forcefields, spawning, destructible fixtures and grenades

- `0x2108` — **Cuboid Forcefield Control**: Initializer 0x004a73e8 creates model 0x24f3, copies the configured 0x80-byte cuboid transform into it and scales its plane to the cuboid axes. States enable/disable its collision through Moby.collData, play activation sounds and fade the field in 0.05 steps. Draw callback 0x004a7630 renders two scrolling textured quads from that plane. GetInterface 0x004a7010 exposes the 12-byte obstruction interface (0x13) and 8-byte progress interface (0x14). This establishes a cuboid-sized forcefield controller. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x24f3` — **Forcefield Plane Model**: Class 0x2108 initializer 0x004a73e8 creates exactly 0x24f3 at 0x004a7404, binds it at PVar+0x04, copies the configured cuboid transform and sizes its plane axes. The controller toggles this model collision and draws the animated forcefield over it. Its extracted model is a flat panel. This identifies a forcefield plane model, without attributing the controller update function to the model. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x2115` — **Area Group External Spawner**: The updater chooses sequential/random cuboids from configured area PVar+0x00 and passes their position/orientation to native group spawning helper 0x0052da08. That helper finds a free wave spawn reference, creates its actor, marks the wave spawn bit and calls the actor externally-spawned interface (0x0d). Its arguments and offsets match prototype GCI_SpawnNextGroupMoby. GetInterface 0x004a79a0 exposes a 16-byte 0x0b interface, matching Group_External_Spawner_Interface_t. Activation callback 0x004a7d58 binds the group/wave and starts the timed spawning state. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x2113` — **Orxon Breakable Metal Panel**: Textured extracted mesh is a reinforced rectangular metal panel with three ribs. The registered updater checks native collision damage; on damage it builds fragment velocity, retrieves bangle data, emits native destruction chunks/particles and sound, then deletes the moby. It has 36 placed instances in Orxon mission slots 3 and 4. The name describes its visible panel geometry and verified breakable behavior, without assuming a mission-objective role. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.
- `0x2532` — **Catacrom Breakable Twin Light Fixture**: Textured model has a bent support and two rounded luminous bulbs. The updater accepts native collision damage, transforms two local offsets at plus/minus 6 times scale and -23 times scale into world positions, produces debris/particles at both lamp ends, emits destruction chunks and sound, and deletes the fixture. Placements are confined to Catacrom. This replaces the earlier pipe-shaped visual lead with the complete rendered light fixture and its two-end break effect. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x26b6` — **DreadZone Station Breakable Light Fixture**: The textured model consists of a curved vertical housing with bright inset lamp faces and two detached rounded light pieces in its bangle geometry. The updater checks collision damage, constructs fragment motion from the fixture transform, calls native destruction-fragment/particle helpers, plays its break sound and deletes the moby. Twenty-four placements are confined to Station Interior. Geometry identifies a light fixture; no unsupported pipe or weapon role is assigned. Source: `levels/campaign/35_control_level_splitscreen/overlay.elf`.
- `0x2551` — **Stygia Forcefield Power Unit**: Placed only in Stygia mission slot 1. Its machine model pulses and plays a looping sound. Target HP defaults to 50. Damage helper 0x00492768 accepts damage only when helper 0x00492888 recognizes a Landstalker shot (0x2052) or a shot parented to Landstalker 0x2038; depletion triggers an explosion and deletion. This matches the Landstalker-only power units on either side of the mission forcefields described in the game script (https://ratchetandclank.fandom.com/wiki/Deadlocked_script). Use the functional power-unit name rather than assuming every machine is the central jamming device. Source: `levels/campaign/11_tempus_station/overlay.elf`.
- `0x209a` — **Torval Enemy Drone**: Textured mesh is a hovering mechanical drone with a blue front sensor and three broad outer panels. The updater uses BogeyVars and native movement/target acquisition, handles pursuit/attack states, shares targets with other 0x209a actors, and processes TargetVars damage at PVar+0x200 through helper 0x004d4560. That helper detects HP loss and triggers a hit reaction. Placements occur only in Torval mission slot 5, in both campaign modes. Drone enemy role is established; no unsupported official species name is assumed. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x0e64` — **Kronos Cluster Grenade**: Extracted model is a dark spherical grenade with yellow projecting studs. Updater integrates velocity, applies native projectile gravity/collision, handles bounce/rolling states and a fuse. Detonation helper 0x004d1a70 produces explosion FX and loops a configured submunition count, calling factory 0x004d1e30 for class 0x0ece while preserving the parent owner. This establishes a cluster grenade rather than merely naming a shared spherical model. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.
- `0x0ece` — **Kronos Shellshock Grenade**: Factory 0x004d1e30 creates 0x0ece with position, velocity, randomized rotation and a fuse. Shellshock class 0x20b5 calls that factory at 0x004d8744 and 0x004d8900; cluster grenade 0x0e64 also creates it as a submunition at 0x004d1db8. Its updater integrates projectile motion/gravity, checks collision, adjusts model scale and produces hit/explosion effects. Naming records its confirmed Shellshock attack use while noting the additional cluster-submunition path. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Camera effector, damage effects and glass panel

- `0x26be` — **Camera Following Navigation Effector**: Initialization enables SubVars, places EffectorVars at PVar+0x50, sets strength 16 and type flags 0x28, and stores that block at SubVars+0x28. Each update follows camera-zero position 0x0022ce00, then adjusts height to the nearest of C4_Master.pBot[4] (offset 0x1d0), falling back to the first Hero ground-height field+1. Camera-array usage of the same global is confirmed in native draw helper 0x003d10a8, which indexes it by 0x470-byte camera stride. Prototype EffectorVars and C4_Master layouts confirm this is a camera-following navigation effector; the precise meaning of individual type bits remains unassigned. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x24e8` — **Leviathan Tail Projectile**: Leviathan tail class 0x20c4 updater 0x003edc28 calls factory 0x004028d8 at 0x003f04ac. The factory explicitly creates 0x24e8 at 0x00402904, stores its owner at Moby+0xb8 and writes velocity/damage into its 0x20-byte PVars. The updater integrates that velocity, constructs owner-attributed collision damage, performs line collision, recognizes Holoshield classes and produces an impact particle burst. This establishes a Leviathan tail attack projectile; its exact elemental/weapon name is not assumed. Source: `levels/campaign/24_sarathos_swamp_splitscreen/overlay.elf`.
- `0x1d26` — **Expanding Damage Ring**: State 0 saves the origin; active state 3 advances two ring radii using configured speed/60 at PVar+0x24 and expires beyond maximum radius+0x28. It queues draw callback 0x0043f650 and constructs a native CollDamIn with configured damage, falling back to parent TargetVars. Two loops step around the circumference in approximately pi/6 increments and apply owner-attributed collision damage along the moving ring edges. The draw callback constructs circular geometry in the parent transform. Functional expanding damage-ring role is established; an exact enemy/weapon owner is deliberately not assigned. Source: `levels/campaign/13_maraxus_prison/overlay.elf`.
- `0x255b` — **Ghost Station Breakable Glass Panel**: The extracted model is a thin blue translucent rectangular pane. Its updater checks native collision damage, derives fragment speed from the impact, emits the pane bangle fragments and particles, plays a break sound, updates its linked destruction/trigger state and deletes the moby. All extracted occurrences are on Ghost Station. This identifies a breakable glass panel without assigning an unsupported mission-specific name. Source: `levels/campaign/34_ghost_station_splitscreen/overlay.elf`.
- `0x26b3` — **Catacrom Multi Point Light Streak Effect**: Updater initializes the position/size/color arrays in its small PVar block, then delegates to shared renderer 0x003d65c8. That helper emits one light particle per configured point, queues callback 0x003d66b8, advances a wrapping texture offset and draws a textured streak per point through 0x0050ead0 using independent width/height and colors. The latter builds camera-facing geometry aligned with the moby axis. Initial point count is zero until configured, so this is an effect helper rather than a visible flat prop or an enemy. Exact originating attack/mission remains unspecified. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x0eae` — **Timed Screen Flash and Billboard Effect**: Updater decrements a lifetime timer and secondary effect timer, queues draw callback 0x003d0f18, and deletes when the lifetime expires. The callback optionally draws a full-screen neutral flash through native 0x004fe470, and independently renders a world-position billboard with texture 0x3b, interpolating its size during the beginning/end of the lifetime. Shared billboard helper 0x003d10a8 constructs camera-facing textured geometry from that position and the current camera matrix. This establishes a timed screen-flash/billboard effect; no wall geometry or particular explosion source is inferred. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Enemy projectile owners, Pincer Rays, texture matrices and doors

- `0x24cd` — **Executioner Projectile**: Executioner 0x20a1 calls factory 0x00416640 at 0x004033b4. The factory creates exactly 0x24cd at 0x0041666c, stores the Executioner owner and initializes velocity, damage and a 180-frame lifetime. Updater integrates velocity, draws the trail, builds owner-attributed CollDamIn and line-tests the path; its impact path handles shield reflection and explosions. This establishes an Executioner attack projectile without inventing an elemental subtype. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x2562` — **B6 Grenade Detonation Effect**: B6 grenade model 0x2561 updater 0x0041af90 calls factory 0x0041b170 at 0x0041b130. That factory creates 0x2562 at 0x0041b1bc and passes the blast position, owner and damage parameters. Active initialization emits explosion/debris helpers, constructs area damage and player reactions; subsequent states animate the effect and expire it. This identifies the B6 grenade detonation helper, distinct from the grenade model and other B6 effect classes. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x24b7` — **Pincer Ray Group Control**: Initializer 0x003fede0 creates a configured number of actors through 0x003f8098, storing a linked list at PVar+0x244. That factory obtains Pincer Ray 0x242c or variant 0x2473 and binds controller/list pointers in each actor at PVar+0x2a0/+0x2a4. Controller states select linked targets, update a shared travel/attack position and activate/deactivate the actors; cleanup 0x003feec0 walks the same list and returns them. This is a group controller for Pincer Rays, not another visible enemy model. Source: `levels/campaign/27_valix_lighthouse_splitscreen/overlay.elf`.
- `0x0ea5` — **Reactor Energy Projectile**: Reactor boss 0x20be updater 0x004e0558 calls factory 0x004dedc0 at 0x004e1cd8. Factory explicitly creates 0x0ea5 and stores owner/velocity/damage. Updater advances the shot, constructs CollDamIn, line-tests against targets and shield classes, and transitions to impact/expiry with a 240-frame upper lifetime. The extracted mesh is a pointed energy-shot shape; exact attack branding is unassigned. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x1c6b` — **Reactor Damage Cloud Projectile**: Reactor boss 0x20be calls factory 0x004e0060 at 0x004e26c4; that factory creates 0x1c6b at 0x004e0090 and stores the boss owner, velocity and damage. Updater moves the projectile, creates native damage-cloud class 0x2707 along its path every four frames, and produces an impact explosion before deletion. It expires after 300 frames. Name records both the confirmed Reactor source and cloud-emitting projectile role. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x0d06` — **Tie Texture Matrix Scroll Control**: PVar+0 selects one of four 0x40-byte matrices; rates at +4/+8 advance translation X/Y (+0x30/+0x34) by rate/60 with unit wrapping. Matrix pointer is 0x0021ff70, also accessed at gp-23055. Native MP initializer 0x00592a10 sets exactly four identity matrices there; render paths 0x00594390/0x00594688 select and upload them. Prototype tiefunc.h declares TieTextureMatrices and _TieTextureMatrices[4], while draw.h/draw.cpp declare SetupUVMatrix. These matching counts, matrix layout, renderer use and UV translation establish texture scrolling rather than movement of geometry or lights. Source: `levels/campaign/11_tempus_station/overlay.elf`.
- `0x2461` — **Sarathos Paired Door Control**: Configured MobyInstance indices at PVar+0/+4 are resolved with 0x100 stride; mission-2 instance 486 links instances 472/473, both hinged-door panel model 0x2426 with opposing rotations. Initializer saves their transforms, attaches native manipulators through 0x0053a288 and creates hidden 0x24f3 collision planes. Open/close states interpolate a progress factor at +0x90, while helper 0x00486860 moves the two panel/manipulator transforms and their collision planes together. Native interface callbacks toggle open/closed state and moving states play the door sound (class 0x2426). This identifies paired door control rather than a bridge or tie animation. Source: `levels/campaign/24_sarathos_swamp_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Native destruction models and Shield Link collision

- `0x20e5` — **Orxon Support Post Debris Model**: The cylindrical support-post class 0x2118 destruction path explicitly supplies 0x20e5 to native chunk factory 0x004ee518 at 0x004b7fb8, with bangle indices, fragment velocity/rotation and 240-frame lifetime. The extracted mesh is a circular segmented metal fragment; its own registered updater 0x004b6658 is empty because the chunk system supplies fragment motion. This identifies support-post destruction debris, without borrowing the adjacent panel updater. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.
- `0x273b` — **Sarathos Ruptured Land Bubble Model**: Land bubble organism 0x2664 destruction routine invokes 0x00551618 with replacement class 0x273b at 0x00405228, then deletes the original. The extracted 0x273b mesh is a flattened ruptured surface and shares the organism texture. The helper creates the remaining stump/replacement model at the destroyed parent transform. This establishes the ruptured land-bubble remains, not an unrelated terrain patch. Source: `levels/campaign/24_sarathos_swamp_splitscreen/overlay.elf`.
- `0x2748` — **Shield Link Collision Shell**: Shield Link 0x260a creates class 0x2748 at 0x0046af80, stores it as pColl at PVar+0x1c and updates its position, scale and collision. Prototype update/moby9738.cpp explicitly names update9738.pColl and pShieldColl; M9738_SetShieldColl verifies oClass==0x2748 and toggles pColl->collData between the class collision and NULL. Its own updater deletes it when the owning Shield Link disappears. This is the Shield Link collision shell. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x1c32` — **Glass Shard Model**: Shared fragment routine 0x005513c0 creates 0x1c32 through CS_SpawnChunk 0x004ed598 at 0x00551540, then assigns a chunk update callback, randomized scale/rotation and colors. Its register arguments match prototype MB_BlowGlassChunks: parent, spawn position/radius, chunk count, isCorn, average velocity, random speed, min/max scale, rgba, optional rotation and lifetime. Decorative light 0x241b invokes it with 24 chunks at 0x003fbf90. The extracted model is a flat shard. This establishes glass debris rather than a solid gray box. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Enemy control, native projectiles and path-based effects

- `0x2090` — **Enemy Actor AI Control**: Native binding function 0x00441fb0 obtains interface 3 from a linked actor and stores that actor, its descriptor and interface at PVar+0x170/+0x174/+0x178. It calls MB_MoveSystemInit and MB_SetAnimCache, configures TargetVars health and actor animations, and classifies the bound actor as mClass 5. Main updater 0x00441820 drives the action/movement state machine and transfers movement into the bound actor MoveVars; helper 0x00442600 copies the control transform to that actor. Wrench PVars also identify SubVars and BogeyVars. This establishes an enemy actor AI control object rather than another visible enemy model; no particular enemy species is implied. Source: `levels/campaign/10_torval_ruins/overlay.elf`.
- `0x2119` — **Shaar Textured Cylinder Effect**: Updater 0x004c8dc0 queues draw callback 0x004c8e10. The callback generates a closed cylinder from 17 paired bottom/top vertices, using the radius at PVar+0x00, a six-unit height, wrapped seam UVs and texture 22, then emits the 34 vertices. Mission 7 contains a placed instance with the radius configured. This identifies the rendered cylinder effect; its gameplay purpose is not established, so it is not called a teleporter, objective or weapon. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x1898` — **Radial Damage Arc Effect**: Updater 0x003d51a8 maintains a finite-lived effect at a center point and queries nearby targets through 0x004f4468. It filters enemy-class targets, builds short rendered arcs toward target positions through 0x003d5a20, constructs CollDamIn with mask 0x8800 at 0x003d5428 and applies it to each selected target at 0x003d5478. Additional traces generate nearby surface arcs; expiry clears the arc records and deletes the effect. This proves a radial damaging arc effect, without assigning an unverified weapon, elemental type or attraction mechanic. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x1af1` — **Eviscerator Joint Attack Effect**: Eviscerator class 0x24ba explicitly creates 0x1af1 at 0x00505d4c with 0xd80 bytes of PVars. The creation path obtains joint 9 world position, stores the boss as owner and at PVar+0xd78, and initializes effect endpoints and particle records. Updater 0x00502fd8 follows the owner/joint through its attack states and helper 0x00502b80 draws the particle effect. This establishes an Eviscerator joint-attached attack effect; whether its intended name is a whip, beam or another attack remains unverified. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.
- `0x1212` — **Destructible Pulsing Ring**: The extracted mesh is a segmented circular ring. Updater 0x0047d808 initializes its transform and random phase, then pulses its vertex/moby color with a 60-frame sine and adjusts its visible alpha by camera facing. Its destruction-trigger branch tests MobyTriggersBE bit 4, optionally propagates that bit to the linked instance at PVar+0x1c, plays break effects/chunks and deletes the ring. This identifies a destructible pulsing ring, not an assumed generator or teleporter. The class appears on multiple planets, so its enum has no planet prefix. Source: `levels/campaign/34_ghost_station_splitscreen/overlay.elf`.
- `0x2103` — **Travelling Damage Bolt**: Updater 0x003f18a0 advances a bolt using the PVar velocity vector, builds owner-attributed CollDamIn from configured damage and mask, and sweeps the path through the native collision routine while excluding its linked owner. Impact or the 69-frame expiry threshold produces radial damage and changes to a fading visual state. The model is a pointed energy-shot shape. Its originating weapon/enemy and the meaning of the accumulating PVar+0x14 scalar remain unverified; the name records the established travelling damage-bolt role only. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x19c5` — **Swept Damage Streak Projectile**: Updater 0x0047b858 advances stored endpoint positions using PVar+0x20 velocity and performs swept collision/damage tests. It constructs owner-attributed CollDamIn at 0x0047ba40, handles impacts through helper 0x0047c368 and deletes after impact or its age/fade sequence. Callback 0x0047be30 draws a textured camera-facing streak between the stored points. This establishes a moving damaging streak projectile, without guessing its weapon or calling it instantaneous hitscan. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x20db` — **Accelerating Energy Ray Projectile**: Updater 0x003ecd28 maintains direction and successive ray endpoints in PVars. The leading point initially advances by direction times two-thirds, then gains an additional five-thirds after frame five. From frame four it sweeps the segment for damage/collision, excludes the owning moby, and invokes impact helper 0x003ed5b8 before deleting; its age limit is 60 frames. The draw path emits the travelling ray/trail. This identifies an accelerating energy-ray projectile; its original weapon/enemy is still not established. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x24ed` — **DreadZone Station Animated Path Ribbon Effect**: Draw routine 0x003f4a90 resolves the configured Area at PVar+0x200, using AreaList header 0x20, Area stride 0x30, num_paths at +0x10 and paths at +0x1c, then resolves each Path pointer. Routine 0x003f4ba0 consumes Path.nNodes and vec4 nodes at +0x10, builds textured strips from those positions and applies configured colors, endpoint fades and height offset. Helper 0x003f4900 updates four scrolling/oscillating UV offsets; later drawing applies configured texture and rotation/scaling. The layouts match prototype dltypes.txt AreaList, Area and Path. This is an animated path-ribbon renderer, not a moby mesh overlay or particle emitter; the exact in-world material is unverified. Source: `levels/campaign/35_control_level_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Confetti, replacement models and additional native roles

- `0x00a6` — **Four-Slot Actor Pool Spawner**: Updater 0x004182c0 resolves four configured moby indices at PVar+0x10..0x1c into a reusable pool at +0x20..0x2c. When its spawn timer expires, it selects a pooled actor in state 0x50, moves that actor to the spawner position, clears its pending collision index and sets state 0x51; at most one actor is activated per update. A separate qualifying collision check consumes a three-hit counter with cooldown and eventually deletes the spawner. This establishes a four-slot pooled actor activation/spawn role. The linked actor species is not established because the extraction has no placed instances. The earlier Dark Cathedral door suggestion remains unconfirmed; this name deliberately does not claim doors or a particular enemy. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x11b7` — **Shaar DreadZone Logo Confetti Effect**: Factory 0x003d0a50 creates 0x11b7 at 0x003d0a94, configures drift/sway vectors, randomized phase and two texture IDs, and starts it hidden until its active state. Updater 0x003d0478 animates its falling/swaying position and orientation, then fades it over 60 frames before deleting it. Draw callback 0x003d0c28 generates a small oriented four-vertex card and chooses a configured face texture. The caller at 0x004208cc supplies textures 100 and 101; fx_textures/100.png and 101.png visibly contain the two DreadZone-logo card faces. This supports a logo-confetti effect, not a weapon projectile or beam. Source: `levels/campaign/26_temple_of_shaar_splitscreen/overlay.elf`.
- `0x212f` — **Kronos Timed Blast Projectile**: Updater 0x004f3bc0 advances the moby position by its PVar velocity vector and decrements the timer at PVar+0x10 through 0x005340d0. On expiry it invokes the native spherical blast/damage helper 0x00569d50 at its current position, then deletes the projectile through 0x0055de40. Before expiry it queues callback 0x004f3c58, which draws a small textured billboard at the moving position. This establishes a moving timed-blast projectile; its originating enemy or gadget is still unverified and is not asserted by the name. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.
- `0x24c9` — **Sarathos Broken Forked Tree Stump Model**: Forked tree class 0x24c8 destruction/update path calls factory 0x00402050 at 0x0040201c. The factory creates exactly 0x24c9 at 0x00402068 with no PVars, copies the parent position and rotation, inherits its lighting, and scales the replacement using the parent and replacement class radii. The original tree is then removed. The extracted replacement mesh is a flattened broken base. Its empty registered updater is consistent with a static remaining stump; no behavior was borrowed from the adjacent unrelated projectile code. Source: `levels/campaign/24_sarathos_swamp_splitscreen/overlay.elf`.
- `0x2492` — **Orxon Balloon Fringe Panel Model**: Tethered balloon 0x2084 initialization at 0x004d0490 creates eight attached instances of model class 0x2492 and places/rotates them around its perimeter in eighth-turn increments. The parent maintains their transforms and fades/removes them with the ascending balloon. The extracted mesh is an array of thin folded panels, consistent with the balloon perimeter fringe. This identifies the attached balloon panels rather than independent scenery or an enemy. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.
- `0x2569` — **Morph Animal Variant 2569**: Native MB_isMorph at 0x00549358 explicitly accepts 0x2569 alongside the independently identified chicken 0x010e, sheep 0x0e7d, duck 0x1bc3 and pig 0x2692 classes. The function matches the named multiplayer MB_isMorph at 0x005071a8, and the prototype declares MB_isMorph in mobyutil.h and uses it in HeroBehavior.cpp. Thus its morph-animal role is established. The extracted asset has no visible model and no placed instances, so the specific animal and whether this variant is exercised by retail gameplay remain unverified; the ID suffix is intentionally retained. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.
- `0x26b1` — **DreadZone Station Homing Energy Projectile**: Updater 0x004e8cf0 has an initial curved-flight stage relative to its owner, then steers its velocity at PVar+0x00 toward the linked target at PVar+0x10. The steering stage at 0x004e91d4 limits the per-frame directional change, advances the projectile, and line-tests its path while excluding itself. Impact invokes the attack helper 0x004e38f8 and removes the projectile; a later straight-flight stage has a 90-frame timeout. Callback 0x004e9638 renders the energy-shot effect. This establishes a homing energy projectile without asserting an unverified official attack name or treating the adjoining 0x26b0 class as an alias. Source: `levels/campaign/35_control_level_splitscreen/overlay.elf`.
- `0x2746` — **Spiked Column Collision Shell**: Spiked-column class 0x2408 initialization creates 0x2746 at 0x004db000 and saves it at PVar+0x5ac. The child is hidden and excluded from its own update. Parent code restores the child collision pointer from its class at 0x004d9d38, disables it during another state at 0x004da09c, and continuously copies its moving position and computed scale to the child at 0x004da318..0x004da368 before refreshing its transform. The generic untextured extracted geometry is therefore a parent-controlled collision shell, not a visible standalone prop. It appears on multiple planets, so no planet prefix is used. Source: `levels/campaign/30_torval_ruins_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Removed unsupported message IDs from the moby enum

- `0x2e9f` was named `MOBY_ID_EFFECT_QUICK_FUSION_SHOT_DISSAPEAR`. In the native multiplayer overlay it is passed to `msg_string` at `0x003d1e5c`, and to `Help_IsMessageInQueue` / message removal at `0x00410fac` and `0x00410fbc`. These are text/help operations, not moby creation. The Fusion effect description was unsupported.
- `0x3341` was named `MOBY_ID_UNKNOWN_3341` / Big Brown Circle Thing 2. At `0x003d1e50` it is passed to `Help_QueueMessageOnce`, with help-message arguments.
- `0x333d` was named `MOBY_ID_UNKNOWN_333D` / Big Brown Circle Thing. At `0x006079b8` it is also passed to `Help_QueueMessageOnce`.

All addresses above refer to `levels/multiplayer/44_sarathos_swamp/overlay.elf`. The cross-overlay immediate-reference scan found message/help uses, not a verified CreateMoby path. None of these three IDs has an extracted class asset, placed instance or registered class entry in the scanned retail game. Their old visual descriptions are not sufficient evidence of a native class. They were removed from both moby enums and the synchronization checklist, with this record retained so they can be revisited if actual class/creation evidence is found. Message IDs and moby IDs are separate namespaces; the fact that another number can occur in both namespaces is not itself grounds for removing it.

This pass identified eight additional native roles and excluded two unsupported entries from the unresolved moby audit, bringing that audit from 40 to 30 unresolved entries. The `0x2e9f` correction was separate: it was not part of the previous unresolved count.

### Shared collision plane and boss attachments

- `0x20ba` — **Collision Plane Model**: Native helper 0x00448da0 creates 0x20ba at 0x00448dbc for turret shield upgrade 0x2628, stores it at parent PVar+0x30 and maintains its position, basis and scale. Energy bridge configuration 0x20dc creates the same class at 0x00468348, positioning and orienting it between two linked mobys. The child is hidden and configured as a collision plane rather than a visible square prop. Shaar floor shield 0x263b also creates it at 0x0041c8b8. These separate creation paths establish a shared collision model; no single planet or gadget ownership is implied. Source: `levels/multiplayer/44_sarathos_swamp/overlay.elf`.
- `0x20bc` — **Kronos Shellshock Gun Model**: Shellshock 0x20b5 initialization creates class 0x20bc at 0x004da000, saves it at boss PVar+0x530 and attaches it to joint 1 through MB_AttachMobyToJoint at 0x004da030. Firing code reads that child and obtains its joint-0 world position at 0x004d93a4 before invoking projectile factory 0x004d31b8. Boss teardown deletes the attachment. This proves the gun role independently of the gray/yellow two-port model appearance; no healing or ammunition type is inferred from its blue cross marking. Source: `levels/campaign/25_dark_cathedral_splitscreen/overlay.elf`.
- `0x2706` — **DreadZone Station Boss Shield Collision Shell**: Eviscerator creates class 0x2706 at 0x00506b1c while its shield timer/flag PVar+0x548 is active, saves the child at +0x54c, follows the boss position and deletes it when the shield ends. Ace Hardlight independently creates it at 0x005092b4 using shield timer +0x614 and child +0x618, updates its scale and collision data while shielded, then deletes it at 0x005092f8. The small untextured asset contains collision geometry and is configured with disabled drawing; the name describes the shield collision shell, not the separate visible shield effects. Source: `levels/campaign/1_dreadzone_station/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Self-expiring timer anchor

- `0x139f` — **Timed Lifetime Anchor**: Updater 0x0043e410 passes PVar+0x00 to FastDecTimer at 0x0050f8b8. When that timer expires it calls DeleteMoby at 0x00539580; otherwise it also decrements the secondary timer at PVar+0x04. Both helper identities match the multiplayer native function signatures. The class has no exported visual model or placed instance. This establishes only a self-expiring timer anchor; its creator and original gameplay use remain unknown. Source: `levels/campaign/22_catacrom_graveyard_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Descriptive labels for models with unresolved purposes

These six labels describe directly inspected meshes. They remain **Unresolved** in the identification audit: a physical description is not proof of a character identity or gameplay function. No implementation status or numeric ID changed.

- `0x2069` — **DreadZone Station Armored Torso Model**: Model is an armored humanoid upper body with an orange visor, shoulder armor and outstretched arms; no legs are present. Its 49 joints and 39 animation sequences do not establish a character identity. Asset-only Station missions 37, 39 and 40; native BattleBot target exclusion is not proof that this is a BattleBot. Character identity and gameplay use remain unresolved.
- `0x207e` — **Shaar Segmented Ring Model**: Rendered mesh is a thin blue segmented open ring. One placed instance appears in each Shaar root layout, without PVars or a native class updater. Name describes geometry only; no teleport, target or other gameplay purpose is established.
- `0x20bd` — **Kronos Ribbed Cylinder Model**: Rendered model is a gray ribbed cylinder with an orange band at one end. Assets occur in Kronos missions 4, 7 and 10, with no placed instance or verified native creation site. It is not called Shellshock ammunition merely because its numeric ID follows his gun attachment. Original use remains unresolved.
- `0x20d0` — **Paired Post Model**: Rendered mesh contains two separated rectangular post bases and thin uprights. Placed instances occur on both Shaar and Valix, so no single-planet prefix is used. Shaar instance 357 in mission 1 is near Hacker Orbs, but proximity alone does not prove a gadget or shield function. Original use remains unresolved.
- `0x25f6` — **Stygia Purple Lens Fixture Set Model**: Rendered mesh contains multiple purple-faced polygonal lens-like fixtures, including three supported by ribbed stems. Four total placed instances across Stygia Single Player and Cooperative; no PVars or class updater. Descriptive model label does not establish lights, sensors or another function.
- `0x266b` — **DreadZone Station Circuit Pattern Platform Model**: Rendered model is a low polygonal circular platform with a green circuit pattern. Four total placed instances across Station Interior Single Player and Cooperative, with no PVars or verified native updater. Name describes the visible asset; no teleport, checkpoint or other function is inferred.

### Remaining identification limits after the timer pass

The audit now contains 26 unresolved identities or purposes. Six have descriptive mesh labels above; they were deliberately not counted as native-role identifications.

- Static data classes `0x0c60`, `0x2011` and `0x261b` have 16-, 64- and 32-byte PVars respectively. Their native updates disable further updating. Numeric values resembling instance indices are not yet proven to reference mobys rather than cuboids, ties or another namespace. Do not assign a linked-object function from those values alone.
- `0x2621` has 16-byte PVars and paired instances in Station Interior missions 23, 24 and 25. The current native dispatch index contains no handler for it. A value of 30 in its first field is insufficient to identify a timer or spawner.
- `0x18a7`, `0x24a1`, `0x254c` and `0x2680` have empty native update functions. `0x1858` and `0x188f` have null update entries. This does not prove their original purpose or justify labeling them unused.
- `0x2705` deletes itself in its native Station updater. The following BattleBot code belongs to another class and must not be attributed to this entry.
- `0x2696`, `0x271e`, `0x2728`, `0x2732` and `0x2735` contain small untextured plane geometry with collision data. Unlike confirmed `0x20ba`, their owning systems have not been established; do not copy its collision role merely from geometry.
- Orxon `0x0e96` has animated folding panels and camera-direction-dependent behavior, but no proven audience or crowd role. Shared numeric constants and solid-red texture do not establish that interpretation.
- The available prototype source and function-name catalogs did not supply original names for these entries during this pass. No emulator, placement or gameplay behavior was changed.

### Orxon animated panel array

- `0x0e96` — **Orxon Animated Panel Array**: The extracted model is a repeated array of folding rectangular panels. Native updater 0x004cf998 tests each player camera direction against its basis and disables drawing when none faces it. Its states 1, 2 and 3 select animation sequences 0 through 4: calls at 0x004cfb10, 0x004cfbcc and 0x004cfd14 invoke MB_transAnim at 0x005451e8, whose signature matches the multiplayer function; choices use MB_rand at 0x00543888. State 3 also compares its position angle relative to a fixed reference point with a time-dependent angle. This establishes a camera-culled animated scenery panel array. A crowd/audience identity and the meaning of the shared activity constants remain unverified and are not asserted by the name. Source: `levels/campaign/28_mining_facility_splitscreen/overlay.elf`.

These are native-role identifications. IDs and implementation statuses are unchanged; no aliases were added.

### Cinematic model additions

The scene moby-load audit added these 39 real class IDs. Models were extracted and visually inspected; cinematic models are separate from gameplay actors. Appearance-only variants retain their numeric suffix or descriptive armor colors. Generic robot/prop labels do not claim an unverified character identity. See [the audit](MOBY-SCANS.md#cinematic-and-whole-tree-audit-ntsc-u-retail) and [per-scene references](../MOBY-CINEMATICS.csv).

| oClass | Model | Enum |
| --- | --- | --- |
| `0x1e66` | Button Remote (Cinematic) | `MOBY_ID_DREADZONE_STATION_BUTTON_REMOTE_CINEMATIC` |
| `0x208d` | Ace Hardlight (Cinematic) | `MOBY_ID_DREADZONE_STATION_NPC_ACE_HARDLIGHT_CINEMATIC` |
| `0x213e` | Gleeman Vox (Cinematic) | `MOBY_ID_DREADZONE_STATION_NPC_GLEEMAN_VOX_CINEMATIC` |
| `0x2409` | White Robot Model 2409 (Cinematic) | `MOBY_ID_DREADZONE_STATION_WHITE_ROBOT_MODEL_2409_CINEMATIC` |
| `0x240f` | Tool Cabinet (Cinematic) | `MOBY_ID_DREADZONE_STATION_TOOL_CABINET_CINEMATIC` |
| `0x2454` | Remote Control (Cinematic) | `MOBY_ID_DREADZONE_STATION_REMOTE_CONTROL_CINEMATIC` |
| `0x2478` | Mug (Cinematic) | `MOBY_ID_DREADZONE_STATION_MUG_CINEMATIC` |
| `0x247f` | Reactor (Cinematic) | `MOBY_ID_DREADZONE_STATION_BOSS_REACTOR_CINEMATIC` |
| `0x24a7` | Ratchet Helmet Model 24a7 (Cinematic) | `MOBY_ID_PLAYER_RATCHET_HELMET_MODEL_24A7_CINEMATIC` |
| `0x24c1` | Rectangular Panel Model (Cinematic) | `MOBY_ID_DREADZONE_STATION_RECTANGULAR_PANEL_MODEL_CINEMATIC` |
| `0x24c7` | Ratchet Gold Armor Helmet Off (Cinematic) | `MOBY_ID_DREADZONE_STATION_PLAYER_RATCHET_GOLD_ARMOR_HELMET_OFF_CINEMATIC` |
| `0x24ca` | Headset (Cinematic) | `MOBY_ID_DREADZONE_STATION_HEADSET_CINEMATIC` |
| `0x24d9` | Shellshock (Cinematic) | `MOBY_ID_KRONOS_BOSS_SHELLSHOCK_CINEMATIC` |
| `0x24e6` | Eviscerator (Cinematic) | `MOBY_ID_DREADZONE_STATION_BOSS_EVISCERATOR_CINEMATIC` |
| `0x24e9` | Robot Arm Model (Cinematic) | `MOBY_ID_DREADZONE_STATION_ROBOT_ARM_MODEL_CINEMATIC` |
| `0x24fd` | Armored Gunner Model (Cinematic) | `MOBY_ID_DREADZONE_STATION_ARMORED_GUNNER_MODEL_CINEMATIC` |
| `0x24fe` | Ambulance (Cinematic) | `MOBY_ID_DREADZONE_STATION_AMBULANCE_CINEMATIC` |
| `0x2504` | Dallas Wanamaker (Cinematic) | `MOBY_ID_NPC_DALLAS_WANAMAKER_CINEMATIC` |
| `0x2505` | Juanita Alvaro (Cinematic) | `MOBY_ID_NPC_JUANITA_ALVARO_CINEMATIC` |
| `0x250c` | Ring Model 250c (Cinematic) | `MOBY_ID_DREADZONE_STATION_RING_MODEL_250C_CINEMATIC` |
| `0x2536` | Prop Model 2536 (Cinematic) | `MOBY_ID_DREADZONE_STATION_PROP_MODEL_2536_CINEMATIC` |
| `0x253d` | Announcer Booth (Cinematic) | `MOBY_ID_DREADZONE_STATION_ANNOUNCER_BOOTH_CINEMATIC` |
| `0x2563` | Slugha (Cinematic) | `MOBY_ID_DREADZONE_STATION_NPC_SLUGHA_CINEMATIC` |
| `0x2568` | Female Robot Model 2568 (Cinematic) | `MOBY_ID_DREADZONE_STATION_FEMALE_ROBOT_MODEL_2568_CINEMATIC` |
| `0x257a` | Ratchet Dark Armor Helmet Off (Cinematic) | `MOBY_ID_DREADZONE_STATION_PLAYER_RATCHET_DARK_ARMOR_HELMET_OFF_CINEMATIC` |
| `0x25fc` | Ratchet Orange Armor Helmet Off (Cinematic) | `MOBY_ID_DREADZONE_STATION_PLAYER_RATCHET_ORANGE_ARMOR_HELMET_OFF_CINEMATIC` |
| `0x2619` | Female Robot Model 2619 (Cinematic) | `MOBY_ID_DREADZONE_STATION_FEMALE_ROBOT_MODEL_2619_CINEMATIC` |
| `0x261a` | Ratchet Black And Gold Armor Helmet Off (Cinematic) | `MOBY_ID_DREADZONE_STATION_PLAYER_RATCHET_BLACK_GOLD_ARMOR_HELMET_OFF_CINEMATIC` |
| `0x263c` | Camera Drone (Cinematic) | `MOBY_ID_DREADZONE_STATION_CAMERA_DRONE_CINEMATIC` |
| `0x2656` | Shuttle Model (Cinematic) | `MOBY_ID_DREADZONE_STATION_SHUTTLE_MODEL_CINEMATIC` |
| `0x2657` | Shuttle Interior Model (Cinematic) | `MOBY_ID_DREADZONE_STATION_SHUTTLE_INTERIOR_MODEL_CINEMATIC` |
| `0x266d` | Cyborg Al (Cinematic) | `MOBY_ID_DREADZONE_STATION_NPC_CYBORG_AL_CINEMATIC` |
| `0x2687` | Wrench Model (Cinematic) | `MOBY_ID_CATACROM_WRENCH_MODEL_CINEMATIC` |
| `0x2698` | Armored Torso Model 2698 (Cinematic) | `MOBY_ID_DREADZONE_STATION_ARMORED_TORSO_MODEL_2698_CINEMATIC` |
| `0x2718` | Vox Mech Model (Cinematic) | `MOBY_ID_DREADZONE_STATION_VOX_MECH_MODEL_CINEMATIC` |
| `0x274a` | Workshop Chair (Cinematic) | `MOBY_ID_DREADZONE_STATION_WORKSHOP_CHAIR_CINEMATIC` |
| `0x2762` | Gleeman Vox Variant 2762 (Cinematic) | `MOBY_ID_DREADZONE_STATION_NPC_GLEEMAN_VOX_VARIANT_2762_CINEMATIC` |
| `0x276b` | Dallas Wanamaker Variant 276b (Cinematic) | `MOBY_ID_DREADZONE_STATION_NPC_DALLAS_WANAMAKER_VARIANT_276B_CINEMATIC` |
| `0x2774` | Ratchet Helmet Model 2774 (Cinematic) | `MOBY_ID_DREADZONE_STATION_PLAYER_RATCHET_HELMET_MODEL_2774_CINEMATIC` |

Slugha spelling cross-check: https://ratchetandclank.fandom.com/wiki/Gleeman_Vox. Class association comes from the extracted cinematic model, not that external page.

### Post-cinematic cross-check of remaining unresolved entries

No original unresolved identity was promoted by this pass. The following negative results narrow the evidence, but do not establish that the classes were unused.

- Compared the 12 unresolved classes with available meshes against all 46 extracted cinematic model cores. Sparse shared 128-byte blocks occurred in character data, but no match established an identity. In particular, the similar appearance of armored torso `0x2069` and cinematic `0x2698` is not enough to call them the same actor or rename either as Ratchet, a battlebot or Starshield. Also compared `0x2069` with all 44 global online model cores; no substantive binary match established its identity.
- Expanded the instruction scan beyond zero-register literal loads to nonzero-register ADDIU/ORI/XORI and signed/unsigned immediate comparisons, including negative-ID ADDIU patterns. Reviewed references such as the `0x2696` bound: it is the upper-bound comparison after class `0x2695`, not a creation or ownership reference to `0x2696`.
- Scanned full-word ID data in all indexed overlays and halfword IDs in non-executable allocated sections of Station, Station Interior and multiplayer Sarathos. Values resembling unresolved class IDs also occur in text/configuration data. They cannot be treated as moby references without identifying their containing structure and consumer.
- Reconfirmed Station `0x0c60` update `0x003cc500`: reads mode bits at Moby+0x34, ORs 0x0002 (NO_UPDATE), writes them back and returns. Its generic interface and 16-byte static PVars still do not identify the original editor-data purpose.
- Ghidra's direct xref request for multiplayer Sarathos returned `java.rmi.NoSuchObjectException: no such object in table`; no decompiler-based conclusions were drawn from that failed request.

The source/model comparisons and temporary render sheets remain in the ignored build directory. The existing 25 unresolved audit records, class IDs and implementation statuses are unchanged.
