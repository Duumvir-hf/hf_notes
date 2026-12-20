# Ship-part slot couplings: `Slot.m_type` bits, matching rules and attach/breakup behaviour (1.163)

Target: Steam **1.163** (`Highfleet.exe.unpacked.exe`, base `0x140000000`).
Status: static analysis 2026-12-15 [code] + read of `Libraries/parts.seria` [file]; no in-game probes
of the single-bit cases yet. Applies to the ship/world attachment system (`Editor.cpp` / `Body.cpp`).

The `Slot` record (0xc0 bytes) is the thing serialized as `{ m_classname=Slot ... m_type=... }`
under a Body's `m_slots` list. A slot has a type bitmask (`m_type`) and two direction flags
(`is_master`, `is_slave`). Two parts connect when their slots touch (within 1.0 unit) and the
masks/flags are compatible. The 12 bits are mostly compatibility tokens; a few bits additionally
select engine behaviour (rigid weld vs physics joint, joint kind, side-face handling, breakup).

## Slot layout (runtime record) [code]

`Editor_CreateSlotEntry 0x14001bca0(body, x, y, id, is_master, is_slave)` allocates `0xc0` bytes
via `New`, constructs with `NamedLinkRecord_Construct 0x1402db9f0`, pushes the pointer into
`Body+0x350..+0x358` slot vector, and ORs `id` into `Body+0x368` (per-body OR of all slot types;
cleared by `Body_ClearSlots 0x140049f30`). `Body_DeepCopyFields 0x140017e70` copies slots and
`Body+0x368` (`0x140018629/669/6c6`).

| Offset | Field | Notes |
|---|---|---|
| `+0x48` / `+0x4c` | `m_position.x` / `.y` | local to owning Body (`+0x70` node); `Body` vtable `+0xe8` transforms local point to world |
| `+0x50` | `m_block` Link object | set by `Body_TryPairWith`/`Body_TryAttachBodies` via `SetLink`; its node/id are at `+0x58`/`+0x60` |
| `+0x58` / `+0x60` | `m_block` link node / id | node = paired owner Body (`Body_TryAttachBodies` rejects when non-null/occupied) |
| `+0x70` / `+0x78` | `m_master` link: node / id | node = owning Body; `+0x78` id used to reject same-body slot pairs |
| `+0x80` | `m_bind` (uint) | cached `(uint)(A.m_type & B.m_type)` written at pair time; read by breakup code |
| `+0x84` | `is_master` (byte) | 1 = master flag |
| `+0x85` | `is_slave` (byte) | 1 = slave flag |
| `+0x90` | `craftOid` std::string | written by `Body_AssignAircraftSlots 0x140051580` (first slot gets parent Body name, rest empty) |
| `+0xb0` | aircraft direction byte | `Body_AssignAircraftSlots` copies `Body+0x259` (`isRightDirection`) into it |
| `+0xb8` | `m_type` (qword) | **the type bitmask** (bits 0..11 = type 1..12; low 20 bits serialized in `m_type`) |

`Slot_SerializeToStream 0x1402dd440` writes keys only when non-default:
`m_master.id`, `m_block.id`, `m_bind`, `m_type` (`+0xb8`), `is_master` (`+0x84`), `is_slave`
(`+0x85`), `m_position.x/y`, `craftOid`, `isRightDirection`. **Careful:** for `is_master` and
`is_slave`, the serializer writes the key only when the byte != 1, writing `false` for 0 and
`true` for other non-1 values. So an **omitted flag key means TRUE**, not false. 1.163 vanilla
`Libraries/parts.seria` has 369 slots: `(M,S)` counts = 216×(1,1) (both keys omitted), 86×(1,0)
(`is_slave=false`), 67×(0,1) (`is_master=false`); no `(0,0)` slots in vanilla. [file] The test
install's copy is modded (385 slots: 222/92/71, adding `CRAFT_MB110`, `MDL_LEG_WALKER_*` and
`MDL_WALKER_GYRO`); check inventory against a clean vanilla copy.

## Editor pin mapping (`+0xc00` confusion) [code]

- Editor world slot pins are `GUI::GUI_2` nodes (`0xe70` bytes) named `ED_SLOT_PIN` built by
  `Editor_CreateSlotPinElements 0x1400dbf60`. Their `guiI1` (`+0xc00`) stores
  `m_type | (is_master ? 0x200000 : 0) | (is_slave ? 0x400000 : 0)` (32-bit copy of `+0xb8`).
  Background sprite names: `slot_pin_master` (M-only), `slot_pin_slave` (S-only), `slot_pin`
  (both or neither; `(0,0)` renders the same as `(1,1)` by design).
