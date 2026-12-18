# Editor placement: stale snap pair after same-boundary wheel rotation (1.163)

Status: cause read from decompile **2026-12-18 [code]**; reproduced in play by the user **[game]**. Not fixed. Addresses are 1.163, image base `0x140000000`.

Question: why can a part be rotated and placed so that it is visibly floating yet remains part of the ship, without a crash?

Short answer: the editor caches a validated slot pair in globals across input passes; wheel rotation happens after the per-frame snap validation and never invalidates the cache; the next frame's left-click input is dispatched before the next snap validation and `Body_TryAttachBodies` attaches the cached slot pointers without any geometry check. The result is a valid Frame child + paired slot links at a non-coincident position.

## Frame/input order [code]

`SomethingInputTask` `0x14018dbf0` does, in order:

1. Poll HGE events (`HGE vtable +0x2c0` -> `Input_GetEvent 0x1401737e0`). Event types (`Input_PushEvent 0x140173910`): 1 keydown, 2 keyup, 3 mouse button down, 4 mouse button up, 5 mouse move, 6 wheel.
2. `Input_HandleMouseMove 0x140187260` (runs its body when input-state `+0x58 == 1`, mouse mode). For each object in the held list `0x1439e9408` it calls vtable `+0x138(obj, inputState, delta)` to move it by the accumulated delta; then (in the editor) calls `Editor_AttachPartsInRange 0x1400bc5c0` -> `Editor_MergeBodiesAtCursor 0x1400c12a0`.
3. Wheel handling when input-state `+0x90 != 0`: picks `g_pHeldShipPart` (`0x1403c0d88`) if non-null else `g_pHighlightedGuiElement` (`0x1403c0d58`), calls its vtable `+0x2b0` (`Body` implementation `0x140018fa0` always returns 0), and if that returns 0 calls `Editor_HandleZoomWheel 0x1400bc5e0`.

Mouse buttons: `Input_PushEvent` type 3 is button down with key/button code 1=left, 2=right; type 4 is button up with the same code. Type 3 only sets per-button state/overlay flags (`+0xa8` left, `+0xa9` right) and calls HIDS update; type 4 calls `HIDS_SetActive 0x14018d760` / the direct twin, which for an active button flag calls `Map_HandleMouseInput 0x140186ad0` with **mouseEvent = button code (1 left, 2 right)**. `Map_HandleMouseInput` calls `Editor_MouseButtonHandler 0x1400bbbf0(gui, mouseEvent)`. The decompiler comments saying `mouseEvent` 1=down, 2=up are wrong: 1 = left click (on release), 2 = right click. Left click (`1`) is the placement path; right click (`2`) is cancel/park.

So **click input is dispatched in the event loop, before that frame's `Input_HandleMouseMove`/snap pass and before wheel handling**. Rotation is applied at the tail of the frame that polled the wheel event, after the snap pass.

## Cached pair and validation [code]

Globals:

| Address | Meaning |
|---|---|
| `0x1403ef380` | target/scene `Slot*` |
| `0x1403ef388` | held-part `Slot*` |

Only `Editor_MergeBodiesAtCursor 0x1400c12a0` writes them (clears both at entry with `MOVDQU [0x1403ef380], XMM0` at `0x1400c12eb`; writes them on success at `0x1400c1e38`/`0x1400c1e3f`). Readers: `Editor_AttachPartToBody 0x1400c0b40` (`0x1400c0b56`/`0x1400c0b5d`) and `Editor_MouseButtonHandler` (`0x1400bc02e`, the `!= 0` placement gate).

`Editor_MergeBodiesAtCursor` is the only geometry/compatibility validator:

- iterates slots from HUD-initialized bodies (`0x143faa668` vector, filled per frame by `Body_UpdateHudMarkers 0x14002d7b0`) vs held-list slots (`0x1439e9408` list, built by `Body_PickUpForDrag 0x140185ff0`),
- both slots free/unpaired (`slot+0x58 == 0`), different owning-body ids (`slot+0x78`),
- type-mask superset rule (`(scene.m_type & held.m_type) == held.m_type` at `0x1400c1667..679`) and master/slave compatibility (`slot+0x84` is_master, `slot+0x85` is_slave),
- world-space slot distance `< 1.0` (slot local pos `+0x48/+0x4c` transformed through owner vtable `+0xe8`),
- moves the held subtree by the world delta so the two slots coincide (`setXposYpos`), checks each moved subtree body's overlap via vtable `+0x1b0`, and requires `Body_CheckAllPartsWithinRange 0x1400c0e50` for bodies with meta bit 41 or fuel/ammo containers; on rejection moves the subtree back,
- on success leaves the held part snapped and writes the two `Slot*` to `0x1403ef380/388`.

