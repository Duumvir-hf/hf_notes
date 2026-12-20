# Creating a standalone plane body in a tactical battle (1.163)

Read-only Ghidra pass on `Highfleet.exe.unpacked.exe v1.163` (project `HighfleetServer`), 2026-12-12.
No renames, no comments, no `create_function`, no `save_program`, no program switch.
Program verified as 1.163 before and after (`currentProgram.getName()` = `Highfleet.exe.unpacked.exe`,
executable path `/D:/Games/Highfleet/Highfleet v1.163/Highfleet.exe.unpacked.exe`).

Companion note: `ownerless-plane-launch.md` (arming, modes, parking). This note covers **body creation**
and **corrects three address/slot mistakes** in that note (see §9).

---

## 0. Short answers

1. `DefinePart` is `void* DefinePart(void* allPartLibrary /*RCX*/, char* moid /*RDX*/, void* categoryLibrary /*R8*/, int count /*R9D*/)`.
   The "all parts" library is the global `ALL_PARTS` = `*(void**)0x143a139f0`, a plain **Node** named
   `"LIB_EDITOR"` loaded from `Libraries/parts.seria`. The category/parent argument is the global node
   `Level_m_world` = `*(void**)0x147fc6f88`. `count` must be non-zero. Lookup is
   `allPartLibrary->vtable[+0xc8](lib, moid)`; **not found → returns 0, no log, no exception.**
2. The plane part moid is exactly the craft name: **`"CRAFT_T7"`** and **`"CRAFT_LA29"`**. Both are used
   verbatim as `DefinePart` moids in `DefineEditorParts` and as the craft keys of `PLANE_TLL` in
   `LoadPlaneLoadouts`. A Body's own moid lives at **Body+0x190** (`oid`, an `EscadraName`), and
   `Node_FindByOid` — the function that matches it — compares that exact field. So a mod can read
   `+0x190` from a carrier's plane part and pass its char data to `DefinePart`.
3. `DefinePart` clones the library Body with `Body_CopyConstructor` → `Body_DeepCopyFields`, which copies
   `logic` (+0x3c4), `partIndex` (+0x188), `oid` (+0x190), `count`, `craftActivated`, sprites, slots and
   (if present) the `aircraftLogic`. `+0x3c4` comes from the `m_logic` property of the part definition in
   `parts.seria`; for the two craft parts it is 500 (see §3.3 for the evidence chain and the one open
   runtime check). `+0x3f8` (`logicS1`, the loadout name) is **empty** on a library part — `Body_CopyConstructor`
   initialises it to the empty SSO string and `Body_DeepCopyFields` does not copy it.
4. Alternative: `CopyObject(src)` `0x1401bfd00` → `Body_CopyConstructor` `0x140015690` (+ `Body_DeepCopyFields`
   `0x140017e70`, + `Node_CopyFields` `0x14027f620`). It **clears the master Link** on the clone and copies the
   owner Link's *id* only, so the clone must be re-parented by hand. `DefinePart` is strictly better.
5. `Body_SetLinearVelocity` is `0x140051e20`, `void(Body* RCX, float vx /*XMM1*/, float vy /*XMM2*/)` —
   two floats **by value in XMM1/XMM2**, not a pointer. Heading: `Body_SetAngle` `0x140051850`,
   `void(Body* RCX, float angle /*XMM1*/, radians)`.
6. `BattleSpawner_SpawnCraftsVsMissile` `0x1402d0d20` is the model: `DefinePart(ALL_PARTS, <EscadraString
   data of creature+0x2b8>, Level_m_world, 1)` at `0x1402d0f20..0x1402d0f4c`, then position / angle /
   logic id / meta / owner link / `Link` push.
7. Arena bounds: `0x1403c2bc0` = **X high**, `0x1403c2bc4` = **Y high**, `0x1403c2bc8` = **X low**,
   `0x1403c2bcc` = **Y low** (the previous note had the two X values swapped).
   `AircraftLogic_CheckOutOfBounds` uses `0x143a1c368` = X high, `0x143a1c36c` = Y high,
   `0x143a1c370` = X low, `0x143a1c374` = Y low, margin `50.0` at `0x140352824`, `0.0` disables a side.
8. Ticking: `BodyArray_RebuildFromGlobalNode` `0x140286cf0` fills the global body array from
   `Level_m_world+0x100`; `World_ThermalPass` `0x140127810` loops that array and calls
   `body->vtable[+0xa8]` = `Part_UpdateDispatch` `0x140054b20`, which calls `body->vtable[+0x1e8]` =
   `creatureLogic` `0x140033b90` **only when `*(u8*)(body+0x3c8) != 0`**. In `creatureLogic`, logic id 500
   dispatches (jump table) to `0x140038ea4`, which runs a **take-off state machine on `body+0x3cc`**
   (1 → 2 → 3 → 10); `AircraftLogic_Tick` `0x14000f7a0` is called **only in the `+0x3cc == 10` state**
   (`0x140038f75`). A global-node child that belongs to no creature is ticked and drawn normally —
   nothing in this chain consults a creature.

---

## 1. `DefinePart` `0x14021b190` — exact signature and behaviour

### 1.1 Disassembly (whole function, 0xa7 bytes)

```text
14021b190  MOV qword ptr [RSP+0x10],RSI
14021b195  PUSH RDI
14021b196  SUB RSP,0x20
14021b19a  MOV ESI,R9D                    ; ESI = count
14021b19d  MOV RDI,R8                     ; RDI = categoryLibrary
14021b1a0  TEST RCX,RCX ; JZ ret0          ; allPartLibrary null -> 0
14021b1a9  TEST RDX,RDX ; JZ ret0          ; moid null -> 0
14021b1ae  TEST R9D,R9D ; JZ ret0          ; count == 0 -> 0
14021b1b3  MOV RAX,qword ptr [RCX]
14021b1b6  CALL qword ptr [RAX+0xc8]       ; lib->vtable[+0xc8](lib, moid)  -- the moid lookup
14021b1bc  TEST RAX,RAX
14021b1bf  JZ ret0                         ; not found -> 0  (NO log, NO exception)
14021b1c1  MOV RCX,RAX
14021b1c9  CALL 0x1401bfd00                ; CopyObject(src)
14021b1ce  MOV RBX,RAX
14021b1d1  TEST RAX,RAX ; JZ 14021b218     ; clone failed -> return 0
14021b1d6  MOV R8,qword ptr [RAX]
14021b1d9  XOR EDX,EDX
14021b1db  MOV RCX,RAX
14021b1de  CALL qword ptr [R8+0x80]        ; clone->vtable[+0x80](clone, 0) = Body_Relink(clone, 0)  -- detach
14021b1e5  MOV DL,0x1
14021b1e7  MOV RCX,RBX
14021b1ea  CALL 0x140280840                ; AssignRandomId(clone, descend = 1)
14021b1ef  MOV RDX,qword ptr [RBX]
14021b1f2  MOV RCX,RBX
14021b1f5  CALL qword ptr [RDX+0x88]       ; clone->vtable[+0x88](clone) = Body::Load
14021b1fb  MOV dword ptr [RBX+0x7a8],ESI   ; clone->count = count
14021b201  TEST RDI,RDI ; JZ 14021b218     ; no categoryLibrary -> return clone
14021b206  MOV RAX,qword ptr [RDI]
14021b209  XOR R9D,R9D
14021b20c  XOR R8D,R8D
14021b20f  MOV RDX,RBX
14021b212  MOV RCX,RDI
14021b215  CALL qword ptr [RAX+0x50]       ; categoryLibrary->vtable[+0x50](cat, clone, 0, 0)
14021b218  MOV RAX,RBX ... RET
14021b22b  ... XOR EAX,EAX ; RET           ; the null path
```

### 1.2 Arguments

