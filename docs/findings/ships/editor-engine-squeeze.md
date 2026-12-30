# Editor engine squeeze and triangular-ferma 3x2 exploit (1.163)

Status: cause read 2026-12-30 [code]; reproduced in play [game]; fixed by `hf_no_squeeze` v0.1.0
(probe12), play-checked 2026-12-30 ("works, nice.") [game]; public release
https://github.com/Duumvir-hf/hf-no-squeeze/releases/tag/v0.1.0. Addresses are 1.163, image base
`0x140000000`. 1.151 not ported.

Related: [editor-snap-attach-stale-pair.md](editor-snap-attach-stale-pair.md),
[slot-couplings.md](slot-couplings.md), `hf_multi_joint/docs/DESIGN.md`,
`hf_no_squeeze/docs/DESIGN.md`.

## Short version

Two independent holes let two medium modules overlap in one editor footprint:

1. **Layer gap in the placement overlap check.** The editor rejects overlapping bodies only when
   `(m_layer_a & m_layer_b) != 0`. Vanilla gimballed engines are layer `4` and internal modules
   (fuel/ammo/generator/quarters) are layer `2`; `4 & 2 == 0`, so their polygons are never
   compared. Cannons have layer `6` (`2|4`), which is why the exploit needs a gimballed engine
   rather than a gun.
2. **No post-delete / held-subtree validation.** `Shift+LMB` selects a hull block and DEL kills
   the selection through `Editor_HandleEscapeKey` -> `Editor_DeleteAllParts` without detaching the
   fuel/ammo `MODUL` bodies that occupy its slots; the merge check only runs
   `Body_CheckAllPartsWithinRange` on the two bodies owning the snapped slot pair. And the final
   click uses `Editor_AttachPartToBody` without re-running the merge overlap check.

The triangular `MDL_FERMA2X2_04` / `MDL_HARD2X2_04` exploit is the same layer gap applied to two
ferma parts whose 2x2 bounding squares overlap by one cell (`3.571`) while their triangular
meshes do not intersect.

## Placement overlap chain (1.163)

- `Editor_MergeBodiesAtCursor 0x1400c12a0` validates each candidate slot pair, moves the held
  subtree to the candidate snap position, then calls `vtable+0x1b0` on every moved body:
  call at `0x1400c1a16` is `FF 90 B0 01 00 00` (`CALL qword ptr [RAX+0x1b0]`), with
  `RCX = moved Body*`, `EDX = 1` (mask), `R8B = 1` (layerFlag). Any non-null return reverts the
  candidate pair.
- `vtable+0x1b0` = `Body_FindNearestPartInRange 0x14004a560`. It:
  - walks the flat body array `0x143a33c90`, count `u32` at `0x143a51150` (cap 15000);
  - skips self, the master Frame (`this+0x88` if code&0x1f==0x1f), inactive nodes
    (`state` `+0x48 < 2`, same as `vtable+0x78` `Node_IsStateActive 0x140005e60`), non-body code
    (`+0x28 & 0xf != 0xf`);
  - skips candidates with the same owner: `candidate.owner.node (+0xb8) != 0 &&
    candidate.owner.id (+0xc0) == this.owner.id (+0xc0)`;
  - circle prefilter: distance between world-transformed centers (`+0x210`, virtual `+0xe8`)
    <= `this.radius (+0x20c) + candidate.radius (+0x20c)`;
  - layer test: `(this.m_layer (+0x1f0) & candidate.m_layer (+0x1f0)) != 0`;
  - Frames (`code&0x1f==0x1f`) are expanded through the children list at `+0x100`; a candidate is
    accepted if `vtable+0x1b8` (`Body_ShapeDistance 0x14004a2f0`) returns true.
- `Body_ShapeDistance` requires both `Body+0x168 b2f` fixtures and both `b2Body`s; it reconstructs
  both fixture polygons in world space and returns true when `Physics_ShapeDistance 0x140318920`
  finds separation `< 1.1920929e-6` (touching/overlap).
