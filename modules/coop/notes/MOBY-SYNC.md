# Moby replication rewrite

## Scope and status

### Experimental extension, 2026-11-29

The first Cheats-screen test exposed a wrong Extras callback match: it pushed
screen 0x17 (Stats), not 0x14 (Cheats). The pending constructor hook then remained
armed and intercepted a later normal Cheats visit. Open now calls the verified
GuiMenu_PushScreen directly with 0x14. Catacrom's registration table at 0x003b10e8
has MenuCheats_Start (0x005c2298) in entry 0x14; its Init calls CreateWidgets at
0x005c2ff8. Prefix-only function matches were insufficient evidence for callback
identity. The constructor hook now restores itself immediately after our one-row
construction, and an unrelated-screen timeout cancels an unconsumed request.
Focused C checks cover direct routing, immediate hook restoration and aborting
the wrong-screen path without modifying the normal cheat descriptor. Live
verification of the corrected route and both independent menu entries is pending.

The pause submenu Back action now preserves the original GuiSupport Show callback
at the call immediately after the native button-list call. Using the last row's
callback was incorrect when that row was Mod Menu and caused a reopen loop.
Both hooks are guarded and restored together. A focused C check covers returning
through Host Options to native cancel while Mod Menu occupies the last row.

`ui/cheats.c` reuses the actual native Cheats screen for Host Options. Only while
this screen is ours, its constructor builds one row through guarded temporary
row-count patches. The first native descriptor is backed up, given our callback
and restored on exit; the campaign cheat byte used during construction is restored
before the constructor returns. Native input and wrapped description assets remain
in use. No native campaign cheat is saved or toggled by our callback. Focused C
checks cover temporary limits, description, byte/descriptor restoration and hook
cleanup. NTSC-U Station/Catacrom addresses were matched against their overlays;
the native UI still needs a live check.

`moby/dropship.c` adds Catacrom class 0x205c to the existing actor registry.
Native updater 0x00489d60 initializes the ship through the 0x2090 actor-control
interface, then can disable its own updates; the separate controller updater
0x0048e750 drives flight through its locally bound actor at PVar+0x170.
The guest preserves initial native binding, then suppresses only a controller
whose linked ship is owned by the guest registry. No controller pointers or
scripts are transmitted. Enemy wakes still use the encounter adapter.

Discovery includes disabled dropships, whose departure/hiding is a critical
state, rather than only discovering still-flying actors. Disabled actors no
longer occupy movement batches. Focused C checks cover late binding to an
already-departed ship, linked-controller suppression, unrelated-controller
fallback and safe reset/slot reuse. Build and relocation checks pass; live
flight, animation, repeated ship reuse and mission progression remain unverified.

The first join-after-controller-expansion test exposed a transport capacity bug:
Online still had four persistent channel slots. Encounter, object, controller and
player channels filled them before the initial world snapshot, so the guest's
save-selection handoff waited indefinitely for host-session metadata. Online now
has eight slots for the seven Co-op channels plus one spare. This is an internal
capacity change; API and wire versions are unchanged. Install matching updated
Online binaries on both peers. A focused queue check must cover all seven
channels concurrently, event backpressure and independent receive consumption.

The first live Striker check found matching registry bindings and host health
updates, but guest model swaps were blocked by the multiplayer loaded-class
list. `striker.c` now validates the Cooperative class-index/model-pointer tables
used by native MB_SwapMasterFile (0x00268110 and 0x002675c0). Both peers' live
tables contain all four normal/Qwark models. Host firing behavior remains under
investigation; do not mark Striker combat verified.

GC_Wave's moby callback is a one-time initializer that disables itself. Wave
timers therefore apply through the module update, after native initialization,
rather than waiting for another moby callback or for its state to leave zero.

Host Options now has a module-owned Cheats page. The distance option sends a
flag in world snapshots and temporarily extends only separation-limit class
0x247b's PVar+0x00 radius. The native updater still clears its own warning/countdown
through its normal in-range path. Turning the cheat off restores the original
radius only for the same native lifetime and variable block. Focused C checks
cover role ownership, on/off restoration and slot reuse; gameplay remains pending.

The verified Blade Ball path now lives in `actor.c`; its presentation helpers are
shared with new normal/ghost/Qwark DZ Striker adapters. A torso is a separate
replicated actor, resolved through its local legs' PVar+0x5f0 link. Its wire
identity uses the parent's UID; its own native UID and generation still protect
local lifetime checks. Model variants use native MB_SwapMasterFile
(Catacrom 0x00544c78), preserving GetMobySkinBase's value for the old class.