- Pin vector: `0x1403ef3e8..0x1403ef3f0` (`Link` array); pins also linked into `GlobalNode_`.
- `Editor_RebuildSlotPins 0x1400d3dd0` clears body slots, walks the pin vector, reads
  `guiI1 = this_00[1].meta` (= `+0xa40 + 0x1c0 = +0xc00`), writes back via
  `Editor_CreateSlotEntry(body, x, y, guiI1 & 0xfffff, bit21, bit22)`, and re-adds the
  sprite. `Body+0x350` therefore is rebuilt from pins; moving a pin on screen does not persist
  its position (recorded as play observation; only generated positions survive).
- `ClickFunc` `ED_SLOTS_TYPE1..12` (`0x14013c4a5..0x14013cd43`) XOR `1<<(n-1)` into
  `[pin+0xc00]`; `ED_SLOTS_TYPE_M` (`0x14013cc30`) XORs `0x200000`, `_S` (`0x14013ccd0`)
  XORs `0x400000`; each branch calls `Editor_RebuildSlotPins 0x1400d3dd0`.
- Note this is why older notes said "slot element `+0xc00`": that is the GUI pin, not the
  runtime `Slot` record (`m_type` at `+0xb8`).

## The 12 type bits (`ED_SLOTS_TYPE1..12`) [code]

Bit n (0-based) = value `1<<n` = `ED_SLOTS_TYPE(n+1)`. Evidence: every `[reg+0xb8]` read in the
image was taint-tracked and all mask tests collected; only the bits below have dedicated tests
outside generic compatibility matching.