| reg | meaning | value for a standalone plane |
|---|---|---|
| `RCX` | `allPartLibrary` | `*(void**)0x143a139f0` (`ALL_PARTS`) |
| `RDX` | `char*` moid, NUL-terminated | `"CRAFT_T7"` / `"CRAFT_LA29"`, or the char data of a carrier plane part's `oid` |
| `R8` | `categoryLibrary` (the parent to insert into) | `*(void**)0x147fc6f88` (`Level_m_world`) |
| `R9D` | `count` (written to `Body+0x7a8`) | `1` — **must be non-zero** |

Return: `RAX` = the new `Body*`, or `0`.

### 1.3 The "all parts" library

`PreLoadLibraries?` `0x140233710`:

```text
140233774  MOV ECX,0x128
140233779  CALL 0x140334094            ; New(0x128)
14023378a  CALL 0x14027f200            ; Node::Node
140233794  MOV qword ptr [0x143a139f0],RAX   ; ALL_PARTS = the new Node
14023379b  LEA RCX,[RAX+0xc8]
1402337a2  MOV R8D,0xa
1402337a8  LEA RDX,[0x14036bdb0]       ; "LIB_EDITOR"
1402337af  CALL 0x1400056e0            ; CopyString(ALL_PARTS->name, "LIB_EDITOR", 10)
1402337b4  LEA RDX,[0x14035c0c8]       ; "Libraries/parts.seria"
1402337bb  MOV RCX,qword ptr [0x143a139f0]
1402337c2  CALL 0x140225930            ; LoadSeriaFile
140233804  ... CALL qword ptr [RAX+0x80]    ; Node::Relink(self)
140233811  MOV DL,1 ; CALL 0x140280840    ; AssignRandomId(ALL_PARTS, 1)
140233827  CALL qword ptr [RAX+0x88]       ; Node::Load
```

So `ALL_PARTS` is a **Node** (`NodeVFTABLE` `0x140372a40`, size `0x128`) and the part definitions —
including each part's `oid` and `m_logic` — come from **`Libraries/parts.seria`**, not from the image.
That is why no `MDL_*` / `CRAFT_*` moid table exists in `.rdata`; only the two craft names are present
as code literals (see §2).

### 1.4 The moid lookup

`ALL_PARTS` is a Node, so `vtable[+0xc8]` is **`Node::RecursiveSearchChildren` `0x140280370`**:

```c
Node * Node::RecursiveSearchChildren(Node *this, char *moid)
{
  if (this->childrenNumber != 0 && this->children->next != this->children) {
    do {
      Node *child = pDVar3->data; pDVar3 = pDVar3->next;
      Node *r = child->vtable[+0xc8](child, moid);   // virtual dispatch per child
      if (r != 0) return r;
    } while (pDVar3 != this->children);
  }
  return 0;
}
```

Children are `Body` objects, so their `vtable[+0xc8]` is **`Node_FindByOid` `0x14002e290`**
(Body vtable `0x140352a30`, slot `+0xc8`):

```c
Body * Node_FindByOid(Body *this, char *param_2)
{
  size_t n = strlen(param_2);
  EscadraName *buf = &this->oid;                       // Body+0x190
  if (0xf < this->oid.maxLength) buf = this->oid.buffer.ptr;
  if (this->oid.length == n && memcmp(buf, param_2, n) == 0) return this;
  return Node::RecursiveSearchChildren(&this->base, param_2);
}
```

Properties:
* Depth-first over the whole library subtree; **the root itself is never compared** (only children).
* Exact length + `memcmp`; case-sensitive, no prefix matching.
* Not found → `0` propagates to `DefinePart`, which returns `0` silently.
* A `char*` is required — **not** an `EscadraName*`. Callers must resolve the string themselves
  (see the `BattleSpawner` pattern in §6).

### 1.5 After the lookup

| step | call | effect |
|---|---|---|
| clone | `CopyObject(src)` `0x1401bfd00` | `New(0xa40)` + `Body_CopyConstructor` `0x140015690` |
| detach | `clone->vtable[+0x80](clone, 0)` = `Body_Relink` `0x14004b880` | `Node::Relink(clone, clone)`; relinks master/owner/routes/slots/`logicL1Saved` against itself |
| ids | `AssignRandomId(clone, 1)` `0x140280840` | fresh `m_id`, descends into children |
| resources | `clone->vtable[+0x88](clone)` = `Body::Load` `0x14004a040` | `Sprite_Load` on mask + sprites, then `Node::Load` (children) |
| count | `*(int*)(clone+0x7a8) = count` | `Body::count` |
| parent | `categoryLibrary->vtable[+0x50](cat, clone, 0, 0)` | for `Level_m_world` (a Node) this is **`Node::add` `0x14027f970`** |

`Node::add` sets `child->state (+0x48) = 2` when `child->vtable[+0x70]() > 0` and the state is not
already 2 (`0x14027faa0..0x14027fab3`), which is exactly what makes the body "active" for the tick
(§8). Note the clone's master Link was cleared by `Node_CopyFields` (§4), so `Node::add` succeeds.

---

## 2. The plane part moid

### 2.1 The two craft moids (verified)

`DefineEditorParts` `0x1400d0ac0` (called from the Shipworks/editor path) fills the craft library:

```text
1400d190c  ...  DefinePart(ALL_PARTS, "CRAFT_LA29", CraftLibrary, 1)   ; literal at 0x14035bc50
1400d19xx  ...  DefinePart(ALL_PARTS, "CRAFT_T7",   CraftLibrary, 1)   ; literal at 0x14035bc60
```

Both calls pass the literal as `RDX` (`char*`) and the same `ALL_PARTS` global as `RCX`
(xrefs `1400d190c`, `1400d0b4b`, … all read `0x143a139f0`).

`LoadPlaneLoadouts` `0x1401af830` (called once from `PrepareMainLoop`) registers exactly the same two
strings as the craft keys of `PLANE_TLL` (`0x143a13c50`):

```text
local_d8.ptr = "CRAFT_LA29";  AddPlane(&PLANE_TLL, &local_170, &local_d8);
local_d8.ptr = "CRAFT_T7";    AddPlane(&PLANE_TLL, &local_170, &local_d8);
```

So the complete set of plane-part moids in this build is `{"CRAFT_LA29", "CRAFT_T7"}`.

### 2.2 Which Body field holds the moid

Body struct (`/Body`, size `0xa40`) — relevant fields:

| offset | type | name |
|---|---|---|
| `+0x048` | `int` | `state` (Node) |
| `+0x080` | `Link` | `master` (node at `+0x88`) |
| `+0x0b0` | `Link` | `owner` (node at `+0xb8`) |
| `+0x100` | `DLL<Node>*` | `children` |
| `+0x128` / `+0x12c` | `float` | `positionX` / `positionY` |
| `+0x130` / `+0x134` | `float` | `velocityX` / `velocityY` |
| `+0x138` | `float` | `angle` |
| `+0x178` | `b2Body*` | `b2b` |
| **`+0x188`** | `int` | **`partIndex`** (stats / part index) |
| **`+0x190`** | `EscadraName` | **`oid`** — the part's own moid |
| `+0x1c0` | `ulonglong` | `meta` |
| `+0x1f0` | `int` | `layer` |
| `+0x248` | `float` | `alignment` |
| `+0x259` | `byte` | `isRightDirection` |
| `+0x3c4` | `int` | `logic` (500 = plane) |
| `+0x3c8` | `byte` | `logicActive` |
| **`+0x3f8`** | `EscadraName` | **`logicS1`** — the loadout name |
| `+0x4a8` / `+0x4b0` | `Link` / node | the **owner** link of a launched plane |
| `+0x7a8` | `int` | `count` |
| `+0x7ad` | `byte` | `isBlueprint` |
| `+0x890` | `byte` | `craftActivated` |
| `+0xa20` | `AircraftLogic*` | `aircraftLogic` |