Wheel rotation path:

- `Editor_HandleZoomWheel 0x1400bc5e0`: if held part non-null and not scaling (the Ctrl/Shift menu branch scales instead), reads `edRotate` (`Body+0xa28`), calls `Editor_FitZoomToCreature(1)`, gets `pivot = Gui_GetHoveredElementScreenPos` (`0x140188b50`, uses `g_pHoveredGuiElement`), calls `Shipyard_RotatePart 0x1400bdad0(part, round(wheel)*pi/2*edRotate, pivot)`, undoes the zoom, then calls `Editor_RebuildGlobalLinkLists 0x14018c320`.
- `Shipyard_RotatePart 0x1400bdad0`: for a lone part, normalizes the angle, rotates its position around `pivot` with `Vec2_RotateAround`, `setXposYpos`, `Body_SetAngle`. A held part with children or joints skips the subtree transform branch (`else if ((IsInEditor == false) || (g_pHeldShipPart == NULL))`), so only a lone part (or a non-held subtree outside the editor) is rotated.
- `Editor_RebuildGlobalLinkLists 0x14018c320` rebuilds preview/candidate link trees: classes 1..3 call body vtable `+0x278` over the body array, fuel/ammo containers add `Editor_BuildSnapGraph`, and classes 4..6 call `Frame_BuildLinkList`. It does **not** clear or recompute `0x1403ef380/388`.

## The race window [code]

1. Frame N: merge pass validates the pre-rotation pair P = `(sceneSlot, heldSlot)`, snaps the held part so the slots coincide, stores P in `0x1403ef380/388`.
2. Frame N, tail: wheel delta rotates the held part around the cursor pivot; angle and position change. P is now stale; globals still non-null.
3. Frame N+1, head (HGE event loop): left-button release -> `Map_HandleMouseInput(..., 1)` -> `Editor_MouseButtonHandler(..., 1)` sees `0x1403ef380 != 0`, so it calls `Editor_AttachPartToBody 0x1400c0b40` -> `Body_TryAttachBodies 0x1402dbb20` with the stale `Slot*` P.
4. Frame N+1, later: `Editor_MergeBodiesAtCursor` clears the globals and would reject the rotated part (no valid pair); too late.

