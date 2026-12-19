# RAC4 regional moby audit — 2026-12-05

Audited all four locally available extracted retail builds, including campaign, cooperative, multiplayer, split-screen, mission assets, global skins, scene WADs and global PSS movies. Coverage is a static audit of these extracts, not proof about every release or runtime spawn path.

| Extracted build | Overlay ELFs | Asset/placement/cinematic classes | Placements | Global model slots | Populated scene records | Cinematic model loads | PSS movies |
|---|---:|---:|---:|---:|---:|---:|---:|
| dl_scus_974_65 | 47 | 686 | 53201 | 61 | 74 | 85 | 25 |
| dl_sces_532_85 | 47 | 686 | 53201 | 61 | 76 | 86 | 25 |
| dl_scps_150_99 | 47 | 687 | 51787 | 66 | 76 | 86 | 30 |
| dl_scps_151_00 | 47 | 687 | 51787 | 66 | 76 | 86 | 30 |

All four builds have 540 unique class IDs in recovered gameplay registration tables. The multiplayer menu has no qualifying gameplay table. Supplementary table scans recovered six overlays per build. All discovered asset, placement, cinematic and registered IDs are covered by the updated header and checklist.

## Missing Japanese class IDs

- 0x1ad5: DreadZone Station blue/orange machine model.
- 0x2066: DreadZone Station black antenna device model.

Both have explicit class IDs and moby-table flags in DreadZone Station mission asset slot 44 in SCPS-15099 and SCPS-15100. Names describe rendered geometry, not confirmed gameplay functions. Neither has a placed instance, cinematic reference or recovered gameplay update registration. Added to both RAC4 headers and the identification/checklist tables; checklist now has 712 entries. Class 0x2621 occurs in the US/PAL extracts but not either Japanese extract and remains in the catalog.

## Japanese skins

Both Japanese releases add armor slots 17–21: blue/gold spiked armor, blue patterned suit, green pointed-cap outfit, helmeted monkey, and black/silver armor with a green chest plate. These are visual descriptions, not verified menu names. Armor slots 0–4 also differ from NTSC-U. All 44 online skin slots match NTSC-U by core and texture hashes. Global slot numbers are not oClass IDs and were not inserted into MobyId. See [MOBY-SKINS.csv](../MOBY-SKINS.csv) for every region/slot and hashes.

## Cinematics

All regions reference the same 46 cinematic class IDs; none were missing from the header. PAL and both Japanese releases have two more populated scene records and one more model load than NTSC-U. Their additional scene records are:

- dl_sces_532_85: levels/campaign/1_dreadzone_station/scene.wad, scene 28
- dl_sces_532_85: levels/campaign/2_catacrom_graveyard/scene.wad, scene 6
- dl_scps_150_99: levels/campaign/1_dreadzone_station/scene.wad, scene 28
- dl_scps_150_99: levels/campaign/2_catacrom_graveyard/scene.wad, scene 6
- dl_scps_151_00: levels/campaign/1_dreadzone_station/scene.wad, scene 28
- dl_scps_151_00: levels/campaign/2_catacrom_graveyard/scene.wad, scene 6

Japanese releases contain 30 global PSS movies versus 25 in US/PAL. PSS headers were checked as video containers; their characters are not additional runtime class IDs. Scene model load tables were decompressed and bounds-checked. Block hashes identify binary differences without claiming a changed character identity.

## Files and scope

- [MOBY-REGIONAL.csv](../MOBY-REGIONAL.csv): per-build class evidence and counts.
- [MOBY-REGIONAL-CINEMATICS.csv](../MOBY-REGIONAL-CINEMATICS.csv): every cinematic model load.
- [CINEMATIC-REGIONAL-CATALOG.csv](../CINEMATIC-REGIONAL-CATALOG.csv): scene records and PSS inventory.

Original MOBY-LOCATIONS.csv, MOBY-CINEMATICS.csv and CINEMATIC-CATALOG.csv retain their NTSC-U scope. Global models without explicit class IDs are tracked separately. Asset presence alone does not prove that a model is selectable or used during play. No emulator/runtime verification was performed for this audit.
