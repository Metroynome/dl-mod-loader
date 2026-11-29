# Cooperative moby scan coverage

These are observations of the instantiated moby pool, including dormant and disabled slots. They are not proof that every challenge or dynamically spawned class was exercised. Unknown names remain placeholders; presence never changes an implementation status.

## Extracted retail inventory (2026-11-27)

Scanned the existing NTSC-U Wrench extraction at
`D:/Repos/Horizon/wrench/games/dl_scus_974_65`, without running the emulator or
re-extracting the disc. Sources were the shared `moby_classes/` definitions,
level class references and definitions, and all level/mission `*.instances`
files under `levels/campaign/` and `levels/multiplayer/`.

- 47 level folders: 12 Single Player, 12 Cooperative and 23 multiplayer/front-end variants.
- 327 mission asset directories; these are physical asset slots, not a count of playable missions.
- 5,091 model-definition files and 370 instance files.
- 646 distinct oClasses, with 53,201 placed instances belonging to 382 classes.
- 274 classes added to the checklist, bringing it from 400 to 674. The 28 older
  classes not found in this extraction are retained.
- 273 missing class IDs added to both library enums. Existing identifiers,
  values, names and implementation statuses are unchanged. Unidentified additions
  use `MOBY_ID_UNKNOWN_XXXX`; an extracted model is not proof of its role.

[`MOBY-LOCATIONS.csv`](../MOBY-LOCATIONS.csv) has one row per oClass and
level/mission asset scope, plus shared-model rows. It records placed-instance
counts, local model definitions, shared class references and relative source
paths. A zero placed count means no static instance was found in that scope;
it does not mean the class cannot be spawned by code. `Local Model Definition`
refers to the indicated level/mission scope, or the shared model on a Shared
assets row. Shared references resolve to definitions found in the extraction.

The checklist's `Maps` column summarizes readable map names with the mode and
multiplayer split-screen variant. `[asset only]` means that map has a model or
class reference but no placed instance in its base or scanned mission files.
Unmarked maps have at least one placed instance; that does not prove the object
is active in every mission. `Not found in extraction` preserves earlier discoveries
without inventing a map assignment. The locations CSV also includes `Map Name`
for filtering, alongside its original level folder and mission-slot evidence.

`Mission Asset Slot` is the directory number from Wrench, not a Forge mission
selector index. Blank means the base-level or shared scope. Some slots are
unused or alternatives; their presence does not make them playable. The data
includes both Single Player and Cooperative variants instead of assuming they
use identical objects.

This inventories the extracted model classes, static placements and class
references. Global armor/online model slots are not interpreted as oClasses.
Code-created invisible helpers, transient effects, or classes absent from this
extraction still require code inspection or runtime evidence. No new semantic
names were inferred from meshes, and no new moby synchronization was implemented.

## Catacrom

The clean NTSC-U Catacrom co-op dump was scanned across its full pool when creating the initial checklist. Subsequent Blade Ball gameplay was tested. Other challenges, vehicle missions and transient effects have not been exhaustively inventoried.

## Sarathos — initial live pool, 2026-11-22

NTSC-U host, Cooperative level 24. Pool 0x01bfda80..0x01c39f80: 965 slots; 58 distinct nonzero oClasses. Reads were chunked and checked for truncation.

New classes added to both library enums and the checklist: `0x0c26`, `0x2146`, `0x2426`, `0x2461`, `0x24c8`, `0x24f3`. Their identities remain unverified.

Hoverbike `0x2054` is already listed but was absent from this instantiated pool. Scan its challenge separately, including riding/firing and mission-specific spawns. Also check other unique encounters or vehicle challenges before declaring full level coverage.

### Observed classes