`EscadraName` is `0x20` bytes: `buffer` at `+0x00` (16-byte inline SSO **or** a `char*`),
`length` at `+0x10`, `maxLength` at `+0x18`. Therefore:

* read the moid: `const char* m = (*(size_t*)(part+0x1a8) > 0xf) ? *(char**)(part+0x190) : (char*)(part+0x190);`
* read the loadout: same pattern at `+0x3f8` / `+0x408` / `+0x410`.

### 2.3 Can a mod read the moid off a carrier's plane part and re-`DefinePart` it?

**Yes — verified by construction.**

* The moid used by `DefinePart` and the field compared by `Node_FindByOid` are the same field
  (`Body+0x190`). `Node_FindByOid` is the only matcher in the lookup chain.
* A part is created from the library by `DefinePart`, which clones the library entry; `Body_DeepCopyFields`
  copies `oid` verbatim (`CopyString(&param_1->oid, src, src->oid.length)`), and `Creature` attach /
  detach paths use `Creature_RefreshPartFromDefinition` / `Body_ResetPartToDefinition` which restore
  from the definition. No code path rewrites `+0x190` to a different name (the only `+0x190` writers on
  a `Body` are `Body_CopyConstructor` / `Body_DeepCopyFields` / `Body_DeserializeHeaderProperty`).
* `Aircraft_ArmAndLaunch` itself looks the plane up by `plane+0x190` in `PLANE_TLL`
  (`RbTree_EscadraNameLowerBound(&PLANE_TLL, &local_d8, param_1 + 0x32)` where `0x32*8 = 0x190`),
  confirming that a carrier's plane part still carries the library moid at launch time.

So: `moid = moidOf(carrierPlanePart)` → `DefinePart(ALL_PARTS, moid, Level_m_world, 1)` yields a body
with the same definition (sprites, mesh, `partIndex`, `logic`, physics) as the carrier's part.

### 2.4 Other moid-like strings found in the image (for reference)

`"CRAFT_T7"` `0x14035bc60`, `"CRAFT_LA29"` `0x14035bc50`, `"CRAFT_DEBRIS"` `0x140353ed0`,
`"CRAFT_NAR"` `0x14036a0e0`, `"CRAFT_GPB"` `0x14036a3e0`, `"CRAFT_GUN"` `0x14036a438`,
`"CRAFT_AAM"` `0x14036a488`, `"MAP_CRAFT"` `0x14035f080`, `"craftOid"` `0x140376198` (a `Slot`
serialisation key, `Slot_SerializeToStream`). All other `MDL_*` moids are literals inside
`DefineEditorParts` (hull/armour/fuel/ammo/leg/engine/gun/sensor/expendable/defence/generator/quarters/emergency).

---

## 3. What a `DefinePart` clone comes out with

### 3.1 `logic` (+0x3c4)

`Body_DeepCopyFields` `0x140017e70` copies it field by field:

```c
param_1->logic       = param_2->logic;        // +0x3c4
param_1->logicActive = param_2->logicActive;  // +0x3c8
param_1->partIndex   = param_2->partIndex;    // +0x188
CopyString(&param_1->oid, src, param_2->oid.length);   // +0x190
param_1->count       = param_2->count;        // +0x7a8
param_1->craftActivated = param_2->craftActivated;     // +0x890
```

The library value comes from the part definition's **`m_logic`** property, deserialised in
`Body::Body_DeserializeHeaderProperty` `0x140025240` (Body vtable `+0x28`):

```text
1400262f4  CMP R14,0x7
1400262fd  LEA RDX,[0x1403530d8]        ; "m_logic"
140026304  CALL 0x14033659a             ; memcmp
14002631a  CALL qword ptr [0x140351688] ; atoi
140026320  MOV dword ptr [RSI+0x3c4],EAX
```

**Verified statically:** `+0x3c4` is the `m_logic` property; `Body_InitDefaultFields` (`0x14004972b`)
only writes a default and the clone overwrites it from the definition.

**Not verified statically (needs a runtime check):** that `parts.seria` stores `m_logic = 500` for
`CRAFT_T7` / `CRAFT_LA29`. The supporting inference is strong:
`Creature_CalculateStats` (`0x140080909`, `0x1400809fb`), `Creature_AccumulatePartStats` (`0x1400727f3`),
`AiShip_BuildThreatList` (`0x140062b1a`), `Creature_RestoreDetachedParts` (`0x140062e92`),
`AircraftFormation_Update` (`0x140009318`), `Body_UpdateRenderTransform` (`0x14004dd6b`) and
`b2CFilter_ShouldCollide` (`0x140285da1`) all test `+0x3c4 == 0x1f4` for *library-derived* plane parts,
and the Shipworks craft library is built from those very same library entries. A mod should assert
`*(int*)(body+0x3c4) == 500` after the call and fall back to writing `500` itself if not.

### 3.2 `partIndex` (+0x188)

`Body_CopyConstructor` sets `partIndex = -1`, then `Body_DeepCopyFields` overwrites it from the source.
`Aircraft_ArmAndLaunch` feeds it to `GetStats` (`GetStats((int)param_1[0x31])`, `0x31*8 = 0x188`) to
read the nominal speed at `stats+0x158`. `AircraftLogic_Mode6_ParkOutOfBounds` uses it as the RbTree key
for the returned-group maps. **Verified:** a clone has a valid `partIndex` inherited from the library
entry; the mod does not need to set it.

### 3.3 `state` (+0x48)

`Body_CopyConstructor` / `Node::Node` initialise it; `Node::add` (the last step of `DefinePart`) forces
it to `2` when it is not already 2 (`0x14027faa0..0x14027fab3`). `2` satisfies both
`vtable[+0x70]() > 1` (body-array admission) and `vtable[+0x78]()` (`state >= 2`, the "active" test).
**Verified.**

### 3.4 The loadout string (+0x3f8)

`Body_CopyConstructor` explicitly clears it:

```c
(param_1->logicS1).length = 0;
(param_1->logicS1).maxLength = 0xf;
(param_1->logicS1).buffer.array[0] = '\0';
```

and `Body_DeepCopyFields` never touches it. So a `DefinePart` clone has an **empty** `logicS1`.
`Aircraft_ArmAndLaunch` then looks the empty name up in `PLANE_LOADOUTS` (`0x143a15a60`), does not find
it, and arms **only `ITEM_GUN37`** (it even inserts an empty-keyed node into the tree — harmless but
ugly). **Verified.** The mod must write a real loadout name before arming (§7 step 2).

### 3.5 Valid loadout names

From `LoadPlaneLoadouts` `0x1401af830` (`PLANE_LOADOUTS` `0x143a15a60`):

| craft | loadout names |
|---|---|
| `CRAFT_LA29` | `LOADOUT_LA29_GUN37`, `LOADOUT_LA29_FAB100`, `LOADOUT_LA29_FAB250`, `LOADOUT_LA29_NURS122` |
| `CRAFT_T7` | `LOADOUT_T7_GUN37`, `LOADOUT_T7_FAB100`, `LOADOUT_T7_FAB250`, `LOADOUT_T7_NURS122`, `LOADOUT_T7_NURS340`, `LOADOUT_T7_K13` |

The literal addresses in `.rdata` are `0x14036a4f8` … `0x14036a620`.

---

## 4. Alternative creation path: `CopyObject` / `Body_CopyConstructor`

### 4.1 The chain

```text
CopyObject(src)                 0x1401bfd00   ISerializable* CopyObject(ISerializable* src)
  -> switch (src->code)
     case CODE_BODY: New(0xa40); Body_CopyConstructor(dst, src)
Body_CopyConstructor             0x140015690   Body* (Body* dst, Body* src)
  -> Node::Node(dst); dst->vtable = &BodyVFTABLE; ... Body_InitDefaultFields(dst); Body_DeepCopyFields(dst, src)
Body_DeepCopyFields              0x140017e70   Body* (Body* dst, Body* src)
  -> Node_CopyFields(dst, src)   0x14027f620
```