- `Editor_AttachPartToBody 0x1400c0b40` is called from `Editor_MouseButtonHandler` at
  `0x1400bc0f3` (`E8 48 4A 00 00`), gated only by the cached slot pair globals
  `0x1403ef380/0x1403ef388`; it does not re-run the overlap check.

### Vanilla `m_layer` values

`Body_InitDefaultFields 0x140049570` writes `m_layer (+0x1f0) = 1` at `0x1400496e2`.
`Libraries/parts.seria` values (omitted = default 1):

| part | `m_layer` |
|---|---:|
| FERMA1X1/FERMA2X1/FERMA2X2/FERMA4X4, HARD*, armor1x1 (omitted) | `1` |
| `MDL_FUEL_01/02/03`, `MDL_AMMO*`, `MDL_GENERATOR_01/02`, `MDL_QUARTERS_01/02` | `2` |
| `MDL_ENGINE_01`, `MDL_ENGINE_03/04`, `MDL_ENGINE_041` | `4` |
| cannons (`MDL_CANNON_*`) | `6` (`2\|4`) |
| `MDL_LEG_*` | `7` (`1\|2\|4`) |
| `MDL_ARMOR2X1_01` | `4095` (all 12 layers) |

## Exploit A: Shift+LMB delete squeeze

1. Two horizontal `MDL_FERMA2X1_01` stacked = a 2x2 grid of `0x449` slots (each 2x1 ferma has two
   master-only `0x449` slots at `(±1.786,0)`). Two vertical `MDL_FUEL_01` (2x1, two slave `0x449`
   slots) span both fermas: each fuel pairs its two slots one-to-one with the two fermas.
2. `Shift+LMB` adds the ferma to the editor selection roster (`Editor_ToggleSelectionAtPoint
   0x1400dac70`; roster `CVec<Link>` at `0x1403ef3a0` if `0x1403ef370 != 0` else `0x1403ef3d0`,
   stride `0x18`, body pointer at Link+8). DEL (VK_DELETE `0x2e`) released reaches
   `Editor_HandleEscapeKey 0x140189fa0`, which calls `Editor_DeleteAllParts 0x1400daaf0` at
   `0x14018a01a` (`E8 D1 0A F5 FF`). Despite its name it deletes the selection roster: every
   unprotected (`checkShipPartFlagActive(body, 0x40)` false) non-GUI entry is killed through
   `vtable+0x48` (`Body_Kill 0x140049ea0`) -> `Body::KillAndQueueDead 0x1402805e0`. That kills
   the body's own tree children (the fuels are siblings under the ship Frame, so they survive),
   clears every incoming `Link` pointing at the dead body (`SetLink(link, 0)`; the fuels' slot
   `+0x58` nodes become 0 while `m_bind +0x80` stays stale 0x449), pushes the body to the dead
   list, and never detaches the slot occupants or calls `Body_CheckAllPartsWithinRange
   0x1400c0e50` on the remaining fuel/ammo containers. (Right-click while holding a part kills it
   through a separate `Editor_MouseButtonHandler 0x1400bbf1a` branch; LMB pickup already detached
   the occupants, so that path does not reproduce the exploit.)
3. The bugged 2x1 ferma now holds two fuels, each with only one paired slot and one dangling
   `0x449` slot. `LMB` pickup does not produce this because `Body_PickUpForDrag 0x140185ff0`
   explicitly detaches occupants whose `m_bind & 2` OR `Part_IsFuelOrAmmoContainer(occupant)`.
