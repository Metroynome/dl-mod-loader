# DL Mod Loader

DL Mod Loader lets you add mods to **Ratchet: Deadlocked** and **Ratchet: Gladiator** without editing the game ISO. Choose which mods run in Campaign, Co-op, Local Play or Online Play.

## Choose an installation method

| Platform | Recommended method | What you need |
| --- | --- | --- |
| PCSX2 | Regional `.pnach` | A matching cheat file and the `dl` folder |
| Physical PS2 | Memory card `patch.bin` (experimental) | A game save, wLaunchELF and a FAT32 USB drive |

**PCSX2 can use either method.** If both are enabled at startup, the Mod Loader PNACH takes priority. A physical PS2 cannot read PCSX2 cheat files directly.

**Storage selection**

The same `patch.bin` supports HostFS and USB for retail NTSC-U, PAL, NTSC-J and NTSC-K. It checks `host0:dl/config/modules.txt` first, then `host0:dl/modules.txt`. If neither exists, it uses `mass:/dl` on USB. Use the matching regional binaries. Survival and Map Loader are NTSC-U only. Keep the device available until you quit the game.

## PCSX2 setup

1. Close the game. Download and extract the [release ZIP](https://github.com/Metroynome/dl-mod-loader/releases) for your region, or use the all-regions ZIP.
2. Copy the matching `.pnach` into PCSX2's cheats folder. For example, US Deadlocked uses `SCUS-97465_9BFBCD42.pnach`. Enable cheats and **DL Mod Loader** for the game.
3. Enable **Host Filesystem** in PCSX2. Copy the included `dl` folder into the HostFS root, normally the folder containing your ISO. If the ZIP has a `hostfs` folder, copy the `dl` folder inside it.
4. [Choose your mods](#choose-your-mods), then start the game from a fresh boot. Avoid loading a save state.
5. Press **L3 + R3** on the main menu or in Local Play. During gameplay, press **Start** and choose **MOD MENU**.

To try the memory-card method in PCSX2, keep HostFS enabled and turn off the Mod Loader PNACH. With PCSX2 closed, back up your card and replace only `patch.bin` in the game's save folder on a **folder memory card**. For a card image, use a memory-card manager. Start the game and enter **Multiplayer** once before returning to the main menu.

## PS2 memory-card setup

One `patch.bin` covers retail NTSC-U, PAL, NTSC-J and NTSC-K. The mods themselves still need to match your game region. If your download has no `patch.bin`, see [Build](#build).

1. Start the game with a memory card in slot 1. Create a save, enter **Multiplayer** once, and wait for all saving to finish. Turn off the console.
2. On your computer, put `patch.bin` at the top of a FAT32 USB drive. Put the `dl` folder at the top of the same drive and [choose your mods](#choose-your-mods).
3. Plug the USB drive into your PS2. Start **wLaunchELF** and open **FileBrowser**. Follow the button legend on screen. Normally **Circle** opens a folder and **Triangle** goes back.
4. Open `mc0:/` and find your game's save folder. US Deadlocked uses `BASCUS-97465RATCHET` and PAL Gladiator uses `BESCES-53285RATCHET`. Look for `patch.bin` alongside `net.bin` and the save files. If you cannot identify the folder, stop here.
5. **Back up the original first.** Highlight the existing `patch.bin`, press **R1** and choose **Copy**. Go to `mass:/`, use **R1 ? New Dir** to create a folder named `backup`, open it and choose **R1 ? Paste**. Check that `mass:/backup/patch.bin` exists.
6. Go back to `mass:/`. Highlight the **new** `patch.bin` at the top of the drive and choose **R1 ? Copy**.
7. Return to `mc0:/` and open the same game save folder. Choose **R1 ? Paste** and confirm replacing **only** `patch.bin`. Leave the other files alone.
8. Wait for the copy to finish. Leave the USB drive connected or keep HostFS available. Start the game and select **Multiplayer** to load the patch. For Campaign or Co-op, return to the main menu. With Mod Menu enabled, press **L3 + R3** to open it.

To uninstall, copy `mass:/backup/patch.bin` back to the same memory-card folder using steps 6 and 7. See the [LaunchELF backup guide](https://consolemods.org/wiki/PS2%3ACreating_Game_Save_Backups) for help with the file browser.

## Folder layout

Example for a US game in PCSX2. Keep the `dl` folder directly under the HostFS root. Keep the regional suffixes on the files.

```text
D:/PS2/ISOs/
??? Deadlocked.iso
??? dl/
    ??? config/
    ?   ??? modules.txt
    ??? mods/
        ??? modmenu.ntscu.bin
        ??? forge.ntscu.bin
        ??? maploader.ntscu.bin
        ??? utils/
            ??? mapscan.irx
```

## Choose your mods

Open **`dl/config/modules.txt`** in a text editor. Put one mod on each line, followed by a space and where you want it to run. Start with this example and remove lines for mods you don't have.

```text
modmenu campaign,local
forge campaign
maploader local
hello disabled
```

| Setting | When the mod runs |
| --- | --- |
| `campaign` | Campaign and Co-op |
| `local` | Local Play |
| `online` | Online Play, if supported |
| `campaign,local` | Campaign, Co-op and Local Play |
| `disabled` | Never |

If the ZIP already contains a line like `modmenu.pal campaign`, edit it to read `modmenu.pal campaign,local` to enable Local Play. Keep the suffix and edit the existing line instead of adding a duplicate.

To turn a mod off, replace its setting with `disabled`. To turn it back on, restore the previous setting. Save the file after changing the list or replacing mods.

### Updating the card from Mod Menu

With the loader already installed, enable [Patch Update](modules/patchupdater/README.md) using `patchupdater local` after Mod Menu. On the first Multiplayer screen, open **Mod Menu → Patch Update** and choose **Install from USB** or **Install from HostFS**. Use memory card slot 1 and a new checksummed loader build.

### Reloading mods

At the main menu, Multiplayer menu or Local Play staging, open the Mod Menu tab and press **X** on **Reload Modules**. Without Mod Menu, press **L2 + R2 + L1 + R1 + D-pad Left + Circle** together. Wait for the gray bar to finish, then select your custom map again.

Reloading reads the module list, binaries and settings again. Finish any ongoing map scan first. Restart the game for changes to the loader or IRX drivers, or if any initialized mod lacks reload support. The memory card version currently supports reloading on NTSC-U only. Keep storage connected while in use, especially if OPL runs the game from USB.

- Use the short name, such as `modmenu`. The loader picks the matching regional file automatically.
- On NTSC-U, use `forge campaign,local` to also enable Forge in Local Play. Each mod can only run in modes it supports.
- The 32 MB memory-card loader unloads when going online. An `online` entry cannot override that behavior.
- If `dl/config/modules.txt` is missing, the loader looks for `dl/modules.txt`. It never combines the two lists.
- Keep your `dl/config/*.ini` files when updating. These store individual mod settings.

<details>
<summary>More configuration options</summary>

Use `all` for every supported mode. Legacy values are `0` for disabled, `1` for campaign, `2` for multiplayer and `3` for both. Use `forge.ntscu` to restrict a line to one region. Use `#` for a whole comment line or `//` after a setting. Duplicate entries load once. The loader skips missing or invalid mods.

</details>

## Modules

| Module | Purpose |
| --- | --- |
| modmenu | Shared menu and tab API; optional for other modules |
| maploader | Local Play retail/custom-map selection and refresh |
| forge | Local Play boot shortcut, reloads, map hopping, game-mode choices and PINE commands |
| bios-warning | Optional warning for incompatible expanded-RAM BIOS settings |
| menu-example | Example tab and configuration persistence |
| hello / campaign-test / multiplayer-test | Development examples |

The loader and library-free modules build for NTSC-U, PAL, NTSC-J and NTSC-K.
librac4 provides Mod Menu's campaign/co-op rendering for all four regions.
Mod Menu also includes native Local Play bindings for all four retail regions.
Map Loader and Forge's multiplayer features still target NTSC-U.
A successful regional build does not verify its runtime addresses.

Open Mod Menu with L3 + R3 at the boot menu or in Local Play menus. During
gameplay, use MOD MENU from the pause menu. Forge's reload shortcut is
**L1 + D-pad Up + Circle**.
See [Forge](modules/forge/README.md) and its [PINE interface](modules/forge/PINE.md)
for game-mode, configuration and editor-integration behavior.

Custom maps belong directly in `dl/`, alongside `mods/` and `config/`. Keep the
map pack's matching `.version`, `.wad`, `.world`, `.sound`, `.map` and `.bg`
files together. Map Loader scans on the first Local Play staging visit and
retains its catalog in memory. Square on Custom Maps refreshes it; Forge and
PINE can refresh it too. No index files or external indexing scripts are needed.
For offline Survival, use the [Survival installation guide](release-survival/README.md). Other Horizon-specific game modes require separate support.

## Build

From the repository root:

```powershell
docker build -t dl-mod-loader .
docker run --rm -it -v "${PWD}:/workspace" dl-mod-loader sh
```

The Dockerfile runs `docker-init.sh`, installs the build dependencies and
`bin2code`, and clones pinned librac4/libdl sources. Inside the container:

```sh
make                          # loader and modules for their supported regions
make patch-file               # retail memory-card patch (HostFS and USB)
make REGION=ntscu              # NTSC-U only
make NAME=forge REGION=ntscu   # one module folder
cd modules/forge
make clean && make             # build that module independently
```

To use an existing PS2DEV container instead, mount this repository, enter its
mounted directory, and run `sh docker-init.sh` before `make clean && make`.
The initialization script prepares dependencies; it does not build unless you
pass a command. Library sources are compiled in isolated copies under `build/`.

Outputs:

- `build/card/patch.bin` from `make patch-file`: copy this file to the game save folder.
- `build/dist/mod-loader.<region>.pnach`: loader cheat.
- `hostfs/dl/mods/<name>.<region>.bin`: module binaries.
- `hostfs/dl/mods/utils/mapscan.irx`: custom-map directory helper.

`make clean` removes generated builds and regional module binaries. It preserves
source files, the module list, INI settings and the optional exception handler.
No Python is required. The C relocation tool packages module binaries; the
loader chooses their runtime addresses and performs relocation.

## Create a module

```sh
make new-module NAME=my-mod LIBRARY=none
make new-module NAME=my-campaign-mod LIBRARY=librac4
make new-module NAME=my-multiplayer-mod LIBRARY=libdl
make new-module NAME=my-paired-mod LIBRARY=both
```

Each folder contains a Makefile, `Makefile.defs` and C sources. The scaffold adds
a disabled entry to the module list. Edit that entry to enable the module.
`both` creates separate campaign and multiplayer binaries to avoid collisions
between the libraries' shared symbols.

`moduleInit(const moduleApi_t* api)` runs once; returning negative disables
updates. `moduleUpdate(void)` runs on loader hook callbacks, which are not
necessarily video frames. Keep the API pointer, check object/overlay readiness,
and release hooks/input/UI through the lifecycle callbacks before deactivation.
Modules can use services and INI persistence without depending on Mod Menu.
Public interfaces live in [include/module.h](include/module.h) and each module's
`include/` folder. The shared menu supports named left/right range choices via
`setItemValueLabel`. Use `MODMENU_HEADER` for centered, nonselectable section
headings. Item lists retain their viewport until selection crosses a visible edge.

## Memory and debugging

The PNACH loader stays at `0x000a0000`. Modules follow its aligned end up to
`0x00100000`, or use `0x02000000` onward when 128 MiB EE RAM and a compatible
BIOS are detected. Discovery pointers and the loaded-module table stay in low
memory for PNACH. The card loader can move into expanded RAM. See [address evidence](ADDRESSES.md) and the PINE discovery instructions.

The optional exception handler loads from `dl/mods/debug/exceptionhandler.bin`
at `0x00098000`, reserving `0x6000` bytes. Remove that file to disable it and
restart. Do not combine patches that overwrite the loader or module memory.

Run `make release` to build the NTSC-U, PAL, NTSC-J and combined ZIPs;
`make check-release` validates their contents and checksums. The GitHub release
workflow runs the same steps. NTSC-K builds are available from source, but no
CRC-verified Korean package is included. See [release instructions](release/README.md).

## Module requirements and menu rows

A module can declare either or both requirements in its `Makefile.defs`:

```make
REQUIRES = modmenu extra-ram
```

Only declare features the module needs to run. Missing requirements keep the
module inactive. A BIOS-style popup lists only the missing items; press X on
Okay to continue without the module. Each module's warning appears once per
boot. `extra-ram` requires the loader's usable expanded-RAM pool, including its
BIOS compatibility check. Existing modules do not acquire new requirements.
Requirement flags need this updated loader; rebuild modules after API changes.

Mod Menu supports Up/Down navigation, L2/R2 to jump five rows, and Left/Right
within button rows. Load Settings and Save Settings share a centered, padded
row, with Load first. Multiplayer navigation uses the native menu sound.
Campaign sound addresses remain unverified.

Use `MODMENU_BUTTON_ROW` with `setItemButtons(item, buttons, count)` for up to
four independently selectable actions. Each `modMenuButton_t` contains a label,
callback and context. Labels and definitions are copied. An empty item label
centers the row; zero buttons hides it. The appended API function is at EE
offset `0x58`; the API size is `0x5c`. Existing API fields keep their offsets.

## Optional Mod Loader Settings

Install [Mod Loader Settings](modules/mod-loader-settings/README.md) separately to check free module memory and edit `modules.txt` with **Select + Start** offline. Build it with `make module NAME=mod-loader-settings`. The standard release excludes this module.