`controllers.c` handles Catacrom wave-pylon 0x2402, objective marker 0x26eb and
GC_Wave 0x2112 scalar timers. Pylon completion runs the native states in order,
including linked-object cleanup and objective callbacks. Wave pointers, lists,
spawn masks and trigger latches stay local; encounter replay still owns wakes.

`lightning.c` observes the two native 0x2018 factories through their interface
table (0x00220c30). It sends world endpoints and effect lifetimes; the guest uses
native default-style effects and normal fade/cleanup. Custom style profiles and
owner pointers are not serialized. Endpoint positions are at
FXU_CubicLineEndPoint+0x10. Their +0x30 fields are not positions.

`cinematics.c` hooks Catacrom's cinematic-controller PlayNextQueuedMovie call,
scene continuation and three UpdateModeScene calls. Matching guest queues wait
for the host's selected scene. A guarded skip-decision instruction prevents
guest skips and replays host skips through native scene cleanup. There is no
network copying of scene frames, stream chunks or actor pointers. MPEG movies,
late connection during an existing scene, unmatched queues and starts outside
these traced call sites remain unsupported. This is start/skip coordination,
not frame-perfect timeline synchronization.

All extensions remain NTSC-U Catacrom prototypes. Build/relocation checks and
focused C checks cover actor binding/lifetime handling and scene hook ownership;
they do not establish live enemy, controller or cinematic correctness. Keep
their checklist rows unverified until gameplay checks pass. The earlier verified
Blade Ball checkpoint below remains separate.

Replace the generic snapshot experiment, rather than layering a second driver over it. Initial adapter: NTSC-U Catacrom Blade Balls (class 0x099c). Other enemies, pickups, vehicles and destructibles are deliberately outside this first adapter. The existing encounter code remains responsible only for replaying the host's native wake/spawn operations. It is not a second moby state replication backend.

The direct Online module remains the transport. This is a Guber-inspired object replication design, not a claim that Medius or native Guber events are running in campaign. No native netObject pointer is overwritten. Shared Co-op player, camera/HUD, menu and level-transition functionality remains separate.

## Verified native path

Sources: open Sarathos multiplayer EE dump, clean Catacrom Cooperative EE dump, local prototype decompilation, libdl and Horizon Survival. Prototype function names are hints, not proof; several functions have incomplete bodies or misleading names.

Sarathos:
- 0x0061c2b0: reserves a Guber identity, creates class event zero, writes new UID, class, pVar size and parent UID. Creation is an event, not a raw moby memory copy.
- 0x00611338: event creation writes object UID, origin client, event ID, timing and send destination into a pooled event.
- 0x006115a8: event post-update sends pending events through NetSendApplicationMessage (0x01e9e270), adding transport flag 0x40 (delivery critical), then clears send-pending. This does not establish ordering or reliability for our UDP transport.
- 0x006116a0: receive callback allocates and copies event header/payload, ignoring the local origin.
- 0x006114d8: eligible events move to the dispatch list after send/timing conditions; destination filtering occurs before dispatch.
- 0x00611718: dispatch resolves object UID through 0x005ce6e0 and calls its virtual event handler at vtable offset 0x14.
- GuberMoby HandleEvent dispatches to the moby class handler. SpawnInit obtains the class netUpdate callback. Ownership is explicit and native code also supports master migration; migration is excluded from this first two-peer adapter.

Survival mob.c:
- mobHandleEvent validates host/owner before dispatching spawn, destroy, damage, state, target and ownership events.
- mobSendStateUpdateUnreliable sends frequent position/state/target/path updates separately from reliable events.
- The guest applies class-specific state transitions, target references and rendering behavior. Gubers alone do not define enemy behavior.

## Catacrom findings

Native runtime candidates: class resolver 0x005661e0; get/create wrapper 0x00663cc8; event creation 0x00659640. Resolver/wrapper instruction paths were checked. Other candidates need full validation before they could be called.

Snapshot moby pool is 0x01b40740..0x01b74640, from globals 0x00222794 and 0x002227b0. Class tables resolved using the native resolver:
- Blade Ball 0x099c: table 0x003bf8f0, native update 0x00476340.
- Robot zombie 0x20f6: table 0x003bf570.
- DZ striker legs 0x2130: table 0x003bf5d0.
All three have stub GetGuberObject at 0x00539038 (jr ra / move v0,zero) and null class event handlers. Native Guber support is present but these enemy network behaviors are not implemented. Do not attach wrappers and assume replication will follow.