4. Attaching the bugged ferma to a 2x2 ferma with a gimbal engine on its `0x7d3` joint slot:
   `Editor_MergeBodiesAtCursor` checks only the snap pair selected (the 2x1 ferma's border `0x5`
   slot <-> the 2x2 ferma's border `0x5` slot), and runs `Body_CheckAllPartsWithinRange` only on
   the two owners of that pair (both are plain FERMA bodies, not MODUL/fuel). The fuels' dangling
   slots are never revalidated. The 2x2's four `0x649` rigid-interior slots remain blocked by
   `Body_IsMountedOrPaired` (engine on `0x7d3` is a sibling with mask `&0x180`), so the fuels are
   *not* slot-linked to the 2x2; they physically overlap its cells while still attached to the
   2x1 ferma.
5. Overlap rejection for the moved fuels misses the 2x2 ferma (`2 & 1 == 0`) and the engine
   (`2 & 4 == 0`). A cannon (`6`) would collide (`2 & 6 == 2`), hence "gun collides, engine does
   not".

## Exploit B: triangular fermas in a 3x2 footprint

- `MDL_FERMA2X2_04` / `MDL_HARD2X2_04` mesh: vertices `(3.43,-3.43),(3.43,3.43),(-3.43,3.43)` —
  half of a 2x2 square (right angle top-right), but the slot list is still the full 2x2 grid:
  four `m_type=1609` (0x649) cells at `(±1.786,±1.786)`, one `m_type=2003` (0x7d3) at `(0,0)`
  on the hypotenuse, and `m_type=5` border slots only on the two legs (top/right).
- Place two triangles with their 2x2 bounding boxes offset by one cell (`3.571`): the triangular
  meshes do not intersect, so the ferma-vs-ferma overlap check (both layer 1) passes, while the
  union footprint is 3x2 cells and the two `0x7d3` medium mounts are only one cell apart.
- A 2x2 generator (`MDL_GENERATOR_01`, slot `0x251`, layer 2) on one `0x7d3` and a gimbal engine
  (`MDL_ENGINE_04`, slot `0x92`, layer 4) on the other `0x7d3` overlap geometrically, but
  `2 & 4 == 0` hides it. `2x2` modules need 4x2 with two normal 2x2 fermas to sit side by side.
- Reproducer: `163 Highfleet/Ships/shitter.seria`. Frame children: bridge at `(0,0)`; two
  2x1 fermas at `(-3.571,5.357)` / `(3.571,5.357)` (dressing); vertical 2x1 at `(5.357,10.714)`
  angle 90°; triangles at `(-3.571,10.714)` angle pi (generator at same origin, `0x7d3<->0x251`)
  and `(0,10.714)` angle 0 (`MDL_ENGINE_04` loose root body at `(0,10.714)`, joint type 1 motor,
  `0x7d3<->0x92`). All four `0x649` cells on both triangles are unbound.

## Fix: `hf_no_squeeze` v0.1.0 (1.163 only, public)

Source repo `https://github.com/Duumvir-hf/hf-no-squeeze` (public, `main`), release `v0.1.0`
with `hf-no-squeeze-v0.1.0.zip` (112347 B, SHA-256
`C7E0611FA8A01199E3D96FEC9995EFAB5A18ADE1B4111B1453DBF79B534D0AD6`); DLL `hf_no_squeeze.dll`
232448 B SHA-256 `D7350FDD92FB31F0BD387D110EAF59BCC49A1D1B84F4F911976DC8B412FD9D96`. Source
`AI funnies/hf_no_squeeze`, workspace copy `hf_no_squeeze/docs/DESIGN.md`. Leaves
`Body_IsMountedOrPaired`/`Body_TryAttachBodies`/`parts.seria`/battle collision untouched, so
`hf_multi_joint`'s multiple joint slots per block keep working. Three hooks (merge overlap,
attach gate, DEL selection cleanup).

### Hook 1: extend the placement overlap check (`0x1400c1a16`)

Replace the 6-byte `CALL [RAX+0x1b0]` with a patchy detour trampoline that:

1. calls the original `Body_FindNearestPartInRange(body, 1, 1)`;
2. if it returned non-null, returns it;
3. otherwise (only when `IsInEditor` byte `0x1403ef368 != 0`) scans the same flat body array +
   Frame children with the **extra** pair rule:
   - `effective_layer(l) = l | ((l & 4) >> 1)` (engine 4 becomes 6, like cannons);
   - only pairs where vanilla layers did NOT intersect (`(a & b) == 0`) and effective layers do
     intersect — so no existing accept/reject changes;
   - **no owner filter** for this extra check: a loose prebuilt assembly built in the workspace
     can share the same owner id as the ship, and the vanilla `owner.id` skip hid the candidate;
   - geometry returns true if `Body_ShapeDistance` (vtable `+0x1b8`) returns true, **or** the
     manual mesh-polygon SAT fallback does (`Mesh*` at Body `+0x1b8`, vertex ptr at `Mesh+0x48`,
     count `i32` at `Mesh+0x50`, max 8; transform each vertex through virtual `+0xe8`
     `Body::get_world_pos 0x140055af0`; 2D separating-axis test with 1e-4 epsilon). The fallback
     is needed because a live editor part can keep its own `b2b` (`+0x178`) while its fixture
     lives on the Frame body; `Body_ShapeDistance` uses `this->b2b` (non-null) instead of falling
     back to the master Frame body, so the fixture transform is stale and it can return false.
     Log evidence probe4: generator `b2f=0x704aa330 b2b=0x4f0a7b10`, engine
     `b2f=0x704aa2d0 b2b=0x4f0a7a50`, `overlap=false` despite overlapping meshes.
    - probe11 refinement: for engine-like (layer bit 4 set, bit 2 clear) vs module-like (bit 2
      set, bit 4 clear) pairs, test the module mesh against a synthetic 2x2 engine footprint box
      (half-extent 3.429, same as the FERMA2X2 mesh, transformed by engine `+0xe8`) instead of the
      engine's 3-block-tall mesh. Probe10's full-mesh test false-rejected a generator placed in
      the adjacent 2x2 block above/below an engine; engine-vs-gun/engine stays on the vanilla
      full-mesh layer-4/layer-6 checks.

### Hook 2: attach gate (`0x1400bc0f3`)

Because the circumvent route still got placed even when the merge overlap loop logged `REJECT`
(probe7 log: 56 `REJECT this=0x7f0fd460 l=2 found=0x7f0fc9d0` during drag, placement still
happened), the click itself is gated. Replace the 5-byte direct call
`E8 48 4A 00 00` (to `Editor_AttachPartToBody 0x1400c0b40`) inside `Editor_MouseButtonHandler`
with a trampoline that:

1. calls `attach_gate()`;
2. if it returns 0, returns `AL=0` to the caller (attach refused);
3. otherwise calls the original `Editor_AttachPartToBody` and returns its result.

`attach_gate`:

- Held list globals: count `i32` at `0x1439e92ac` (max 512 here), body pointers at
  `0x1439e9408 + 0x18*i` (entry area is 0x18-byte `Link` records, body pointer at +0).
- **Expand each held entry through the `+0x100` child list recursively.** On an RMB-selected
  loose assembly the held list contains only the assembly **Frame** (`code=0x1f`, `m_layer=1`),
  not its children (probe9 log: `attach_gate held=1 first=0x92c59a20 code=0x1f l=1 active=true`);
  the generator is a Frame child. The list is intrusive: `sentinel = *(node+0x100)`,
  `first = *sentinel`, `child = *(entry+0x10)`, `next = *entry`.
- For every expanded held body with layer bits 2 or 4, scan all non-held scene bodies (flat
  array + Frame children) with the same extra layer + fixture/mesh geometry test; any overlap
  logs `ATTACH REJECT` and returns 0.

### Hook 3: DEL selection cleanup (`0x14018a01a`)

Wrap the 5-byte call `E8 D1 0A F5 FF` (`CALL Editor_DeleteAllParts 0x1400daaf0` inside
`Editor_HandleEscapeKey 0x140189fa0`, VK_DELETE branch) with `sub rsp,0x20`,
`absolute_call(delete::cleanup_selected_delete)`, `absolute_call(Editor_DeleteAllParts)`,
`add rsp,0x20`, jump to `0x14018a01f`. The site's RSP is 16-byte aligned before the call.