| oClass | Instances | Active (mode/state check) |
| --- | ---: | ---: |
| 0x01f5 | 9 | 9 |
| 0x01f7 | 1 | 0 |
| 0x01ff | 7 | 7 |
| 0x0326 | 9 | 9 |
| 0x03ef | 5 | 0 |
| 0x0b37 | 1 | 1 |
| 0x0c26 | 1 | 1 |
| 0x0c60 | 1 | 0 |
| 0x0ce9 | 4 | 3 |
| 0x0f6e | 2 | 2 |
| 0x1087 | 1 | 1 |
| 0x1096 | 1 | 1 |
| 0x1768 | 9 | 4 |
| 0x19b0 | 8 | 8 |
| 0x2011 | 1 | 0 |
| 0x2022 | 1 | 1 |
| 0x2036 | 1 | 1 |
| 0x2037 | 5 | 5 |
| 0x2039 | 2 | 0 |
| 0x2051 | 20 | 0 |
| 0x205c | 6 | 0 |
| 0x2077 | 2 | 2 |
| 0x2081 | 3 | 3 |
| 0x208a | 2 | 1 |
| 0x2090 | 6 | 6 |
| 0x20a3 | 1 | 1 |
| 0x20c4 | 15 | 5 |
| 0x2112 | 23 | 23 |
| 0x2115 | 8 | 8 |
| 0x211e | 1 | 1 |
| 0x211f | 2 | 2 |
| 0x2130 | 24 | 0 |
| 0x2133 | 24 | 24 |
| 0x2146 | 1 | 1 |
| 0x23f7 | 2 | 2 |
| 0x23fd | 2 | 1 |
| 0x23ff | 71 | 16 |
| 0x2401 | 2 | 2 |
| 0x2419 | 15 | 15 |
| 0x2426 | 4 | 4 |
| 0x2432 | 1 | 1 |
| 0x2437 | 10 | 9 |
| 0x2461 | 2 | 2 |
| 0x246b | 2 | 2 |
| 0x247a | 2 | 2 |
| 0x247b | 1 | 1 |
| 0x24c8 | 150 | 150 |
| 0x24f3 | 4 | 0 |
| 0x2546 | 9 | 9 |
| 0x262d | 4 | 4 |
| 0x2639 | 1 | 1 |
| 0x263a | 1 | 1 |
| 0x265a | 4 | 4 |
| 0x2664 | 35 | 35 |
| 0x2682 | 13 | 0 |
| 0x268b | 2 | 0 |
| 0x26be | 1 | 1 |
| 0x26c2 | 1 | 1 |

## Sarathos — hoverbike challenge, 2026-11-22

Scanned 965 slots and 52 distinct oClasses. Confirmed two instantiated Hoverbikes (`0x2054`), Vehicle Pad (`0x1981`), Sarathos bridge components (`0x20e8`, `0x20e9`, `0x20ea`) and 86 vehicle-mission land mines (`0x243c`). Classes `0x2116` and `0x2117` are new and remain unidentified; added to both library enums and the checklist. The two Sarathos captures now cover 67 distinct classes in total. Dynamic riding/firing/destruction effects still need observation.

### Observed classes

| oClass | Instances | Active (mode/state check) |
| --- | ---: | ---: |
| 0x01f5 | 2 | 2 |
| 0x01f7 | 1 | 0 |
| 0x01ff | 1 | 1 |
| 0x0326 | 2 | 2 |
| 0x03ef | 4 | 0 |
| 0x0b37 | 1 | 1 |
| 0x0c60 | 1 | 0 |
| 0x0ce9 | 4 | 3 |
| 0x0f6e | 1 | 1 |
| 0x1087 | 1 | 0 |
| 0x1096 | 1 | 0 |
| 0x1768 | 9 | 4 |
| 0x1981 | 1 | 1 |
| 0x19b0 | 8 | 8 |
| 0x2011 | 1 | 0 |
| 0x2022 | 1 | 1 |
| 0x2036 | 1 | 1 |
| 0x2039 | 2 | 0 |
| 0x2051 | 20 | 0 |
| 0x2054 | 2 | 2 |
| 0x205c | 6 | 0 |
| 0x208a | 1 | 1 |
| 0x20a3 | 1 | 1 |
| 0x20c4 | 10 | 0 |
| 0x20e8 | 8 | 8 |
| 0x20e9 | 8 | 8 |
| 0x20ea | 8 | 8 |
| 0x2115 | 1 | 1 |
| 0x2116 | 1 | 1 |
| 0x2117 | 34 | 34 |
| 0x211e | 1 | 1 |
| 0x211f | 2 | 2 |
| 0x2130 | 24 | 0 |
| 0x2133 | 24 | 24 |
| 0x23f7 | 2 | 2 |
| 0x23fa | 2 | 0 |
| 0x23fd | 1 | 0 |
| 0x23ff | 64 | 4 |
| 0x2419 | 15 | 15 |
| 0x2432 | 1 | 1 |
| 0x2437 | 1 | 0 |
| 0x243c | 86 | 86 |
| 0x246b | 2 | 2 |
| 0x247b | 1 | 1 |
| 0x24c8 | 150 | 150 |
| 0x2546 | 9 | 9 |
| 0x262d | 4 | 4 |
| 0x265a | 4 | 4 |
| 0x2664 | 35 | 35 |
| 0x2682 | 13 | 0 |
| 0x26be | 1 | 1 |
| 0x26c2 | 1 | 1 |