### 4.2 What `Node_CopyFields` does to the links

```c
this->m_id = src->m_id;
SetLink(&this->master, (Node*)0);      // master Link is CLEARED on the clone
this->owner.id = src->owner.id;        // owner Link: only the id is copied, the node pointer is not
CopyString(&this->name, ...);
this->desowningTime = src->desowningTime;
if (this->childrenNumber != 0) clearLinkedList__(&this->children);
if (QWORD_1403c176c._4_1_ && src->childrenNumber != 0) {     // global "copy children" option
    for each child: node = CopyObject(child);
        if (node->master.node == 0) { AssignRandomId if needed; SetLink(&node->master, this); insert; }
}
if (QWORD_1403c176c._5_1_) { ... joints: CopyObject + SetLink(&joint->master, this) ... }
```

Consequences for a mod that clones a **carrier's** plane part:

* **master (`Node+0x80`, node `+0x88`) is cleared** → the clone is parentless, so the mod must call
  `Level_m_world->vtable[+0x50](Level_m_world, clone, 0, 0)` (= `Node::add`) itself.
* **owner (`Node+0xb0`, node `+0xb8`) keeps the carrier's id** but has a null node pointer. The first
  `Body_Relink` / `Node::Relink` resolves it via `Link::Relink` `0x140195010`
  (`RecursiveFindByID(root, id)`) and, not finding it, **nulls the id and logs
  `"ERR: Link::relink failed, with id = %I64i."`**. So a `CopyObject` + `Relink(0)` + `Node::add`
  sequence produces a clean owner-less clone — the same thing `DefinePart` does.
* **children** are deep-copied only when the global option byte `QWORD_1403c176c+4` is set. A plane
  part normally has no children.
* **`aircraftLogic` (+0xa20) is deep-copied** when the source has one (`New(0x1b0)` +
  `AircraftLogic_Constructor` + `Body_CopyFields`). Cloning an *armed* plane therefore produces a clone
  with a live logic that `Aircraft_ArmAndLaunch` will then **skip** (`if (param_1[0x144] != 0) goto tail`).
  A mod cloning a carrier's armed part must destroy the cloned logic first
  (`logic->vtable[0](logic, 1); body+0xa20 = 0;`) — or just use `DefinePart`, which starts from an
  unarmed library entry.
* The parent's children list is **not** modified by `CopyObject`; only `Node::add` inserts.

### 4.3 Verdict

`DefinePart` is the right path. It is `CopyObject` + `Body_Relink(0)` + `AssignRandomId(1)` +
`Body::Load` + `count` + `Node::add`, i.e. everything the mod would have to do by hand, and it starts
from a clean library entry rather than from a live carrier part.

---

## 5. Velocity and heading

### 5.1 `Body_SetLinearVelocity` `0x140051e20`

```text
140051e20  ... SUB RSP,0xc0
140051e45  MOVAPS XMM7,XMM1                ; vx
140051e48  MOVAPS XMM6,XMM2                ; vy
140051e4e  MOV RBX,RCX                     ; body
140051e51  MOVSS dword ptr [RCX+0x130],XMM7 ; body->velocityX
140051e59  MOVSS dword ptr [RCX+0x134],XMM6 ; body->velocityY
   ... NaN/Inf checks -> "CHECK ERROR: ... Body.cpp 0x2163/0x2164" ...
140051f00  MOV RAX,qword ptr [RBX+0x178]    ; b2b
140051f0f  MOVSS XMM2,dword ptr [0x1403c0e10]  ; world scale
140051f1a  MULSS XMM2,XMM6 ; MULSS XMM3,XMM7
   ... if |v|^2 > 0 and the b2Body is not static: set b2Body flag 0x2, zero m_sleepTime ...
140051f59  MOVSS dword ptr [RAX+0x40],XMM3 ; b2Body->m_linearVelocity.x
140051f5e  MOVSS dword ptr [RAX+0x44],XMM2 ; b2Body->m_linearVelocity.y
```

**Signature (verified):** `void Body_SetLinearVelocity(Body* RCX, float vx /*XMM1*/, float vy /*XMM2*/)`.
Two floats **by value in XMM1 / XMM2** — no pointer, no Vec2 struct. It writes `Body+0x130` / `+0x134`
and the Box2D linear velocity (scaled by `*(float*)0x1403c0e10`).

### 5.2 The model call site (`AircraftFormation_StartZigzagRun` `0x14000da20`)

```text
14000dc60  MOV RAX,qword ptr [RDI]
14000dc63  MOV RBX,qword ptr [RSI+RAX]        ; body = bodies[i]
14000dc67  MOV RAX,qword ptr [RSP+0x30]
14000dc6c  LEA RDX,[RAX+RCX*8]               ; &cursor[i]
14000dc70  MOV RCX,RBX
14000dc73  CALL 0x1400520b0                   ; setXposYpos(body, &cursor[i])
14000dc78  MOV RAX,qword ptr [RBX+0xa20]       ; logic
14000dc7f  MOVSS XMM1,dword ptr [RAX+0x64]     ; speed = logic+0x64
14000dc84  MOVAPS XMM2,XMM1
14000dc87  MULSS XMM2,XMM8                     ; vy = speed * dir.y
14000dc8c  MULSS XMM1,XMM7                     ; vx = speed * dir.x
14000dc90  MOV RCX,RBX
14000dc93  CALL 0x140051e20                   ; Body_SetLinearVelocity(body, vx, vy)
```

### 5.3 Heading / rotation

| function | address | signature |
|---|---|---|
| `Body_SetAngle` | `0x140051850` | `void(Body* RCX, float angle /*XMM1*/, radians)` — writes `Body+0x138`, recomputes the 2×2 matrix at `Body+0x8fc..+0x908` (`[cos, -sin, sin, cos]`), `b2Body_SetTransform` when `+0x178 != 0` |
| `Body_SetAngularVelocity` | `0x140051760` | `void(Body* RCX, float /*XMM1*/)` |
| `Body_UpdateRotationMatrix` | `0x140051960` | recomputes the matrix from `+0x138` |
| `Node_UpdateRotationMatrixFromAngle` | `0x1400490d0` | same, Node-level |

`Body_SetAngle` is what `BattleSpawner_SpawnCraftsVsMissile` uses for its ground bodies
(`0x1402d0fc3 CALL 0x140051850`) and what the plane take-off state 2 uses
(`0x140039340 CALL 0x140051850`, angle `±pi/2` chosen from `Body+0x259`).

---

## 6. Model call site: `BattleSpawner_SpawnCraftsVsMissile` `0x1402d0d20`

The whole creation block, verbatim (`0x1402d0f20 .. 0x1402d1048`):