Window is one frame boundary: the release event must be polled in frame N+1 (before its merge pass). If wheel and release are polled in the same frame, release is handled before rotation (uses frame N-1's pair; normal placement, rotation then hits the newly picked copy). If release is frame N+2, frame N+1's merge already cleared/recomputed the pair (unconnectable -> globals 0 -> click ignored; still connectable -> normal pair). This matches the user's "frame-perfect" observation: it spans two consecutive frames, not one.

Symmetric-coupling observation: the glitch is only visible when the post-rotation orientation has no connectable slot pair; with 4-fold symmetric coupling layouts the rotated part stays effectively connectable/self-similar, so the normal path masks it. [game/code]

## Attach with stale slots, no crash [code]

Forewarning: Ghidra signatures say `Body *this, Body *other` for `Body_TryAttachBodies 0x1402dbb20` and `Body_TryPairWith 0x1402dca50`, but the arguments are **`Slot*`**. Slot layout used (runtime slot `0xc0`): local pos `+0x48/+0x4c`; far-part/m_block Link `+0x50..+0x60` (node `+0x58`); owning-body m_master Link `+0x70/+0x78`; `m_bind` uint `+0x80`; `is_master` byte `+0x84`; `is_slave` byte `+0x85`; `m_type` qword `+0xb8`.

`Editor_MouseButtonHandler(...,1)`:

- `0x1403ef380 == 0` and held part non-null -> return (normal rejected placement); the same branch also early-returns for tool modes 7/8 and falls back to selection when no part is held.
- non-null and held part non-null -> in constructor/editor mode (with `DAT_1439e92cb` set and stats category != 0x40) the handler first makes a fresh held copy with `CopyObject(held)`. Then it calls `Editor_AttachPartToBody 0x1400c0b40` (owner bodies from `slot+0x70`; `MDL_FERMA2X2_01` + `MDL_FIGHTER_01` meta special case; optional skirmish mass gate; calls `Body_TryAttachBodies(0x1403ef380, 0x1403ef388, 0, 1)`; screwdriver sound; link/stats update; `Ship_RebuildAfterPartEdit(rootFrame,1)` when the master is a Frame). On success the handler positions the fresh copy like the attached part, links it to `Level_m_world`, calls `Body_PickUpForDrag(gui, copy, 0)`, then `Editor_RebuildGlobalLinkLists` and `Ship_RebuildAfterPartEdit(root,1)`.

`Body_TryAttachBodies 0x1402dbb20` takes two `Slot*` and checks only metadata:

- rejects `other == NULL`, `other+0x58 != 0` (slot already linked), `Body_IsMountedOrPaired(other)`, `(slotA.m_type & slotB.m_type) == 0` (at `0x1402dbbaa`), either owning body from `slot+0x70` null, or both owning bodies having `Body+0xb8 != 0`.
- **No** distance/position check, **no** superset check, **no** master/slave check (`+0x84/+0x85` are not read here). The stale pair already passed all of those pre-rotation, so it passes here too.
- If either slot lacks TYPE2 (`0x2` joint bit): rigid branch. If no Frame master is present, allocates a `Frame` (class `0x1f`, size `0xa58`, `Frame_Constructor`) positioned at the owning body's world position and attaches it to `parent` (`Level_m_world` when the caller passes NULL), then collects/reparents the held body subtree under it; already-paired pairs may recurse.
- If both have TYPE2: T9 (`0x100`) on both -> revolute hinge joint with angle limits plus a second distance joint; else T8 (`0x80`) on both -> motor revolute joint (`motorEnable=1`, `motorTorque=100`, speed 0); else no joint is created. Then the pairing block runs.
- Pairing block: `SetLink` the slots' far-part links to each other's owning bodies (slot `+0x58` etc.) and write `m_bind (+0x80) = slotA.m_type & slotB.m_type` into both slots. See [slot couplings](slot-couplings.md) for the full type-bit decision tree.

Consequences:

- All pointers/objects/links are valid; the Frame child list, slot link graph and `m_bind` are consistent. There is no invalid pointer or orphan Frame, hence no crash.
- The only broken invariant is geometric: the two paired slots are no longer at the same position. Nothing asserts or rechecks it.
- The part counts as part of the ship because connectivity is graph-based: `Frame` child + slot far-part links, and breakup (`BreakUpFrame 0x14011d3e0`) flood-fills through slot links with `slot.m_type & 1` and (`slot.m_type & 2 == 0` or `slot.m_bind & 0x40 != 0`) (the same rule as [slot couplings](slot-couplings.md)). It moves with the frame and is in stats/mass. The normal "remove a middle block splits an assembly" case is that same graph flood fill cutting links; nothing was cut here.

## Fix directions (not applied)

- Clean: drop the cross-frame authority of `0x1403ef380/388`; evaluate snap as a pure/transactional function at click time (current held subtree + scene), pass the pair explicitly, and use the same evaluator for preview. Or revalidate the cached pair (slot pointers still selected, compatible, current transforms still adjacent) in the click path.
- Minimal hotfix: in `Editor_HandleZoomWheel`, after `Shipyard_RotatePart`, recompute the snap result (or at least clear `0x1403ef380/388`); recomputing keeps valid post-rotation placements working. Clearing alone can drop one frame of valid placement.
- Do NOT add editor snap/distance/type-superset checks to `Body_TryAttachBodies`: it is shared by design load/create, shipworks auto-repair and joint creation.

## Open / not checked

- 1.151 addresses and whether the same input/frame ordering holds there.
- Whether saving/reloading a ship with the floating paired slot preserves the state (serializer writes part positions and slot fields; load path not traced).
- TYPE2/TYPE8/TYPE9 stale-pair cases (joint branch computes anchors from slot positions; possible extra distance joint/edge cases) not played.
- No live probe/log was run for exact frame counts; timing is from the decompiled `SomethingInputTask` order + user's in-play reproduction.
