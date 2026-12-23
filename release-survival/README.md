# Mod Loader: Survival v1.0.0

Play Survival offline in Ratchet: Deadlocked through Local Play. This pack requires the US game (NTSC-U, SCUS-97465) on PS2 or PCSX2. Standard 32 MB RAM is enough. No Horizon login or local server is required.

Download the ZIP for your platform from the [Survival release](https://github.com/Metroynome/dl-mod-loader/releases/tag/survival-v1.0.0). Each ZIP includes Mod Menu, Map Loader, the map scanner and Survival. The maps are a separate download.

## Get the maps

[Download the Horizon Survival Pack](https://box.rac-horizon.com/downloads/unofficial_maps/horizon_survival/dl_custom_maps.zip) or visit [Horizon Custom Maps](https://rac-horizon.com/deadlocked/custom-maps) and choose **Horizon Survival Pack**.

Extract both ZIPs. Copy the contents of the map pack's `dl` folder into the release's `dl` folder. Keep each map's files together, including its `.code` and `.version` files. You should see `dl/survival_torval.wad` beside `dl/mods/` and `dl/config/`. Avoid creating a second `dl` folder inside the first.

This release recognizes Torval Ruins v35, Mountain Pass v51, Oozla v42, Boldan v15, Orxon v52, Veldin v45, Valix Lighthouse v46 and Kavu Island v12. Newer map scripts may require a loader update.

## PS2

1. Download **Mod-Loader-Survival-v1.0.0-PS2.zip**. Back up any existing `dl` folder. Copy the merged `dl` folder and `patch.bin` to the root of a FAT32 USB drive.
2. Use a memory card in slot 1. If you use OPL, disable the virtual memory card for this game so it reads the physical card. If needed, start Deadlocked, create a save, enter Multiplayer once and wait for saving to finish.
3. Open **wLaunchELF** and choose **FileBrowser**. Go to `mc0:/BASCUS-97465RATCHET/`. If there is no existing `patch.bin`, stop and check the card and game region.
4. Back up the original file. Highlight `patch.bin`, press **R1**, then **Copy**. Go to `mass:/`, create and open a folder named `backup`, then use **R1** and **Paste**. Verify `mass:/backup/patch.bin` exists.
5. Go back to `mass:/`. Highlight the new `patch.bin`, press **R1** and choose **Copy**. Return to `mc0:/BASCUS-97465RATCHET/`, press **R1** and choose **Paste**. Replace only `patch.bin`. Wait for the copy to finish.
6. Leave the USB drive connected and restart Deadlocked. Select **Multiplayer** and wait for the Mod Menu hint. The loader checks HostFS first if both devices have a module list.

To uninstall, copy the original `mass:/backup/patch.bin` back to the same memory-card folder.

## PCSX2

1. Download **Mod-Loader-Survival-v1.0.0-PCSX2.zip**. Back up any existing `dl` folder and matching cheat file.
2. Copy `SCUS-97465_9BFBCD42.pnach` into PCSX2's cheats folder. Enable cheats and **DL Mod Loader** for Deadlocked. Use only one loader PNACH.
3. Enable **Host Filesystem** in PCSX2. Copy the merged `dl` folder into the HostFS root, normally beside the game ISO.
4. Start Deadlocked from a fresh boot and select **Multiplayer**. No memory-card patch is needed with the PNACH.

## Start Survival

1. Choose **Local Play** and create a game.
2. In staging, press **L3 + R3** together and open **Custom Maps**. Allow the first scan to finish. Press **Square** to refresh if needed.
3. Select a **[Survival]** map, accept the mode change and start the match. Torval Ruins is a good first map.

The combined memory-card loader and updated USB loading screen have passed build and file checks. They still need confirmation on physical PS2 hardware.

Thanks to the Horizon team and the Survival map creators for the original mode, maps and USB driver.