| Bit | Value | Name/meaning | Dedicated readers / effects |
|---|---|---|---|
| T1 | `0x1` | structural / breakable weld | `BreakUpFrame 0x14011d3e0`: breakup connectivity flood-fill follows a slot's occupant only if `m_type & 1` (and if `& 2`, requires `m_bind & 0x40`). `Frame_DrawRuptureSprites 0x14011be00`: collects occupant links for slots with `m_type & 1`. `Frame_BreakingRemove 0x14011c690`: detaches sibling link if `m_bind & 1`. `CreateFrameFragments 0x14011c1a0`: single-part fragment detaches occupants whose `m_bind & 2`. |
| T2 | `0x2` | joint (non-rigid) connection | `Body_TryAttachBodies 0x1402dbb20`: BOTH slots `& 2` → physical `Joint` between owning bodies (kind by T8/T9); either lacks `& 2` → rigid weld into/under a `Frame`. `Body_PickUpForDrag 0x140185ff0` at `0x1401863f1`: on pickup, slot occupant detaches if `m_type & 2` OR occupant is a fuel/ammo container (`Part_IsFuelOrAmmoContainer 0x140049d00`). `BreakUpFrame` excludes T2 links from structural groups unless `m_bind & 0x40`. `CreateFrameFragments`: detach occupant when `m_bind & 2`. |
| T3 | `0x4` | side / outward-face edge connector | Generated on border half-slots (`id 5`) and BUILDING perimeter; vanilla `0x805` craft/deck. Readers: `Body_CollectNeighbourParts 0x140053df0`, `Body_FindSideNeighbourAtStep 0x140054040`, `Frame_CollectEdgeBodies 0x1400475a0`, `Ship_UpdatePartElevation 0x140256a90` (4 sites), `Part_ApplySideBackdrops 0x140269fe0`. Feeds `Frame_ClassifyPartMix 0x140047e90` classes 1-3. |
| T4 | `0x8` | compatibility token only | no dedicated test found. In `0x449`, `0x649`, `0x18a`, `0x19a`, `0x8a`, `0x10a`, `0x11a`, `0xca`, `0x49`. |
| T5 | `0x10` | compatibility token only | no dedicated test found. Alternative to T4/T6 in `0x451`, `0x92`, `0x19a`, `0x112`, `0x11a`, `0x211`, `0x251`, `0x7d3`, `0xd4`. |
| T6 | `0x20` | compatibility token only | no dedicated test found. Alternative to T4/T5 in `0xa2`, `0x461`, `0x7e3`. |
| T7 | `0x40` | compatibility token + keep-connected T2 link in breakup | Widely present in vanilla structural and joint masks (`0x449`, `0x451`, `0x461`, `0x49`, `0xca`, `0xd4`, `0x649`, `0x7d3`, `0x7e3`, `0x251`). Note `0xca`/`0xd4` (`MDL_BLOCK2X1`) and `0x7d3`/`0x7e3` (2x2/4x4 FERMA multi-mount master slots) are T2+T7 masks, so `m_bind & 0x40` can be nonzero in vanilla. `BreakUpFrame` (`0x14011d6a4`): `m_bind & 0x40` (T7 on both endpoints) lets a T2 joint still count as structurally connected for the breakup graph. No LMB selection-box/selection code reads slot `m_type` (`Editor_ToggleSelectionAtPoint 0x1400dac70` just queries objects in the screen rectangle via `Level` vtable `+0xd8`, filters `code & CODE_BODY`) — T7 affects only the breakup graph. |
| T8 | `0x80` | motor / rotating mount | `Body_TryAttachBodies`: both slots T2, both `& 0x80`, and not both T9 → motorised revolute `Joint`: `Joint_ConstructorWithNodes 0x140192c10`, then `joint+0x104 = 1` (motorEnable), `joint+0x108 = 100.0f` (motorTorque), motorSpeed = 0, attached via `Body_AttachJoint 0x14027fb50`. Vanilla cannons/engines/protector/RSZO use `0x92`/`0xa2`; multi-mount hull slots `0x7d3`/`0x7e3`. `Creature_ResetToDesign 0x14020eba0` (`0x14020ed01`): first occupied T8 slot gives pivot offset when resetting a part. `Frame_ClassifyPartMix`: T8 → class 5 (or 3 if T3 also). `Frame_BuildLinkList 0x1400458c0` class 5 filters candidates by T8. |
| T9 | `0x100` | hinge / angle-limited rotor | `Body_TryAttachBodies` at `0x1402dbc4a/55`: both T2 AND both `& 0x100` (checked before T8) → revolute `Joint` with `angleEnable=1`, `cw`, `angleReference = angle2 - angle1`, `angleMin/angleMax` from wrapped relative angle, then a second distance `Joint` (`length = lengthMax = distance`). Relative angle r is wrapped to `[0, 2π)`; if `r < π`: `angleMin=0, angleMax=r, cw=true`; else `angleMin=r-2π, angleMax=0, cw=false` (`bVar15 = r < π`; exact-pi branch adjusts direction via root-part/center check). Joint angle is therefore 0 at attach time and the allowed arc runs from current pose to the aligned (0/2π) pose in one direction (Box2D limits around `angleReference`). Vanilla legs `0x10a`/`0x112`/`0x11a` use T9 without T8. Any two bodies whose touching slots both have T2+T9 get this hinge (e.g. an engine with T9 added to both its slave slot and its mount slot) — the servo/engine logic is separate and the in-game result is untested. `Frame_ClassifyPartMix`: `T9 && !T8` → class 6 (highest priority); `Frame_BuildLinkList` class 6 filters by T9. |
| T10 | `0x200` | compatibility + snap class 4 marker | `Frame_ClassifyPartMix`: `m_type & 0x600` (`T10|T11`) sets `bVar5`; if also T3 → class 2, else class 4. `Frame_BuildLinkList` class 4 (`bt 9`/`bt 0xa` at `0x140045a0b/0a12`) accepts slots with T10 or T11 and requires candidate ⊇ held. Vanilla `0x649`, `0x7d3`, `0x7e3`, `0x251`, `0x211`. |
| T11 | `0x400` | compatibility + snap class 4 marker | Same `0x600` group; present in `0x449`, `0x451`, `0x461`, `0x649`, `0x7d3`, `0x7e3` (not in `0xca`, `0x49`, `0x251`). |
| T12 | `0x800` | compatibility token only | no dedicated test found. Only in `0x805` = T1,T3,T12 (vanilla `CRAFT_LA29/T7` and `MDL_DECK_01`), separating aircraft/deck couplings from hull couplings. Editor presets never generate T12. |

No dedicated reader was found for T4/T5/T6/T12 (checked via taint tracking of every
`[reg+0xb8]` load, all 5.7k functions; no `test/and/bt` on those bits). Treat them as pure
compatibility keys until a play probe shows otherwise.

## Matching rules [code]

### 1. Intersection (runtime attach)

`Body_TryAttachBodies 0x1402dbb20`: rejects unless `(A.m_type & B.m_type) != 0` (`test rdx,rcx`
at `0x1402dbbaa`). `Body_LinkAdjacentParts 0x140053110` (Body vtable +0x220, free-slot linker)
uses the same intersection test at `0x140053248/24f` before flags/distance, then calls
`Body_TryPairWith 0x1402dca50` which re-tests intersection and stores
`(uint)(A.m_type & B.m_type)` into both slots' `m_bind (+0x80)` plus cross-links `+0x50` links;
requires both `slot+0x70` owning bodies non-null.