## Replacement design

- Host runs enemy AI, attacks, damage/death decisions and rewards. Guest does presentation only; no duplicate enemy decisions or rewards.
- Registry-owned IDs identify one lifetime. Epoch changes on session/map/mission reset. A recycled native UID/address is not the same replicated object.
- Acknowledged per-object create, critical-state and remove events persist until acknowledged; one missing enemy does not stall every other object.
- Guest binds create events to unambiguous local objects produced by native encounter replay. Do not fabricate native pVars, copy pointers, or guess constructors. An unavailable local object leaves its create unacknowledged for retry.
- Replaceable compact motion records share player packets. They cannot create objects or resurrect removed identities. Guest interpolation runs on its native update callback; animation decoding must also run there, never in packet receipt.
- Dedicated object event channel is the fourth Online channel after player, world and encounter. Keep those responsibilities distinct. Do not add a parallel native Guber dispatcher.
- Old snapshot magic/layout is rejected. Both peers must install matching Co-op builds.

## Validation before expansion

Compile/relocation checks and protocol model checks first. Then: one Blade Ball, host wake, pursuit/attack presentation, host and guest weapon hits as observed by host, host death/removal, repeated spawn lifetimes, disconnect/reset and level transition. Only expand class adapters after that passes. Packet loss, reordering and delayed local binding must not resurrect objects or block unrelated IDs. Full guest hit validation and native class-specific effects require additional inspection; do not claim them from transform synchronization.

## First implementation checkpoint

Implemented in objects.c plus the single bladeball.c adapter. The previous generic object loop/protocol is removed. Four 28-byte motion records fit the existing 128-byte player payload. Critical 64-byte events use a separate channel with sendEvent backpressure (Online API 3) and per-object revision acknowledgements/retries. A session sync handshake replaces the global all-enemies baseline barrier. Registry capacity is 128 lifetimes per mission; IDs are not recycled within that epoch. Exhaustion currently stops discovery rather than risking identity reuse.

Host model checks passed against the actual C backend/adapter: missing/delayed binding, multiple IDs, critical revision acknowledgements, native slot reuse, invalid floats, cross-epoch rejection, duplicate create/state/remove messages, per-object motion sequence checks, interpolation, tombstones and callback ownership. Online queue checks cover channel fairness, busy RPC retention, per-channel reordering and event backpressure. NTSC-U Online and all four Co-op build/relocation checks passed. These are not live gameplay results; only NTSC-U Catacrom is enabled.

The first live test must isolate Blade Balls. Do not expand to zombie/striker adapters or native Guber transport until the new path's creation, animation/pursuit, removal and reset behavior is verified. Normal player-input replication remains how the host simulates guest weapon actions; independent guest hit requests and complete projectile/effect replication are not implemented here.

## Guest update-distance finding

The slideshow report was reproduced with regular incoming motion (roughly 30 player packets per second). Registry targets changed while the active guest mobys stayed at their previous positions. Temporary callback instrumentation, restored immediately afterward, showed callbacks for the dead Blade Balls but not the active ones. Increasing only the active replicas' native updateDist byte at 0x30 from 64 to 255 caused their positions to follow the received targets. Native distance culling was preventing the replica callback from reaching presentation; increasing packet rate would not fix this.

Binding now saves updateDist and sets it to 255 for the replicated lifetime. Reset restores the original distance only while this module still owns that exact lifetime and callback. The actual C model checks cover setting/restoring distance and leaving another callback owner's settings alone. NTSC-U build and relocation comparison passed. Visual animation quality still needs user confirmation; this measurement proves position application, not complete combat replication.

The follow-up live check found all three active identities bound with matching positions, but guest mode 0x0570 retained no-animation (0x40), whereas host mode 0x5530 did not. Both had the same model, 23 joints, scale and bangles. Clearing only that flag on the running guest made animation frames advance (for example 28.5 to 31.5 on one replica), instead of remaining frozen. Presentation now follows the host's no-animation bit; reset restores the original bit alongside the update-enable bits. Do not copy all mode flags: damage decisions remain host-owned.

## Striker visibility and motion queue follow-up

Live Catacrom inspection found disabled Striker legs with still-visible child torsos.
Host capture now derives child hiding from the tracked parent's lifetime and native
torso link. It does not identify children by UID zero alone. Hiding is reversible
when that parent becomes active again.

