# Deadlocked address evidence

## Retail memory-card experiment

`make patch-file` builds `build/card/patch.bin` for the four retail 1.00 regions
with HostFS and USB. Prototype builds are excluded. The image stores one
loader plus byte differences for the HostFS, OPL and expanded links.
After the low copy is installed, the expanded path reconstructs its image
in the consumed card buffer. This does not allocate a second low image.

| Region | ParsePatch pointer | Disc path | Multiplayer exit call |
|---|---|---|---|
| NTSC-U | `0x0021dd70` | `0x00171830` | `0x005c84c0` |
| PAL | `0x0021ddf8` | `0x001718b0` | `0x005c9760` |
| NTSC-J / NTSC-K | `0x00238578` | `0x001717b0` | `0x005e3138` |

The retail ParsePatch load identifies the layout. The Asian layouts use
the disc serial to select the regional module suffix. Use `modmenu campaign,local`
for the main menu, campaign and Local Play. Outside NTSC-U, requirement
prompts depend on the regional Mod Menu. The built-in fallback renderer uses NTSC-U graphics tables.
These addresses were checked against retail dumps. Validate each region
in-game before distribution.

Use the usual modules and configuration under `host0:dl` or `mass:/dl`.
The 32 MiB card build supports campaign and Local Play. The mod-loader PNACH takes
priority when both are enabled at startup. The card bootstrap checks the
version 1 discovery header at `0x000a0000` before selecting any destination.
Card builds mark offset `0x10` with `0x43415244`. An existing PNACH leaves
it zero and reapplies its Multiplayer hook each frame. No USB drivers are included. Test on a separate copy of a
working Deadlocked memory card. Replace only `BASCUS-97465RATCHET/patch.bin`
on the copy with PCSX2 closed. A partial save folder without the network
and game saves failed to load the patch in testing.

The retail card reader at `0x004691f0` accepts up to 65,536 bytes.
`ParsePatch` at `0x00157888` selects the level mask and invokes
`unpackbuff` at `0x00157738`. The input pointer at `0x0021dd70` points
to `0x01dff000` on the tested build. The file keeps Patch Creator's
level filter and uses an eight-byte entry record. The bootstrap at file
offset `0x80` consumes the RAM copy once and checks the destination before
copying. The first resident update clears the matching temporary image.