```text
; --- the moid is an EscadraName living on the creature at +0x2b8 -------------
1402d0f20  LEA RDX,[RDI+0x2b8]              ; &creature->name  (EscadraName: data at +0x2b8)
1402d0f27  CMP qword ptr [RDI+0x2d0],0x10   ; maxLength (at +0x2b8+0x18) > 0x10 ?
1402d0f2f  JC  0x1402d0f38                  ;   no  -> use the inline buffer
1402d0f31  MOV RDX,qword ptr [RDI+0x2b8]    ;   yes -> use the heap char*
1402d0f38  MOV R9D,0x1                       ; count = 1
1402d0f3e  MOV R8,qword ptr [0x147fc6f88]    ; categoryLibrary = Level_m_world
1402d0f45  MOV RCX,qword ptr [0x143a139f0]   ; allPartLibrary  = ALL_PARTS
1402d0f4c  CALL 0x14021b190                  ; DefinePart
1402d0f51  MOV RBX,RAX
1402d0f54  TEST RAX,RAX ; JZ 0x1402d104d      ; null -> skip this entry entirely

; --- position ----------------------------------------------------------------
1402d0f87  CMP byte ptr [0x1403c2b69],0x0
1402d0f90  MOVSS XMM1,dword ptr [0x1403c2bc0] ; X high  (side A)
1402d0f9a  MOVSS XMM1,dword ptr [0x1403c2bc8] ; X low   (side B)
1402d0fa2  MOVAPS XMM2,XMM0                   ; y (random in [-2000, -1800] or a random negative)
1402d0fa5  MOV RCX,RBX
1402d0fa8  CALL 0x1400521f0                   ; safeSetBodyPosition(body, x, y)

; --- heading -----------------------------------------------------------------
1402d0fb4  JZ 0x1402d0fbc
1402d0fb6  MOVAPS XMM1,XMM10                  ; -pi/2
1402d0fbc  MOVAPS XMM1,XMM11                  ; +pi/2
1402d0fc0  MOV RCX,RBX
1402d0fc3  CALL 0x140051850                   ; Body_SetAngle(body, angle)

; --- logic id / flags / owner ------------------------------------------------
1402d0fc8  MOV dword ptr [RBX+0x3c4],0xa      ; logic = 10 (ground target)  <-- OVERRIDES the definition
1402d0fd2  MOV byte ptr [RBX+0x3c8],0x1       ; logicActive = 1
1402d0fd9  OR  qword ptr [RBX+0x1c0],0x15     ; meta |= 0x15
1402d0fe1  CMP dword ptr [RDI+0x298],0x0
1402d0fe8  JZ  0x1402d0ff9
1402d0fea  LEA RCX,[RBX+0x4a8]
1402d0ff1  MOV RDX,RDI
1402d0ff4  CALL 0x140194de0                   ; SetLink(body+0x4a8, creature)  -- owner link

; --- register in the scene's Link vector -------------------------------------
1402d0ff9  MOV RDX,RBX
1402d0ffc  LEA RCX,[RSP+0x68]
1402d1001  CALL 0x140194bd0                   ; Link_ConstructFromBody(&tmp, body)
1402d1007  ... push the Link into CVec<Link> 0x147fc73d8 .. 0x147fc73e8
```

Template takeaways for one standalone plane:

* `RDX` is the **char data** of an `EscadraName`, resolved with the `maxLength > 0x10` test — the mod
  must do the same when it reads `+0x190` off a carrier part.