## Sarathos — after riding, collecting a ring and firing/explosion

Observed 55 classes in 965 slots. Newly observed since both earlier scans: `0x0d4e`, `0x1a50`, `0x1b35`, `0x1f8c`, `0x20b8`. Known rock/smoke plume `0x1a50` and vehicle shot `0x1b35` appeared. Added previously unlisted `0x0d4e`, `0x1f8c` and `0x20b8`; only 0x1f8c is identified from native spawn code. Combined Sarathos coverage is now 72 classes. This post-action snapshot is not exhaustive coverage of transient effects.

### Supplementary dispatch coverage

A follow-up native-data scan recovered long, unique class/update/interface runs in six campaign overlays omitted by the earlier scan, which required an overly specific first pair of class IDs. These are Station and Cooperative Station, Kronos and Cooperative Kronos, and Maraxus and Cooperative Maraxus. The expanded scratch index now has update/interface records in 46 of 47 extracted overlays and covers 540 distinct classes. Multiplayer menu remains unresolved by this method. Code-table coverage is not a claim that every class is instantiated, identified or implemented.

Newly recovered addresses were recorded for 74 audit entries that previously had no update/source pair. Exact native source overlay and eight-digit update addresses are preserved together. The new names in this pass resolve 19 previously unresolved entries and correct two earlier visual descriptions; 158 audit entries remain unresolved.

## Cinematic and whole-tree audit (NTSC-U retail)

Source: `D:/Repos/Horizon/wrench/games/dl_scus_974_65`. Audited all 60,614 extracted files, including globals rather than only the campaign/multiplayer asset subtrees.

- 13 scene WADs: 12 campaign archives with 74 nonempty scene records, plus the empty multiplayer-menu archive. Cooperative uses the shared cinematic resources; no separate Cooperative scene WAD was present.
- 28 scene records have nonempty compressed moby-load blocks. All 28 decompressed successfully with the existing ratchet-ps2 CLI. Their tables contain 85 model references and 46 unique oClasses.
- 39 of those oClasses were missing from the checklist and both library enums. All 46 models and their texture lists were extracted and rendered for inspection. Distinct numeric classes remain distinct even when character appearance matches.
- 25 global MPEG/PSS files have valid MPEG pack headers. These are video payloads, not additional runtime moby-load tables; no oClass was inferred from a character appearing in a video.
- Every numeric class found in all 370 gameplay/mission instance files (53,201 placed instances), explicit MobyClass definitions (646 unique classes including placed classes), and the 540-class native registration index is represented in the expanded checklist. No additional omission was found beyond the 39 cinematic classes. This is an extracted-data coverage claim, not a guarantee that every possible transient runtime object has been observed.
- The 61 global armor/online MobyClass assets without an explicit oClass ID are indexed model slots (17 armor, 44 online), not 61 newly discovered runtime IDs. Their slot numbers were not inserted into MobyId.

### Scene table decoding

The existing CLI `DlLevelWadReader.ReadLevelSceneWad` describes the 0x26f0-byte header: 30 records of 332 bytes after the initial eight bytes. Moby-load sector offset/count occupy record offsets 0x30/0x34. Bounds were checked against each source archive before extracting. The game's prototype `game_dl/loaders.cpp::ParseNpcMobys` then supplies the decompressed table format: 16-byte entries containing oClass, VRAM offset, model offset and a reserved word, terminated by a negative oClass. Each entry is passed to `PushMobyStack`. This establishes that these numbers are actual loaded moby classes, not model-slot guesses or incidental integers.

- [Cinematic moby references](../MOBY-CINEMATICS.csv): all 85 references, with source archive, scene, class and decompressed model/texture offsets.
- [Scene/movie catalogue](../CINEMATIC-CATALOG.csv): all 74 nonempty level scenes and 25 movie files, including scenes without an extra moby-load block. Such scenes can still use actors already loaded by the level.
- The general [location list](../MOBY-LOCATIONS.csv) now includes 55 cinematic class/level scopes with zero placed-instance counts. Scene references are not counted as gameplay placements.

Checklist total: 710 classes. The previous 25 unresolved audit records and their names/statuses were left unchanged. New cinematic entries use `Cinematic model catalogued`; descriptive labels explicitly retain uncertainty about original identity or function. No synchronization or gameplay behavior changed.