### 2. Superset (editor drag-snap / merge / highlight)

`Editor_MergeBodiesAtCursor 0x1400c12a0` (called every mouse move by `Editor_AttachPartsInRange
0x1400bc5c0`, which is called from `Input_HandleMouseMove 0x140187260`): collects slot
candidates from selected bodies' slots at `0x143faa668` and target world bodies' slots at
`0x1439e9408`; the target/static slot `r12` must satisfy
`(r12.m_type & r14.m_type) == r14.m_type` (target ⊇ moved) at `0x1400c1667..679` (moved is
`r14`). Distance test: world positions transformed by owner Body vtable `+0xe8`, squared
distance `< 1.0` (slots stored local `+0x48/+0x4c`). On match it snaps the body via
`setXposYpos` and stores the two matched slots in globals `0x1403ef380` / `0x1403ef388`, which
`Editor_AttachPartToBody 0x1400c0b40` then passes to `Body_TryAttachBodies`.

The same superset pattern appears in:
- `Body_CheckAllPartsWithinRange 0x1400c0e50` (`0x1400c10f0..101`) — helper used by merge to
  check all loose parts of one body have a partner within 1.0 (fuel/ammo containers special-cased
  in merge).
- `Frame_BuildLinkList 0x1400458c0` (`0x140045ca0`, `0x140045e2c`, `0x140046250`, `0x140046426`).
- `Frame_FindSnapCandidates 0x1400465d0` (`0x1400467b2`) — classes 1..3 snapping, uses
  `Frame_CollectEdgeBodies` on T3 edges.
