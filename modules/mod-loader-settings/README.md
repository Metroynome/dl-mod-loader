# Mod Loader Settings

Optional offline editor for Deadlocked's active `modules.txt`. It works with or without Mod Menu. Patch Update remains a separate module for installing a new memory card loader.

## Install

1. Update the loader once. On PS2 use Patch Update on the offline Multiplayer screen to install the matching USB `patch.bin`. On PCSX2 use the matching updated loader PNACH if you boot that way.
2. Copy the Settings binary for your region into `dl/mods/` on USB or HostFS.
3. Add this line to `dl/config/modules.txt` and leave room for Settings in the eight loaded modules.

```text
mod-loader-settings campaign,local
```

4. Restart the game. With the memory card loader, enter Multiplayer first.

## Use

Press **Select + Start** together outside Mod Menu. The top bar shows current memory use. Free bytes and the loaded count change after reloading. The highlighted row shows its memory cost.

- Up or Down selects a row. L1 and R1 move six rows.
- X switches a module on or off. Left and Right choose when it runs. Settings stays locked.
- Square saves. X reloads when offered. Triangle closes or asks before discarding edits.
- During a match, save now and reload from an offline menu later. Restart if a loaded module prevents reloading.

Only listed entries for the current region appear. Add a line such as `forge disabled` to make an installed module available without loading it. Commented lines stay comments. Module requirements still apply. Keep Mod Menu enabled for modules that need it, including Patch Update.

The editor accepts up to 64 matching entries within the loader's 2,047-byte file limit. It verifies `modules.txt.bak` before writing, checks the saved file and attempts to restore the previous list if verification fails. Leave the storage device connected while saving.