* `R8` is `*(void**)0x147fc6f88` read from memory at call time (not a constant).
* The result is used immediately; `null` is handled by skipping.
* The spawner **overrides** `+0x3c4` (it wants a ground target, not the definition's logic) and sets
  `+0x3c8 = 1`. For a plane the mod should **not** override `+0x3c4` — it must stay 500 — but it
  **must** set `+0x3c8 = 1` (which `Aircraft_ArmAndLaunch` does anyway).

---

## 7. Level / arena bounds

### 7.1 `0x1403c2bc0 .. 0x1403c2bcc` (the "level" family)

| address | live symbol | meaning | proof |
|---|---|---|---|
| `0x1403c2bc0` | `lvlHighXHighY` | **X high** | `AircraftLogic_Mode6_ParkOutOfBounds` `0x14000debe`: `MOVSS XMM0,[0x1403c2bc0]; ADDSS XMM0,50; COMISS XMM1(=body+0x128),XMM0; JA park` — i.e. `x > HIGH+50` |
| `0x1403c2bc4` | `g_levelHighY` | **Y high** | `PlayerLaunchPlane` `0x14007a51d` reads it as the second component of the high corner |
| `0x1403c2bc8` | `lvlLowXLowY` | **X low** | `0x14000ded7`: `MOVSS XMM0,[0x1403c2bc8]; SUBSS XMM0,50; COMISS XMM0,XMM1; JBE ok` — i.e. `x < LOW-50` |
| `0x1403c2bcc` | `g_levelLowY` | **Y low** | `AircraftLogic_SetState` `0x14000edcf`: park `y = g_levelLowY - 500` |

`AircraftLogic_SetState` (`0x14000ebb0`) state 6/7 park point:

```c
Node_GetWorldPosition(body, &tmp);
park.x = ((float)tmp.x <= 0.0) ? lvlLowXLowY - 500.0 : lvlHighXHighY + 500.0;
park.y = g_levelLowY - 500.0;
setXposYpos(body, &park);
```

`PlayerLaunchPlane` (`0x14007a4c0`) builds the launch corners as
`low = { lvlLowXLowY.x + C1, g_levelLowY + C1 }`, `high = { lvlHighXHighY.x + C2, g_levelHighY }`
(`0x14007a4e5 / 0x14007a4f0 / 0x14007a4fb / 0x14007a51d`).

### 7.2 `AircraftLogic_CheckOutOfBounds` `0x140008540` (the "map" family)

Full disassembly (`0x140008540 .. 0x1400085ce`):

```text
140008544  MOVSS XMM1,[0x143a1c368]   ; lvlHighY  (symbol name is misleading: this is the X high bound)
140008552  MOVSS XMM2,[0x140352824]   ; 50.0 margin
14000855e  MOVSS XMM0,[RDX]           ; pos.x
140008562  ADDSS XMM1,XMM2 ; COMISS XMM0,XMM1 ; JA out
14000856b  MOVSS XMM1,[0x143a1c36c]   ; Y high
14000857a  MOVSS XMM0,[RDX+4]         ; pos.y
140008588  MOVSS XMM0,[0x143a1c370]   ; lvlLowY  (again: the X low bound)
140008597  SUBSS XMM0,XMM2 ; COMISS XMM0,[RDX] ; JA out
1400085a0  MOVSS XMM0,[0x143a1c374]   ; Y low
1400085af  SUBSS XMM0,XMM2 ; COMISS XMM0,[RDX+4] ; JA out
1400085b9  XOR AL,AL ; RET             ; in bounds
1400085c0  MOV EDX,R8D ; MOV RCX,(saved) ; CALL 0x14000ebb0   ; AircraftLogic_SetState(logic, param_3)
1400085c8  MOV AL,1 ; RET
```

| address | live symbol | meaning |
|---|---|---|
| `0x143a1c368` | `lvlHighY` | **X high** (`param_2[0]`) — the symbol name is wrong |
| `0x143a1c36c` | `DAT_143a1c36c` | **Y high** (`param_2[1]`) |
| `0x143a1c370` | `lvlLowY` | **X low** — symbol name is wrong |
| `0x143a1c374` | `DAT_143a1c374` | **Y low** |
| `0x140352824` | `DAT_140352824` | margin, `50.0` |

Signature: `bool AircraftLogic_CheckOutOfBounds(void* logic /*RCX*/, float* pos /*RDX*/, int state /*R8D*/)`.
A bound equal to `0.0` disables that side. Returns `true` and calls `AircraftLogic_SetState(logic, state)`
when out of bounds. The same four globals are used by `AircraftLogic_Update` (`0x14000b3c7`,
`0x14000b3d4`, `0x14000b3ea`, `0x14000b3f7`), `Body_ClampToLevelBounds`, `Body_IsInsideLevelBounds`,
`Scene_FitLevelBounds` and `Ship_ClampPartsAndVelocity`.

---

## 8. How a standalone body gets ticked

### 8.1 The chain

```text
BodyArray_RebuildFromGlobalNode  0x140286cf0   walks Level_m_world+0x100, appends to
                                               somethingBodyArray_ 0x143a33c90 (count 0x143a51150, cap 15000)
      admit test: *(byte*)(body+5) & 0xf == 0xf   (CODE_BODY)
               && body->vtable[+0x70]() > 1       (+0x70 = GetState() -> *(int*)(body+0x48))

World_ThermalPass                0x140127810   loops the array (0x140127990 .. 0x140127a11)
      per body: if body->vtable[+0x78]()           (+0x78 = Node_IsStateActive: *(int*)(body+0x48) >= 2)
      ... thermal bookkeeping ...
      0x1401279ff  CALL qword ptr [RAX+0xa8]      ; body->vtable[+0xa8] = Part_UpdateDispatch

Part_UpdateDispatch              0x140054b20   Body vtable slot +0xa8
      if (body->vtable[+0x78]()) {
          body->vtable[+0x1e0](body, dt);         // Part_Tick
          if (*(u8*)(body+0x3c8) != 0)            // logicActive  <-- GATE
              body->vtable[+0x1e8](body);        // creatureLogic
          Node::_FUN_14025f110(body, param_3);
      }

creatureLogic                    0x140033b90   Body vtable slot +0x1e8
```

### 8.2 `creatureLogic` dispatch (verified)

```text
140033c06  MOV RSI,RCX                     ; body
140033c11  MOV EBX,dword ptr [RCX+0x3c4]   ; logic id
140033c1c  CMP EBX,0x190 ; JG 0x140038d27
140033c28  JZ  0x140038767
140033c2e  DEC ECX ; CMP ECX,0xd1 ; JA return
140033c3c  MOVSXD RAX,ECX
140033c46  MOVZX EAX,byte ptr [RDX+RAX+0x45170]   ; index byte table (logic 1..210)
140033c4e  MOV ECX,dword ptr [RDX+RAX*4+0x4512c]  ; offset table
140033c58  JMP RCX

140038d27  CMP ECX,0x1004 ; JG ... ; JZ ...
140038d39  CMP ECX,0xce4  ; JG ... ; JZ ...
140038d4b  CMP ECX,0x2be  ; JG ... ; JZ ...
140038d5d  SUB ECX,0x1f4 ; CMP ECX,0xc9 ; JA return      ; logic 500..701
140038d79  MOVZX EAX,byte ptr [RDX+RAX+0x45264]
140038d81  MOV ECX,dword ptr [RDX+RAX*4+0x45244]
140038d8b  JMP RCX
```

Decoding the second table (`0x140045264` index bytes, `0x140045244` offsets) for logic 500..701:

| target | logic ids |
|---|---|
| `0x140038d8d` | 550 |
| **`0x140038ea4`** | **500** |
| `0x140039ffc` | 600 |
| `0x14003a92f` | 610 |
| `0x14003aa4b` | 620 |
| `0x14003aaae` | 700 |
| `0x14003ab6f` | 701 |
| `0x14004501f` (return) | 501–549, 551–599, 601–609, 611–619, 621–699 |

### 8.3 The logic-500 block: a take-off state machine on `body+0x3cc`

```text
140038ea4  CMP byte ptr [g_bGameTimeFreezeFlag 0x143a11909],0 ; JNZ return
140038eb1  MOV ECX,dword ptr [RSI+0x3cc]
140038eb7  SUB ECX,1 ; JZ 0x14003408f        ; +0x3cc == 1
140038ec0  SUB ECX,1 ; JZ 0x1400392e4        ; +0x3cc == 2
140038ec9  SUB ECX,1 ; JZ 0x140038f86        ; +0x3cc == 3
140038ed2  SUB ECX,7 ; JZ 0x140038f17        ; +0x3cc == 10
140038ed7  CMP ECX,1 ; JNZ return            ; +0x3cc == 11
```

| `body+0x3cc` | block | what it does |
|---|---|---|
| 0 | — | falls through the whole chain → **return, nothing happens** |
| 1 | `0x14003408f` | `MOV dword ptr [RSI+0x3cc],2` and return. (`Aircraft_ArmAndLaunch` sets `+0x3cc = 1` at `0x14002e980`.) |
| 2 | `0x1400392e4` | **take-off init.** `Node_GetRootPart(body)`; reads the owner `body+0x4b0` (`TEST RBX,RBX; JZ` — **null-safe**); if the owner exists, pushes a `Link` of the body into `owner+0x1528` (`VectorLink_PushBackAlt`); `Body_SetAngle(body, ±pi/2)` chosen from `body+0x259`; `Body_SetLinearVelocity(body, rootPart->velocityX, rootPart->velocityY)`; then sets `+0x3e4 = (int)*(float*)0x147fc735c`, `+0x1f0 (layer) = 1`, `+0x38c = 20000.0`, `+0x2dc = 0`, `+0x7f8 = 0`, **`+0x1c0 (meta) = 0x105`**, `+0x2c0 = 0`, `+0x7ac = 0`, `+0x864 = 0`, `+0x3d8 = angle`, `+0x92c = 20.0`, `+0x934 = +0x20c`, colour at `+0xa00`, and the `"thrust_01"` FX |
| 3 | `0x140038f86` | waits until `sqrtMagnitudeVector(body+0x130) >= *(float*)0x14035282c` **and** `body+0x3e8 == 0`, then `MOV dword ptr [RSI+0x3cc],0xa` and a random timer into `+0x3d0` (`0x140038fab..0x140038fdb`). Otherwise it applies thrust (`Vec2_Rotate` of `(0,-1)` by `body+0x138`, `ScaleVector` by `body+0x1d8`, `vtable[+0x170]`) plus a random jitter, and if the owner exists checks the distance to `owner+0x1840` against `owner+0x1850` (null-safe) |
| **10** | `0x140038f17` | if `*(float*)(body+0x564) <= 0.5` → falls to **`0x140038f75: MOV RCX,[RSI+0xa20]; CALL AircraftLogic_Tick`**; otherwise refreshes the 8-float array at `body+0x564` and then ticks |
| 11 | `0x140038ee0` | decrements the timer at `body+0x3d0`; when it reaches 0 → `body+0x3c8 = 0`, `body+0x3cc = 0` (the plane is switched off) |

`AircraftLogic_Tick` `0x14000f7a0` has exactly **one** call site in the whole image: `0x140038f7c`.

### 8.4 Answer

**Yes — a body that is a child of the global node but belongs to no creature is ticked and drawn
normally.** Verified:

* admission to the body array depends only on the `CODE_BODY` bits and `state > 1`;
* `Part_UpdateDispatch` gates only on `state >= 2` and `body+0x3c8 != 0`;
* `creatureLogic` gates only on `body+0x3c4` and `body+0x3cc`;
* none of the four steps reads a creature pointer. The only creature/owner-dependent code in the
  logic-500 path is the `owner+0x1528` push and the `owner+0x1840` distance check, both behind
  `TEST RBX,RBX; JZ`.
* The take-off sequence (1 → 2 → 3 → 10) runs on its own; the mod does not have to drive it.
  `Aircraft_ArmAndLaunch` already sets `+0x3c8 = 1` and `+0x3cc = 1`.

Practical consequence for positioning: state 2 **overwrites the angle** (`±pi/2` from `body+0x259`)
and **overwrites the velocity** with the root part's velocity (for a standalone body the root part is
the body itself, so this is a no-op if the mod set the velocity first, but the angle is *not* a no-op).
A mod that needs its own heading must either set `body+0x259` (`isRightDirection`) accordingly or write
`*(int*)(body+0x3cc) = 10` after arming to skip the take-off entirely — the latter skips the take-off
initialisation (`meta = 0x105`, `layer = 1`, thrust FX, `+0x38c`, …) and is **not verified** to behave
correctly.

---

## 9. Corrections to `ownerless-plane-launch.md`