- `Hud_DrawSlotPinsForChildren 0x14004e0d0` (`0x14004e184`): highlights a pin if its `m_type`
  is a superset of one of the required masks in the vector at `0x1403ef450..458` (filled by
  `Editor_MergeBodiesAtCursor` at `0x1400c13f2..14aa` from non-master-only slots' `m_type`).

### 3. Master/slave flag compatibility (all pair matchers)

`M = is_master (+0x84)`, `S = is_slave (+0x85)`. Same decision table in
`Body_LinkAdjacentParts`, `Editor_MergeBodiesAtCursor`, `Frame_FindSnapCandidates`,
`Frame_BuildLinkList`:

- `M=1,S=1` → accepts any partner.
- `M=0,S=0` → accepts any partner (wildcard, treated identically to `11` by matching).
- `M=1,S=0` (master-only) → partner must have `S=1`.
- `M=0,S=1` (slave-only) → partner must have `M=1`.

Thus `00` == `11` in behaviour. `Editor_CreateSlotPinElements` draws both `00` and `11` with
sprite `slot_pin` (the two-ring "both" icon); `00` has no dedicated visual distinction.

Note the superset rule is directional in the editor: the already-placed/target slot's mask must
contain all bits of the moved/selected slot's mask. A user play test [game] with custom blocks
confirmed: slave block types `{1,2,4}+S` rejected by master `{1,4,5,6,12}+M` but accepted by an
all-types master `{1..12}+M`. Runtime attach is looser (intersection non-empty) and is what is
used when a saved ship/design is assembled (`Creature_FinalizeNewCreature 0x1401b5e60`,
`Creature_CreateAndAttachBody 0x1401b5140`, `PartGroup_AttachMatchingUnlinkedBody 0x140061bb0`,
`Shipworks_BuildAutoRepairSteps 0x14021cf40` call at `0x14021d887`).

## Highlighting and `m_meta` bit 41 (MODUL preset) [code]

- **Placement highlight / eligible pins.** `Hud_DrawSlotPinsForChildren 0x14004e0d0` (Body vtable
  slot `+0x260`, called from many render classes' vtable tables) walks `Body+0x350` slots of a
  candidate body, skips linked/paired slots and (when `param_1+0x9e1 != 0`) skips master-only
  slots, then draws via `Hud_DrawSlotPin 0x1402dd370` any slot whose `m_type` is a
  **superset** of one of the required masks in the vector at `0x1403ef450..458`
  (`(*req & slot.m_type) == *req` at `0x14004e182..187`). The required masks are the unique
  `m_type`s of non-master-only slots on the selected/held bodies, collected by
  `Editor_MergeBodiesAtCursor` (`0x1400c13f2..14aa`). So adding a bit to a held part's slot
  that no target slot has removes the highlight: e.g. cannon 130 slot `0x92` = T2,T5,T8 fits
  FERMA2x2 special master `0x7d3` (contains T2,T5,T7,T8,T9,T10,T11); adding T3 (`0x4`) or
  T4 (`0x8`) makes required `0x96`/`0x9a`, which `0x7d3` does not contain → no pin/highlight.
  Pin rendering uses `GfxQuad`s loaded from `slot_pin`, `slot_pin_master`, `slot_pin_slave`; the
  green-brick/bumpmap appearance is renderer/texture territory (not read), not slot logic.
- **`Body+0x1c0 = m_meta`** (qword; serialized as `m_meta` when nonzero by
  `SerializeHeader` (`Body::SerializeHeader`) `0x14004f010` at `0x14004fa82..fac2`, parsed by `Body_DeserializeHeaderProperty
  0x140025240` at `0x140025e15` via `strtoull`-style parse of key `m_meta` at `0x140352fec`).
  `Editor_GenerateSlots` FERMA/ROTOR/ROTATION/BUILDING clear bit 41
  (`0x20000000000`) and MODUL sets it (`0x14020c093..0x14020c0da`).
  Only readers found in the image (both in `Editor_MergeBodiesAtCursor 0x1400c12a0`):
  `0x1400c1a5e` (tests `r13+: meta >> 0x29 & 1`) and `0x1400c1c26` (tests `rsi+0x1c0`).
  In the merge validation after snapping: for a body with meta bit 41 set (or a body for
  which `Part_IsFuelOrAmmoContainer 0x140049d00` is true), the editor requires
  `Body_CheckAllPartsWithinRange(partner, body)`; ordinary unflagged non-container bodies
  skip that range check (condition at `0x1400c1a6d..1a8a`: mount flag clear → call
  Part_IsFuelOrAmmoContainer; if container or flag set → call Body_CheckAllPartsWithinRange;
  pass only if it returns true). `Body_CheckAllPartsWithinRange 0x1400c0e50` checks that every
  free (unoccupied, unpaired) slot of one body/frame has a compatible slot (superset mask +
  M/S flags) on the other body/frame within 1.0 unit. Effect: MODUL flags a body so that
  merging requires **all** of its free slots to have partners, like fuel/ammo containers,
  instead of only checking the one snapped pair.

## `Body_TryAttachBodies 0x1402dbb20` decision tree [code]

Arguments are two **`Slot*`** (Ghidra decompile types them `Body*`; all offsets are Slot):
1. Reject if second slot null, `second+0x58 != 0` (occupied), or `Body_IsMountedOrPaired
   0x1402dd230(slot)` true; reject if `(slot1.m_type & slot2.m_type) == 0`; reject if either
   owner (`slot+0x70`) null; reject if BOTH owners have `Body+0xb8 != 0` (hf_notes lists
   `Body+0xb8` as owner pointer; exact meaning of that guard not yet checked).
2. If both `m_type & 2` (T2):
   - both `m_type & 0x100` (T9) → hinge joint + distance joint (`Joint_ConstructorWithNodes`.
   - else both `m_type & 0x80` (T8) → motor joint (motorEnable=1, motorTorque=100, speed=0).
   - else no joint created.
   After that, if slots still free/unpaired and masks intersect and owners non-null:
   `SetLink` cross-links, write intersection into both `m_bind (+0x80)` (`0x1402dc244..269`).
3. Else (either lacks T2): rigid path — find owner's `Body+0x88` master (hull/frame) or make
   new `Frame` (`New(0xa58)`, `Frame_Constructor`, vtable `&vftable_Frame`, code `0x1f`),
   reparent bodies under the frame (`Body_RebuildSubtreeList`, vtable `+0x220`), then pairing
   block. `Editor_AttachPartToBody` also special-cases pair `MDL_FERMA2X2_01` + `MDL_FIGHTER_01`
   setting Body `+0x38` flags to `0x6801` before calling.

Callers: `Creature_CreateAndAttachBody 0x1401b5140`, `Creature_FinalizeNewCreature 0x1401b5e60`,
`Editor_AttachPartToBody 0x1400c0b40`, `PartGroup_AttachMatchingUnlinkedBody 0x140061bb0`,
`Shipworks_BuildAutoRepairSteps 0x14021cf40`.

## Breakup / fragment behaviour [code]

`BreakUpFrame 0x14011d3e0(frame, flag)`: flood-fills connected part groups through each part's
`+0x350` slots. A neighbouring body (slot occupant `slot+0x58`) joins the group if:
`slot.m_type & 1` AND (`(slot.m_type & 2) == 0` OR `(slot.m_bind & 0x40) != 0`).
It picks the main group (largest, or flagged-part group when `flag != 0`), then either calls
`CreateFrameFragments 0x14011c1a0` (flag 0) or kills the other groups (vtable `+0x48`).
`CreateFrameFragments` makes a new `Frame` per multi-part group, detaches single-part groups,
and for a single-part group detaches any occupant on slots where `slot.m_bind & 2`.
`Frame_BreakingRemove 0x14011c690` on success detaches sibling links for slots with
`slot.m_bind & 1`. `Frame_CollectEdgeBodies 0x1400475a0` (T3 edge scan) and
`Frame_ClassifyPartMix 0x140047e90` are used by editor snapping:
`Frame_ClassifyPartMix` returns:
- 6 if any slot has `T9 && !T8` (checked first);
- 3 if T3 and T8;
- 1/2 if T3 without T8 (2 if also T10|T11);
- 5 if T8 only;
- 4 if T10|T11 only;
- 0 otherwise.
`Editor_RebuildGlobalLinkLists 0x14018c320` uses class 1..3 → per-body virtual `+0x278` path,
class 4..6 → `Frame_BuildLinkList` collection path. Class 4 specifically means the part has
only module-tag special bits: at least one slot with T10 or T11 (`0x600`) and no T3, no T8,
and not `T9 && !T8` (e.g. ammo rack `0x449`, engine_02 `0x461`). `Frame_BuildLinkList` class 4
collects target/held slots having T10 or T11 and inserts valid pair offsets (superset mask +
M/S compatible) into the global link/snap tree `0x1439e9378`; it is an editor internal snap
bucket, not a separate gameplay category.

## `Editor_GenerateSlots 0x14020c010` — preset buttons [code]

ClickFunc mapping (`0x14013b01d` shared call to `Editor_GenerateSlots(body, category, w, h)`;
arguments `ED_SLOTS_MODUL_WIDTH/HEIGHT` read via `0x1401a9170`):
FERMA=0, ROTOR=1, MODUL=2, ROTATION=3, BUILDING=4.

Constants: unit `U = 3.571425` (25/7), half `U/2 = 1.7857125`, `2U = 7.14285`,
corner offset `3U = 5.3571377`. First `Body_ClearSlots`. Category 2 sets
`body.meta |= 0x20000000000`; all other categories clear that bit. Slots are created with
`Editor_CreateSlotEntry(body, x, y, id, is_master, is_slave)`.

- **FERMA (0)** — grid `width × height`, cell center `((x+0.5)*U - W*U/2, (y+0.5)*U - H*U/2)`:
  - per cell `id=0x449` (T1,T4,T7,T11), flags `(M=1,S=0)` (master-only);
  - for each cell on left/right/top/bottom outer border: `id=5` (T1,T3) at the outward half-cell
    (`x∓U/2` / `y∓U/2`), flags `(M=1,S=1)`;
  - if `x%2==1 && y%2==1` (tracked capped counters): extra `id=0x451` (T1,T5,T7,T11) at
    `(cx-U/2, cy-U/2)`, `(M=1,S=0)`;
  - if `x%4==3 && y%4==3`: extra `id=0x451` at `(cx-3U/2, cy-3U/2)`, `(M=1,S=0)`.
- **ROTOR (1)** — same grid/positions/flags as FERMA, but grid cell `id=0x18a`
  (T2,T4,T8,T9), odd/4th corner `id=0x19a` (T2,T4,T5,T8,T9), border `id=5` `(1,1)`.
- **MODUL (2)** — same grid/positions as FERMA but grid/corner slots are **slave-only**
  `(M=0,S=1)`: cells `0x449`, odd-cell corner `0x451` only (no 4th-cell `0x451`); border `id=5`
  still `(M=1,S=1)`. Sets `body.meta |= 0x20000000000`.
- **ROTATION (3)** — one slave-only slot `(M=0,S=1)` at body center: `id=0x8a` (T2,T4,T8) if
  `width<=1 && height<=1`, else `id=0x92` (T2,T5,T8). No border slots.
- **BUILDING (4)** — perimeter only, `id=5` (T1,T3) `(M=1,S=1)`: top/bottom at
  `(cx, cy∓H*U)`; left/right at `(cx∓W*U, cy - H*U/2 + 2*i*U)` for `i=0..height-1`.
  No grid/center slots.

After generating, ClickFunc calls `0x1400ddbd0` then `Editor_CreateSlotPinElements 0x1400dbf60`
to rebuild the `ED_SLOT_PIN` overlays.

## Vanilla 1.163 `Libraries/parts.seria` masks [file]

Type-mask values (decimal = hex; bit list = Tn):
- `1`=0x1 T1 · `5`=0x5 T1,T3 · `73`=0x49 T1,T4,T7 · `146`=0x92 T2,T5,T8 ·
  `162`=0xa2 T2,T6,T8 · `202`=0xca T2,T4,T7,T8 · `212`=0xd4 T3,T5,T7,T8 ·
  `266`=0x10a T2,T4,T9 · `274`=0x112 T2,T5,T9 · `282`=0x11a T2,T4,T5,T9 ·
  `529`=0x211 T1,T5,T10 · `593`=0x251 T1,T5,T7,T10 · `1097`=0x449 T1,T4,T7,T11 ·
  `1105`=0x451 T1,T5,T7,T11 · `1121`=0x461 T1,T6,T7,T11 ·
  `1609`=0x649 T1,T4,T7,T10,T11 · `2003`=0x7d3 T1,T2,T5,T7,T8,T9,T10,T11 ·
  `2019`=0x7e3 T1,T2,T6,T7,T8,T9,T10,T11 · `2053`=0x805 T1,T3,T12.

Per-OID slot sets (`OID -> mask(flags) xN`, flags = MS bytes: 11 both, 10 master-only,
01 slave-only):
- `CRAFT_LA29/T7` → 2053(11); `MDL_DECK_01` → 5(11)x4 + 2053(11)x2;
  `MDL_RAILING_01/02` → 1(11); `MDL_BLOCK2X1` → 1(11) + 202(11) + 212(11) mixes;
  `MDL_DESTILLER_01` → 73(10)x4.
- FERMA/HARD hulls: 1x1/2x1 → 5(11) borders + 1097(10) master cells; 2x2 →
  5(11) borders + 1609(10)x3-4 + 2003(10)x1; 4x4 FERMA → 5(11)x16 + 2019(10)x1.
- Modules (slave-only unless noted): `MDL_AMMO` 1097(01)x2; `MDL_AMMO_02` 1105(01);
  `MDL_FUEL_01` 1097(01)x2; `MDL_FUEL_02` 5(11)x16; `MDL_FUEL_03` 1105(01);
  `MDL_FSS_02` 1097(01)x2; `MDL_FLARES` 1097(01); `MDL_JAMMER_01` 1097(01)x2;
  `MDL_KAZ` 1097(01); `MDL_EVAC` 1097(01); `MDL_MISSILE_01/02` 1097(01)x2;
  `MDL_MISSILE_03` 1097(01); `MDL_MISSILE_CLUSTER_SFW_01` 1097(01)x2;
  `MDL_MISSILE_DRUM_01` 5(11)x8 + 1609(10)x8; `MDL_TORPEDO_300` 1097(01);
  `MDL_NUKE_*` / `_CONV` 1105(01)x2; `MDL_QUARTERS_02` 1097(01)x2;
  `MDL_QUARTERS_01` 593(01); `MDL_GENERATOR_01` 593(01); `MDL_GENERATOR_02` 1097(01)x2;
  `MDL_LCARGO_01` 5(11)x16 + 1097(10)x16 + 1105(10)x5;
  `TEST_RADAR_01` 529(01); `TEST_RADAR_03/04` 1097(01).
- Propulsion/weapons: cannons `MDL_CANNON_04/100_2/130/180/180_2/30_6/57_2/HARPOON`,
  engines 03/04, `PROTECTOR_01`, `RSZO_220`, `MDL_WHEEL_01` → 146(01);
  `MDL_CANNON_305_2`, `MDL_ENGINE_01` → 162(01); `MDL_ENGINE_02` → 1121(01);
  `MDL_ENGINE_05` → 1105(01).
- Legs: `MDL_LEG_01` 266(10)x2 + 266(01); `MDL_LEG_02..04` 282(10)x2 + 274(01).
- `5`-only bodies (single `id 5` slots): `MDL_ANTENNA_01` x1, `MDL_ARMOR1X1_01` x4,
  `MDL_ARMOR1X1_02..04` x2, `MDL_ARMOR2X1_01` x6, `MDL_BOMB_01` x2, `MDL_COMBRIDGE_01` x8,
  `MDL_FCR_01` x2, `MDL_FCR_02` x1, `MDL_FCR_03` x2, `MDL_IRST_01` x2, `MDL_LRRADIO_01` x1,
  `MDL_RADAR_01` x2, `MDL_RADAR_02` x1, `MDL_SPO_01` x2, `MDL_SPO_02` x1,
  `TEST_RADAR_02` x1.

Implication: hull cell slots (`0x449`/`0x649`/`0x7d3`/`0x7e3`) carry broad supersets (including
T2/T8/T9 on 2x2/4x4 special mastery slots) so engines/cannons/legs/modules can plug in; module
slots carry only the requirements they need; T4/T5/T6/T11 distinguish which hull mounts accept
which part families.

## Function address index (1.163) [code]

- Slot create/rebuild: `Editor_CreateSlotEntry 0x14001bca0`, `NamedLinkRecord_Construct
  0x1402db9f0`, `Body_ClearSlots 0x140049f30`, `Editor_GenerateSlots 0x14020c010`,
  `Editor_CreateSlotPinElements 0x1400dbf60`, `Editor_RebuildSlotPins 0x1400d3dd0`,
  `Editor_CreateSlotEntry` EH cleanup `0x140337400`.
- Serialize/deser: `Slot_SerializeToStream 0x1402dd440`; slot parse in
  `Body_DeserializeHeaderProperty 0x140025240` (slots into `Body+0x350`); copy in
  `Body_DeepCopyFields 0x140017e70`; `NamedLinkRecord_CopyConstruct 0x1402db900`.
- Matching/attach: `Body_TryAttachBodies 0x1402dbb20`, `Body_LinkAdjacentParts 0x140053110`,
  `Body_TryPairWith 0x1402dca50`, `Body_IsMountedOrPaired 0x1402dd230`,
  `Editor_MergeBodiesAtCursor 0x1400c12a0`, `Editor_AttachPartsInRange 0x1400bc5c0`,
  `Body_CheckAllPartsWithinRange 0x1400c0e50`, `Editor_AttachPartToBody 0x1400c0b40`,
  `Creature_CreateAndAttachBody 0x1401b5140`, `Creature_FinalizeNewCreature 0x1401b5e60`,
  `PartGroup_AttachMatchingUnlinkedBody 0x140061bb0`,
  `Shipworks_BuildAutoRepairSteps 0x14021cf40`.
- Snap/classes: `Frame_BuildLinkList 0x1400458c0`, `Frame_FindSnapCandidates 0x1400465d0`,
  `Frame_ClassifyPartMix 0x140047e90`, `Frame_CollectEdgeBodies 0x1400475a0`,
  `Editor_RebuildGlobalLinkLists 0x14018c320`, `Hud_DrawSlotPinsForChildren 0x14004e0d0`,
  `Hud_DrawSlotPin 0x1402dd370`.
- Side/elevation: `Body_CollectNeighbourParts 0x140053df0`,
  `Body_FindSideNeighbourAtStep 0x140054040`, `Ship_UpdatePartElevation 0x140256a90`,
  `Part_ApplySideBackdrops 0x140269fe0`.
- Breakup: `BreakUpFrame 0x14011d3e0`, `CreateFrameFragments 0x14011c1a0`,
  `Frame_BreakingRemove 0x14011c690`, `Frame_DrawRuptureSprites 0x14011be00`.
- Misc readers: `Creature_ResetToDesign 0x14020eba0` (T8 pivot),
  `Body_PickUpForDrag 0x140185ff0` (T2 detach), `Body_AssignAircraftSlots 0x140051580`
  (writes craftOid/direction fields).

## Open questions / probes

- `Body_TryAttachBodies` guard at `0x1402dbbd7`: rejects if both owning bodies have
  `Body+0xb8 != 0`; confirm what `Body+0xb8` is here (hf_notes calls it owner pointer) and
  why both being set rejects.
- In-game single-bit probe with two 1×1 blocks in Extended Editor (unprobed):
  no-T2 pair should rigid-weld into a Frame (visible as shared hull/behaviour); `T2+T8` pair
  should give a powered joint (motor torque); `T2+T9` pair an angle-limited hinge; T2 without
  T8/T9 should create no joint; only-T4/T5/T6/T12 changes should affect only compatibility
  matching, not mechanics.
- Whether T12 has indirect readers outside the scanned bit tests (e.g. through data tables or
  GUI) not found; treat "compatibility only" as static-analysis conclusion.
- `0x14003...` creatureLogic `[reg+0xb8]` accesses are `Body+0xb8` owner pointers, not Slot
  `m_type`; do not confuse them.