The card build falls back to `0x000d0000`. For a 32 MiB HostFS build with
no OPL signature, it uses the original `0x000a0000` base if all 192 KiB
below the fallback are zero. The normal module pool starts at the next
64-byte boundary after the loader.
HostFS is a build setting, not a hardware identification check.
The loader checks the magic words, game ID
and module storage bounds in [OPL's EE configuration](https://github.com/ps2homebrew/Open-PS2-Loader/blob/master/ee_core/include/coreconfig.h).
When OPL storage ends at or below `0x000c8000` and the next 32 KiB through
`0x000cffff` are clear, the loader starts at `0x000c8000`. This moves the
module pool down by 32 KiB. Otherwise the default applies.
If recognized OPL storage extends above `0x000d0000`, startup stops.
Occupied destinations are rejected. The OPL checks were tested with simulated
OPL layouts in PCSX2. Physical hardware remains unverified.
The optional exception handler is disabled.

On compatible 128 MiB PCSX2, the temporary low image checks BIOS support,
then installs a separately linked loader at `0x07ff0000` and clears its
low copy. The module pool runs from `0x02000000` through `0x07feffff`.
Returning to boot replaces the game hook but preserves the expanded images.
The next card load checks the resident code, state and pool bounds before
reattaching the hook. The loader refreshes module lifecycle callbacks without
rereading the list or repeating module initialization. Restart emulation
to change the module list. Expanded mode honors campaign, Local Play and
Online Play contexts in `modules.txt`.

The regional Multiplayer menu call
leads to the retail shutdown wrapper. Campaign quit bypasses that menu
call, so campaign also hooks the wrapper's final jump at `0x0012da18`.
Only the regional disc filename goes through the loader. Other paths
use the original LoadExecPS2. The loader uses SifLoadElf
and ExecPS2 to run the original disc ELF. The US and PAL decompressor exit
at `0x00800134` reconnects the campaign wrapper at `0x001399e0` after
checking the original instructions. Direct-entry retail ELFs use the same
check immediately after SifLoadElf. No persistent kernel interrupt hook
or emulator cheat is installed. The initial cold boot still requires a
visit to Multiplayer. Enable `modmenu campaign,local` for L3 + R3 on return.

On 32 MiB the game clears low memory after unpacking and before its first
campaign sync. Once decompression finishes, the loader borrows the spent
unpacker workspace at `0x00808000` for a one-shot restore routine and
`0x00810000` for a snapshot through the last module. The first sync checks
that the destination words are zero or unchanged before restoring the
snapshot and switching to the campaign entry. A conflict leaves the retail
sync in place. The game can reuse the workspace for video afterward.
Reentering Multiplayer checks the resident table and campaign entry before
reattaching. Online teardown also restores the campaign and menu-exit hooks.

In low memory, the profile screen (0x10e), online main menu (0x12c) or a live connection
at `0x001af91c` on NTSC-U initiates teardown. The wrapper runs deactivation in reverse
order, clears allocated module images and restores the native entry.
Retail memset at `0x0011a518` clears the loader and returns directly to
`0x00138d7c` with the original frame. Restart to use the loader again.
Modules must release their own hooks and finish outstanding I/O before
deactivation returns. This mechanism cannot unload arbitrary resident IOP
drivers or undo unregistered changes made by third-party modules.

Verified with a RAM-fed patch and simulated profile menu in isolated PCSX2.
Physical card loading, OPL and a real Horizon handoff remain unverified.

## Standard PNACH build

The four retail `rac4.boot.<region>.v100.retail.core.0001.bin` files share the
resident SDK at base `0x0011a180`. Ghidra's `DL_Retail_BootELF_974.65.elf`
identifies sceOpen, sceClose, sceRead, FlushCache, and sceGsSyncV by name.
The FlushCache syscall sequence anchors the extracted core mapping.

| Function | Address | First word |
|---|---|---|
| printf (both libraries) | 0x0011d5d8 | 0x27bdff70 |
| sceOpen | 0x0012b338 | 0x27bdfeb0 |
| sceClose | 0x0012b5c8 | 0x27bdff60 |
| sceRead | 0x0012b980 | 0x27bdff20 |
| FlushCache | 0x00126e20 | 0x24030064 |

The loader wraps the sync entries at `0x001399e0` (campaign) and
`0x00138d70` (multiplayer). The displaced prologues are `addiu sp,sp,-64` /
`sd s1,16(sp)` and `addiu sp,sp,-32` / `sd s0,0(sp)`, respectively.
Each trampoline replays that prologue, runs the original function, then updates
modules. This preserves drawing timing while leaving Horizon's return hook at
`0x00138dfc` intact. PNACH templates check nearby original instructions before
installing either entry wrapper.

After an NTSC-U Horizon logout, the patch can leave its map callbacks installed.
Map Loader recognizes the first 64 callback bytes using the hashes in
`horizonHooks` and replaces those calls only in confirmed Local Play. It also
restores the loading-screen return, mode-name copy, and map-initialization call
when their known Horizon callbacks match. Retail return instructions at
`0x00706c74` (menus) and `0x0062e524` (game) were checked in extracted code5.
Unknown patch builds are left intact. Online execution never reclaims these hooks.

The five SDK signatures above and both entry prologues were compared against
all four extracted retail cores. No regional entry addresses were inferred.
Runtime mode filtering selects one wrapper; unknown level IDs defer updates.

| Region | Current level global (librac4/include/game.h) |
|---|---|
| NTSC-U | 0x0021de10 |
| PAL | 0x0021de98 |
| NTSC-J / NTSC-K | 0x00238618 |

Level IDs come from `RAC Levels/rac-defs.json`, game 4: boot menu -1;
campaign planets 1 through 15 (sparse), co-op +20, multiplayer lobby 39,
multiplayer planets +40 and splitscreen +60. Level 0 is the multiplayer
front-end/staging state. The adapter enumerates known IDs and checks native
menu/connection state before assigning Local Play or online contexts.

The available libdl is NTSC-U only. Loader/library-free builds cover all four
regions; builds and matching core signatures do not establish complete runtime
support. NTSC-U Local Play tests cover menu/input, map scanning, custom/retail
starts and hops, reloads, mode presets, HUD, minimaps and loading backgrounds.
Mod Menu uses direct regional bindings independently of libdl. The four
frontend drawing and sound functions match the retail multiplayer menu
overlays. The gameplay functions and pause call match all 22 multiplayer
and split-screen overlays per region. The PAL multiplayer menu ID lives
at `0x003434b8`, as observed on Gladiator. The campaign UI address
`0x00343538` holds a pointer on that screen.

## Campaign Mod Menu

librac4's `vaDrawTextFunc`, `vaGetTextWidthFunc` and `vaDrawBoxFunc` tables
resolve the native renderer per region and planet. Mod Menu's `campaign.h`
uses `VariableAddress_t` for graphics-chain submission, the pause-button
function, Continue callback and its call site. Co-op IDs resolve to the
corresponding campaign planet.

The renderer and pause routines were matched against all 100 extracted retail
boot/campaign/co-op layouts across NTSC-U, PAL, NTSC-J and NTSC-K. Co-op routines
match their campaign counterparts. Runtime checks require the renderer's
expected entry instructions and the original pause call before installation.
Campaign updates/drawing run before `VU1_sendChain`, while its packet buffer
is still writable; the resident sync hook only installs this regional hook.
The native campaign pause renderer stays active underneath the menu. Cleanup
restores only hooks still owned by Mod Menu. Regional builds and
relocation checks pass; live testing is tracked separately from these matches.

The resident player-one controller fallback was verified from native
`InitPadRing(NULL)` references in the same overlays: `0x001ee600` (NTSC-U),
`0x001ee680` (PAL), and `0x00208e40` (NTSC-J/K). librac4 uses these when the
current player-pad pointer is absent, including campaign pause/front-end UI.
Its Make rules pass each region's `EE_DEFS` to C/C++ and preprocessed assembly;
otherwise regional archives silently retain NTSC-U resolver/controller code.

Live campaign checks cover menu drawing, closing and input isolation in
NTSC-U and PAL, plus drawing and Triangle-to-close in NTSC-J. Other planets
and co-op were checked against extracted code, not played through. NTSC-K
has matching address evidence and a passing build, but no live disc test.

## Forge mode presets (NTSC-U)

The live resident `nwSetGameSetupFlagsForGameType(int)` routine is at
`0x001608d0`, beginning with `0x27bdfff0`. Its call at `0x001608dc` targets
`0x00160870`, which copies the 88-byte default setup at `0x00173840` to
`0x001737e8`. The following switch handles native modes 0 through 4 and applies
their objective/spawn flags. Its CQ and CTF cases match the decompiled routine
in `deadlocked-proto-decomp/game_dl/network/nwObjects.cpp`.

Map Loader uses this preset when a mailbox request changes the mode, transfers
its game flags into libdl's active `GameOptions`, and synchronizes the resident
setup before loading. These addresses have not been verified for other regions.

NTSC-U Local Play staging's active object is at `*(u32*)0x011c70c8`, matching
`*(u32*)0x011c7108` when that screen is active. Its map-name and game-mode child
pointers are at `0xb0` and `0xb4`; each owns inline text at `0x60`. Live staging
reads identified these as the current retail map name and "Conquest" respectively.

## Forge boot shortcut (NTSC-U)

The native boot flags are the byte at `0x0021de69`, lobby target at
`0x0021de80`, and skip-intro word at `0x0021edbc`. Startup resets the lobby target,
so setting `eNWLobbyInitToDebug` alone does not reach Local Play staging.

The multiplayer menu's Local Play branch at `0x0074a4dc` requests menu `0x17`.
Create Game's submit branch at `0x00743c64` calls `0x00743da0` with its screen
object, then requests staging menu `0x19`. The submit routine begins with
`0x27bdffb0` and initializes the local roster, rules and map through the native
network setup calls. Forge follows this path once after boot; it does not
initialize an online connection or start the game. Other regions are unverified.

For an explicit PINE request after startup, native `BootMain_CMDMultiCB` is at
`0x004a20c8` (`0x27bdfff0` entry, `0x0c126c68` at +`0x10`). It selects the
Multiplayer route through the boot GUI. Player zero's boot GUI record is at
`0x00306dc0`: active byte +`0x00`, screen ID +`0x04`; BootMain is screen 32.
The visible boot menu can use level 1 with mission -1 (`0x001711a8`), so level
-1 alone is insufficient to identify it. Command 1 requires this active screen,
checks the callback signature, and reports completion after native staging opens.

## USB storage on retail memory-card builds

All four retail core1 dumps share the heap, SIF DMA, cache writeback and IOP module loading entry points checked by `massDriverReady`. Differences in the SDK routines are regional data references. The game executes its own copy of each function. The loader probes HostFS first and skips driver installation when the USB module list is already readable.

The card embeds the compressed Horizon `misc/usbhdfsd.irx` at offset `0xa800`. Run `python tools/test-card.py` after `make patch-file` to validate the three alternate links and the unpacked driver. These checks do not establish physical console compatibility.