`cleanup_selected_delete` reads the active selection roster (same `0x1403ef3a0/0x1403ef3d0`
rule) and, for every selected non-protected, non-GUI Body-derived entry whose master `+0x88` is
Body-class (`code & 0x0f == 0x0f`), mirrors `Body_PickUpForDrag 0x140185ff0`'s editor de-mount:

1. First pass over `body+0x350..+0x358` slots: for occupied slots with `slot+0x80 m_bind & 2`,
   call `Body_DetachFromNode 0x1402dcf30` (clears the slot occupant and queues the joint dead);
   for slot index 0 also call `Part_RemoveRotorParts 0x14004e870` on the non-null `slot+0x70`
   master node.
2. Second pass: for every remaining occupant at `slot+0x58` with `m_bind & 2` or
   `Part_IsFuelOrAmmoContainer 0x140049d00` true, remove it from master (`vtable+0x68` =
   `0x140281080`, tailcall to master `vtable+0x60`) and add it to `Level_m_world`
   (`*0x147fc6f88`, vtable `+0x50`, args world/part/0/0). Occupants that are themselves selected
   and occupants whose master is no longer Body-class (already moved to the world by an earlier
   selected body) are skipped.

This drops the fuel/ammo containers out of the Frame as loose world parts before the selected
hull block is killed, so no container stays attached with a dangling slot. Probe12 play check:
"works, nice." Ordinary DEL, antenna/Frame/protected-part behaviour and multi-joint layouts are
unchanged.

### Trampoline traps hit while building this

- **Do not save the moved-body pointer at `[rsp]` after `sub rsp,0x20`.** At the `0x1400c1a16`
  call site `Body_FindNearestPartInRange`'s own prologue writes its center point to entry
  `RSP+8`, which is the caller's `[rsp]` (first shadow-space slot), overwriting the saved
  pointer with two floats; the callback then dereferenced those float bits and crashed the game
  on snap (probe1). Use `sub rsp,0x30` and store at `[rsp+0x20]`.
- The call site's `RSP` is 16-byte aligned before `CALL` (standard Windows x64 ABI); `sub 0x30`
  keeps alignment for both the original call and the Rust callback.
- Callback signature must preserve nonvolatile registers; it is called via `absolute_call`
  (`FF 15 02 00 00 00 EB 08 <abs64>`).
- `Editor_MergeBodiesAtCursor` reverts a candidate pair when `vtable+0x1b0` returns non-null
  (branch at `0x1400c1a1f -> 0x1400c1b57` subtracts the delta and continues to the next slot
  pair), so the hook's non-null return is a real reject for that pair; the attach gate is still
  required for the prebuilt-assembly path.

## Verification / test recipe

- With `hf_no_squeeze` v0.1.0 active in `163 Highfleet\Modloader\mods` (verified in play
  2026-12-30 on probe12, "works, nice."):
  - `shitter.seria` triangle layout: prebuilt generator assembly can hover/snap, but clicking
    placement is refused (`ATTACH REJECT` in Modloader log); legal placement away from the engine
    works, including a generator in the adjacent 2x2 block above/below an engine (probe11).
  - Shift+LMB squeeze sequence: attaching the bugged ferma assembly is refused; hull-layer
    contacts and all normal layer-2 overlaps behave as vanilla.
  - Shift+LMB select one ferma of two stacked 2x1 fermas with two vertical `MDL_FUEL_01`, then
    DEL: logs `DEL cleanup selection count=...` and `DEL detach occupant=... container=true`;
    the fuels drop loose into the world instead of staying attached with a dangling slot.
  - Multi-joint layouts (multiple joint slots on one ferma) unaffected; `Body_IsMountedOrPaired`
    is not hooked by this mod.
- Existing designs that already contain the overlap (e.g. `shitter.seria` as saved) still load;
  only new editor placements/attaches are rejected and DEL deletions cleaned. Battle
  physics/meshes/layers unchanged.
- Not done: 1.151 addresses, folding into `hf_multi_joint` / `hf_extended_editor` / QoL.