| item | old note | this pass (verified) |
|---|---|---|
| X bounds | `lvlLowXLowY = 0x1403c2bc0`, `lvlHighXHighY = 0x1403c2bc8` | **`0x1403c2bc0` is X high, `0x1403c2bc8` is X low**; `0x1403c2bc4` = Y high, `0x1403c2bcc` = Y low. Proof: `0x14000debe` / `0x14000ded7` and `0x14007a4e5..0x14007a51d`. |
| vtable slots | "Body vtable `+0x68` is the trivial getter `int GetState() { return *(int*)(this+0x48); }` at `0x140005e50`" | `+0x68` = `0x140281080` (returns the master node's `vtable[+0x60]`, or 1 when there is no master). **`+0x70` = `0x140005e50` = `GetState()`**, `+0x78` = `0x140005e60` = `Node_IsStateActive` (`state >= 2`). The `Node::add` state-2 write calls `+0x70`. |
| plane case entry | "called from `creatureLogic`'s plane case purely on `body+0x3c4 == 500` and `body+0xa20 != 0`" | logic 500 jumps (table) to `0x140038ea4`, which dispatches on **`body+0x3cc`**; `AircraftLogic_Tick` runs only in the `+0x3cc == 10` state (`0x140038f75`). `+0x3cc` is set to 1 by `Aircraft_ArmAndLaunch` and the machine walks 1 → 2 → 3 → 10 by itself. |
| `CheckOutOfBounds` symbol names | `0x143a1c368` (x high) etc. — values right | values right, but the live symbols `lvlHighY` (`0x143a1c368`) / `lvlLowY` (`0x143a1c370`) are **X** bounds, not Y. |

---

## 10. The ordered call list

Create one standalone T-7 (or LA-29) plane body in a tactical battle, give it a loadout, arm it with
owner 0 and a target, set side 1.0, place it with a velocity toward the arena, and put it into
mode 3 / state 3.

```text
; ---------------------------------------------------------------- 1. create
;   void* DefinePart(void* allPartLibrary /*RCX*/, char* moid /*RDX*/,
;                    void* categoryLibrary /*R8*/, int count /*R9D*/)      0x14021b190
    RCX = *(void**)0x143a139f0          ; ALL_PARTS  (Node "LIB_EDITOR", Libraries/parts.seria)
    RDX = "CRAFT_T7"                    ; or "CRAFT_LA29"; or the char data of a carrier plane part's
                                        ;   oid at part+0x190:
                                        ;   (*(size_t*)(part+0x1a8) > 0xf) ? *(char**)(part+0x190)
                                        ;                                   : (char*)(part+0x190)
    R8  = *(void**)0x147fc6f88          ; Level_m_world  (the parent)
    R9D = 1                             ; count; MUST be non-zero
    CALL 0x14021b190
    RAX -> body, or 0 when the moid is unknown / count == 0        [VERIFIED]
    ; the body is already parented to Level_m_world and state (+0x48) == 2   [VERIFIED]

; ------------------------------------------------- 2. write the loadout name
;   EscadraName* CopyString(EscadraName* dst /*RCX*/, char* src /*RDX*/,
;                           size_t count /*R8*/)                          0x1400056e0
    RCX = body + 0x3f8                  ; logicS1  (empty on a library clone)
    RDX = "LOADOUT_T7_GUN37"            ; or _FAB100 / _FAB250 / _NURS122 / _NURS340 / _K13
                                        ; LA-29: LOADOUT_LA29_GUN37 / _FAB100 / _FAB250 / _NURS122
    R8  = strlen(name)                  ; e.g. 0x10 for "LOADOUT_T7_GUN37"
    CALL 0x1400056e0
    ; MUST happen BEFORE step 3: Aircraft_ArmAndLaunch reads +0x3f8 once,
    ; and an empty/unknown name arms only ITEM_GUN37                    [VERIFIED]

; ------------------------------------------------------------------- 3. arm
;   void Aircraft_ArmAndLaunch(Body* /*RCX*/, Node* owner /*RDX*/, Node* target /*R8*/,
;                              Vec2 lowCorner /*R9, 8 packed bytes*/,
;                              Vec2 highCorner /*[rsp+0x20], 8 packed bytes*/,
;                              float unused /*[rsp+0x28]*/)               0x14002e930
    RCX        = body
    RDX        = 0                      ; OWNER = 0
    R8         = targetNode             ; may be 0; stored as the logic's target Link (+0x150)
    R9         = *(u64*)&lowCorner      ; { lvlLowXLowY.x  (0x1403c2bc8), g_levelLowY  (0x1403c2bcc) }
    [rsp+0x20] = *(u64*)&highCorner     ; { lvlHighXHighY.x (0x1403c2bc0), g_levelHighY (0x1403c2bc4) }
    [rsp+0x28] = 0.0f                   ; forwarded but never read
    CALL 0x14002e930
    ; effects: body+0x4a8/0x4b0 owner Link = null; body+0x3c8 = 1; body+0x3cc = 1;
    ;         body+0xa20 = new AircraftLogic (0x1b0); loadout loaded from +0x3f8;
    ;         logic+0x168/+0x170 and +0x194/+0x19c = the corners;
    ;         AircraftLogic_InitAndPickMode -> mode (+0x118) and state (+0x190) from
    ;         stateSelectorAircraft_; logic+0xc8 (side) NOT written with owner 0;
    ;         logic+0x1ac = 0; body+0xf4 = -1.0; body+0x2dc = 50.0;
    ;         Level_m_world->vtable[+0x50](Level_m_world, body, 0, 0) = Node::add (no-op)  [VERIFIED]

; ------------------------------------------------------------------ 4. side
;   void Aircraft_SetSide(AircraftLogic* /*RCX*/, float side /*XMM1*/)     0x14000e680
    RCX  = *(void**)(body + 0xa20)      ; the logic
    XMM1 = 1.0f                         ; -> logic+0xc8 = 1, body+0x248 = 1.0
    CALL 0x14000e680
    ; MANDATORY with owner 0; side 0 is hostile to everybody           [VERIFIED]

; -------------------------------------------------------------- 5. position
;   void setXposYpos(Body* /*RCX*/, Vec2* pos /*RDX*/)                    0x1400520b0
    RCX = body
    RDX = &spawnPos                     ; { x, y } inside [lvlLowXLowY.x, lvlHighXHighY.x]
    CALL 0x1400520b0
    ; alternative: safeSetBodyPosition(body, x /*XMM1*/, y /*XMM2*/)      0x1400521f0  [VERIFIED]

; --------------------------------------------------------------- 6. heading
;   void Body_SetAngle(Body* /*RCX*/, float radians /*XMM1*/)             0x140051850
    RCX  = body
    XMM1 = heading                      ; e.g. atan2(arenaCentre - spawn)
    CALL 0x140051850
    ; CAVEAT: the take-off state 2 (0x140039340) overwrites the angle with
    ;   +-pi/2 chosen from body+0x259 (isRightDirection) one tick later.  [VERIFIED]

; -------------------------------------------------------------- 7. velocity
;   void Body_SetLinearVelocity(Body* /*RCX*/, float vx /*XMM1*/, float vy /*XMM2*/)  0x140051e20
    RCX  = body
    XMM1 = vx
    XMM2 = vy
    CALL 0x140051e20
    ; writes body+0x130/+0x134 and the b2Body linear velocity            [VERIFIED]
    ; note: the take-off state 2 copies the ROOT PART's velocity onto the body;
    ;   for a standalone body the root part is the body, so this is a no-op.  [VERIFIED]

; --------------------------------------------------------- 8. mode 3 / state 3
    *(int*)(*(void**)(body + 0xa20) + 0x118) = 3        ; mode = bomber   [VERIFIED field]
    ;   void AircraftLogic_SetState(AircraftLogic* /*RCX*/, int state /*EDX*/)  0x14000ebb0
    RCX = *(void**)(body + 0xa20)
    EDX = 3
    CALL 0x14000ebb0
    ; CAVEAT (VERIFIED): SetState branches on body+0x1f0 (layer). While layer == 0
    ;   (before the take-off state 2 runs) it sets layer = 7 and writes the state
    ;   WITHOUT the state-3 side effects. Call it after the plane has taken off
    ;   (body+0x3cc == 10), or write *(int*)(logic+0x190) = 3 directly.

; --------------------------------------------- 9. optional: skip the take-off
    *(int*)(body + 0x3cc) = 10           ; jumps straight to AircraftLogic_Tick  [OPEN]
    ; skips the take-off init (meta = 0x105, layer = 1, thrust FX, +0x38c = 20000,
    ; +0x2dc = 0, +0x3e4, +0x92c, +0x934, colour). Behaviour NOT verified.
```

### Per-step status

| # | step | status |
|---|---|---|
| 1 | `DefinePart(ALL_PARTS, "CRAFT_T7", Level_m_world, 1)` | **verified** (signature, globals, lookup, null path, parent + state side effects). **open**: that `parts.seria` really stores `m_logic = 500` for the two craft — assert `*(int*)(body+0x3c4) == 500` at runtime |
| 2 | `CopyString(body+0x3f8, loadout, len)` before arming | **verified** (signature, the empty default, the `PLANE_LOADOUTS` lookup, the exact loadout names) |
| 3 | `Aircraft_ArmAndLaunch(body, 0, target, low, high, 0.0f)` | **verified** (registers, owner-0 behaviour, `+0x3c8`/`+0x3cc`, `Node::add` no-op) |
| 4 | `Aircraft_SetSide(logic, 1.0f)` | **verified** (7 instructions) |
| 5 | `setXposYpos(body, &pos)` | **verified** |
| 6 | `Body_SetAngle(body, angle)` | **verified**, including the take-off overwrite caveat |
| 7 | `Body_SetLinearVelocity(body, vx, vy)` | **verified** (XMM1/XMM2, not a pointer) |
| 8 | mode 3 + `AircraftLogic_SetState(logic, 3)` | **verified** for the field offsets and the function; the layer-guard ordering caveat is **verified**, the resulting behaviour in mode 3 is **open** (see `ownerless-plane-launch.md` §3.2 — mode 3 needs a target at `logic+0x158` or it goes to state 5 → 7) |
| 9 | `body+0x3cc = 10` to skip take-off | **open** — not behaviourally verified |
| — | the arena-bound globals and their meaning | **verified** |
| — | the tick chain and the logic-500 take-off machine | **verified** |
| — | `DefinePart` result `+0x188` valid, `+0x48 == 2` | **verified** |
| — | drawing of a global-node child | **verified indirectly** (`Body_UpdateRenderTransform` `0x14004dd50` tests `+0x3c4 == 500` at `0x14004dd6b` with no creature/owner dependency; `Body_Draw` is body-level). Not run in game. |

### Hazards

1. `AircraftLogic_InitAndPickMode` (`0x14000ae90`) scans the level-object list `DAT_14801dd18..DAT_14801dd20`
   and calls `Node_GetWorldPosition(pNVar4, …)` on the result **without a null check** — an empty list
   crashes. Verified in the decompile.
2. `AircraftLogic_State6_SelectTarget` (`0x1400109c0`) reads `logic+0x3c4` (a `0x214` past-the-end read on
   a `0x1b0` object) at `0x140010a51` when `logic+0x108 != 0`. Keep a standalone plane out of formation
   groups. (Unchanged from the previous note.)
3. `AircraftLogic_Mode6_ParkOutOfBounds` / `AircraftFormation_Update` compute
   `index = side/100 - 1` and dereference a null root when the index is > 3; `logic+0xc8` must be
   `-x`, `0..99` or `100..400`.
4. A standalone body is in nobody's `+0x1528` detached-part vector, so
   `Creature_RestoreDetachedParts` will not restore it at battle end — the mod owns the body until the
   level is torn down. `Body_Destructor` frees `body+0xa20`, so do not free the logic separately
   without nulling `+0xa20`.
5. With owner 0 the take-off state 2 does **not** register the body in any owner's `+0x1528` vector
   (`TEST RBX,RBX; JZ` at `0x14003935d`), so nothing else will ever touch it.

---

## 11. Verified vs open

### Verified (read in the 1.163 image this pass)

* `DefinePart` disassembly, argument registers, the `ALL_PARTS` / `Level_m_world` globals, the
  `vtable[+0xc8]` lookup, and the silent `0` return when the moid is not found.
* `ALL_PARTS` is a plain Node named `"LIB_EDITOR"` loaded from `Libraries/parts.seria`
  (`PreLoadLibraries?` `0x140233710`).
* `Node::RecursiveSearchChildren` `0x140280370` and `Node_FindByOid` `0x14002e290` — the matcher
  compares `Body+0x190` (`oid`) with `strlen` + `memcmp`, and the root is never compared.
* `"CRAFT_T7"` / `"CRAFT_LA29"` are the plane-part moids (`DefineEditorParts` `0x1400d190c`; `PLANE_TLL`
  in `LoadPlaneLoadouts` `0x1401af830`); the complete loadout-name list.
* `Body` struct field names/offsets (`/Body`, `0xa40`) including `partIndex` `+0x188`, `oid` `+0x190`,
  `logic` `+0x3c4`, `logicActive` `+0x3c8`, `logicS1` `+0x3f8`, `count` `+0x7a8`, `aircraftLogic` `+0xa20`;
  `Node` (`0x128`) and `EscadraName` (`0x20`) layouts.
* `Body_CopyConstructor` / `Body_DeepCopyFields` / `Node_CopyFields`: which fields are copied, that the
  master Link is cleared, that the owner Link keeps only its id, that `logicS1` is **not** copied, and
  that `aircraftLogic` is deep-copied when present.
* `Body_SetLinearVelocity` `0x140051e20` takes two floats in `XMM1`/`XMM2`; `Body_SetAngle` `0x140051850`;
  `setXposYpos` `0x1400520b0`; `safeSetBodyPosition` `0x1400521f0`; `Aircraft_SetSide` `0x14000e680`.
* The `BattleSpawner_SpawnCraftsVsMissile` creation block verbatim (`0x1402d0f20..0x1402d1048`).
* The level-bound globals and their meanings (with disassembly proof) and the whole
  `AircraftLogic_CheckOutOfBounds` body.
* The tick chain `BodyArray_RebuildFromGlobalNode` → `World_ThermalPass` → `Part_UpdateDispatch` →
  `creatureLogic`, the `+0x3c8` gate, the `creatureLogic` jump tables, the logic-500 target
  `0x140038ea4`, and the full `body+0x3cc` take-off state machine including the single
  `AircraftLogic_Tick` call site.
* `AircraftLogic_InitAndPickMode`: mode at `logic+0x118`, state at `logic+0x190`, side at `logic+0xc8`
  written only when the owner is alive, `logic+0x1ac`, the run bounds at `+0x168`/`+0x170`/`+0x194`/`+0x19c`,
  and the mode table for `stateSelectorAircraft_` 0..4.
* `AircraftLogic_SetState`: the layer guard, the park-point formula, the state-5 bound clamping.

### Open / not verified

* That `parts.seria` stores `m_logic = 500` for `CRAFT_T7` / `CRAFT_LA29`. The property name and the
  destination offset are verified; the file content is not in the image. Assert at runtime.
* Whether a carrier's plane part really still has the library moid in `+0x190` at the moment of launch
  (strongly implied by `Aircraft_ArmAndLaunch`'s own `PLANE_TLL` lookup on `+0x190`, but not observed).
* Behaviour of a plane whose `body+0x3cc` is forced to 10 (take-off skipped).
* Whether mode 3 / state 3 on a standalone owner-less plane behaves as intended in a real battle.
* Whether `Libraries/parts.seria` is present and loaded in every scene the mod targets
  (`PreLoadLibraries?` calls `LogFatalError` and nulls `ALL_PARTS` when the load fails).
* Nothing here was run in the game; all of it is static analysis of the 1.163 image.
