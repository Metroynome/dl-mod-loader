# Patch Update

Update an existing Deadlocked loader from the first offline Multiplayer menu. This requires Mod Menu and a working loader. A blank card still needs the initial installation.

1. Put a trusted, newly built `patch.bin` at the root of USB or HostFS. Keep a separate copy of your original save.
2. Copy the regional `patchupdater.*.bin` into `dl/mods/`. Put `patchupdater local` after `modmenu local` in `dl/config/modules.txt`.
3. Enter Multiplayer. Before entering Local Play, press L3 + R3 and select **Patch Update**. Choose USB or HostFS. Press X to confirm or Triangle to cancel.
4. Leave the card in slot 1 and keep power and storage connected. Wait for **Patch verified**.
5. Choose **Reset loader**, back out to the title screen, then enter Multiplayer again. The game reads the new card patch. If the previous loader lacks this feature, restart the game once. Disable the loader PNACH before testing a card installation on PCSX2.

The updater uses the current regional save path. It requires an existing 65,536-byte card file and a new loader image with the build checksum. CRC32 detects corruption but cannot authenticate the publisher. The previous file is copied to `dlprev.bin` in the same save directory and read back before updating. Allow at least 70 KB of free card space. Each update replaces this backup.

If a write fails, the updater tries to restore the verified backup. If recovery fails or power is lost during the write, restore `dlprev.bin` as `patch.bin` with a memory card manager before using Multiplayer. Never disconnect the USB drive running an OPL game.

For a host test from the repository root, run `cc -std=gnu99 -iquote include -I. tools/test-patchupdater.c -o build/updater-test` and `build/updater-test build/card/patch.bin`.