Motion batches previously advanced on a timer even while the input channel remained
queued. Same-channel coalescing could discard entire actor subsets before transport
submission. Online API 4 exposes sendPending; Co-op retains and refreshes the same
batch until submission before rotating to other actors. This is queue fairness,
not UDP delivery acknowledgement. Actual-source model checks and NTSC-U builds
passed; fresh visual verification remains pending.

The following live sample still measured only about three motion-sequence changes
per actor per second (24 changes in eight seconds across ten visible records).
All intervals were clamped to 150 ms, leaving visible holds between samples.
The next build uses Online API 5's two-to-one movement priority without changing
the Online wire protocol or its 256-byte RPC buffers. Co-op uses the existing
224-byte payload capacity for up to five motion records, keeps Striker parts in
the same batch, and skips hidden/dormant parts. Interpolation can cover up to
400 ms and starts from the current displayed pose. Critical health/state events
no longer snap that pose to a motion target. This is still pending live comparison.

Projectile presentation now lives in moby/projectiles.c. Traced Catacrom factories
are generic bolts at 0x003d7ae8 (class 0x1b35) and mounted-turret shots at 0x004ba3c8
(class 0x1b79). The wrappers preserve the original EE scalar/vector ABI and host
return values. A 64-event FIFO sends up to three events per 220-byte batch over
the eighth Online channel; batches are retained and acknowledged, with duplicate
sequences ignored. Guest replay uses local emitter lookup and zero native damage.
Stable guest constructor data remains owned until its native projectile is gone;
reset destroys only matching guest projectile lifetimes before releasing it.
The separate Landstalker shell factory/class 0x2052 is not covered. Do not claim
every 70 mm variant is verified until the user's firing turret is identified.

Actual-source model checks cover queue retention, parent hiding, movement-priority
fairness, firing batch ACK/deduplication, zero guest damage arguments, invalid
owner/nonfinite coordinate rejection, constructor-data lifetime and cleanup. Cheat
checks cover two independent native rows, descriptor/cheat-byte restoration,
both-player healing, guest host-option following, OFF behavior and death handling.
NTSC-U build and relocation checks passed; native gameplay remains a separate check.

## Regular player flinch

Live sampling confirmed guest health followed host damage (202 to 192 to 182), but its hudHealthTimer remained zero. Shared health changes now reveal the HUD as native Inc/DecHitPoints do. Reaction replication is separate: the host samples native GET_HIT state entry every module update and retains a per-player counter in repeated world snapshots. The world protocol magic changed; install matching builds on both peers. A new epoch establishes a baseline without replaying historical hits.

The guest consumes each counter once and enters GET_HIT through the already verified native InitBodyState, during the existing pre-draw player pass. Native HeroInitBodyState case 0x16 performs animation, hit sound and actuator feedback. It also reads collDamage and can decrement HP, so the replay clears that transient index to 255 before calling it; health remains host-authoritative. Dead players and pause/menu states are excluded. This first pass supports regular GET_HIT only, not electric, flattened, vehicle or other special reactions; exact host knockback direction is not replicated yet.

Actual C helper checks passed for hit-state edges, duplicate suppression, epoch baselines, unchanged HP, collision-index clearing, death priority and pause exclusion. NTSC-U build/relocation checks passed. Native hit sound/animation/controller feedback still need the restarted gameplay test.

## Inactive guest leftovers

After the flinch test, live inspection found UID 758 and 876 unregistered on both peers. On the host they were state 15, mode 0x0577, collision off, at Z=506 outside play. Guest copies were also state 15 and collision off, but mode 0x0575 and still at their previous playable spawn positions with frozen animations. This is not proof that another object destroyed them; it demonstrates an inactive lifetime missed by per-frame active-object discovery.

The existing encounter wake hook now notifies the object registry immediately after native host wake setup, before a later wave/update can disable it. Discovery remains as a fallback; duplicate notifications do not allocate another identity. Guest presentation hides host-disabled instances (both disabled/no-update bits set) and restores visibility if the same tracked lifetime becomes active. Critical mode changes include the no-animation bit too. Model checks cover an explicitly awakened already-disabled instance, duplicate notification and inactive/active visibility. A fresh session is required to verify this handoff; a previous session's missing registry history cannot be reconstructed by this source change.

## Tested checkpoint — 2026-11-22

The user confirmed attack animations on the guest, improved regular hit reactions, additional synchronized kills, and successful cleanup after both emulators restarted with the latest build. This checkpoint is NTSC-U Catacrom with two PCSX2 peers. It does not establish support for the other enemy classes, regions, full effects, special reactions or exact knockback direction. Earlier sections retain the investigation sequence; their pending-test statements are superseded only for these confirmed checks.
