# Owner-less plane launch: arming, flight, parking and relaunch without a carrier (1.163)

Read-only Ghidra pass on `Highfleet.exe.unpacked.exe v1.163` (project `HighfleetServer`), 2026-12-12.
No renames, no comments, no `save_program`, no program switch. Everything below is from
`decompile_function` / `batch_decompile` / `disassemble_bytes` / `get_xrefs_to` / bounded read-only
instruction scans (`run_script_inline`). The program was verified as 1.163 before and after
(`currentProgram.getName()` = `Highfleet.exe.unpacked.exe`, executable path
`D:/Games/Highfleet/Highfleet v1.163/...`; 1.151 prints `... v1.51`).

**Naming note.** The live program is annotated with names that differ from the older notes
(`carrier-plane-loadouts.md`, `plane-combat-modes-and-gunpods.md`). Both spellings are given below.

| address | current Ghidra name | name used in the older notes |
|---|---|---|
| `0x140267700` | `Aircraft_SpawnLineFormation` | `rep_140245ab0_New` |
| `0x14002e930` | `Aircraft_ArmAndLaunch` | `loadAmmoForAircraft` / `loadAmmoForAircraft__` |
| `0x14000e680` | `Aircraft_SetSide` | `FUN_14000e680` |
| `0x14000ae90` | `AircraftLogic_InitAndPickMode` | `rep_14000a600_AircraftLogic` |
| `0x14000ceb0` | `AircraftLogic_Mode6_Default` | `FUN_14000ceb0` |
| `0x14000bd50` | `AircraftLogic_Mode3_Bomber` | `AircraftLogic_Mode3_Bomber` |
| `0x14000b370` | `AircraftLogic_Update` (dispatcher) | `renderAircraftWeaponOutOfScreen_` |
| `0x14000fbc0` | `AircraftLogic_SelectTarget` | `aircraftStateHandler` |
| `0x1400109c0` | `AircraftLogic_State6_SelectTarget` | `FUN_1400109c0` |
| `0x14000de80` | `AircraftLogic_Mode6_ParkOutOfBounds` | `FUN_14000de80` |
| `0x140008540` | `AircraftLogic_CheckOutOfBounds` | `checkAircraftOutOfBounds` |
| `0x140009250` | `AircraftFormation_Update` | `AircraftFormationManager` |
| `0x14000e430` | `Aircraft_ResetGroupMaps` | (new) |
| `0x14000da20` | `AircraftFormation_StartZigzagRun` | `rep_14000dc50_...` |
| `0x14000a360` | `Aircraft_CollectActiveCraft` | `FUN_14000a360` |
| `0x140008640` | `Aircraft_CollectAvoidanceObstacles` | `rep_1400080a0_...` |
| `0x14000abf0` | `Aircraft_GetActiveEscapePod` | `FUN_14000abf0` |
| `0x14027f970` | `Node::add` (Node vtable `+0x50`) | (new) |

---

## 0. Short answers

1. **The scripted spawner does not create plane bodies.** It arms *existing* plane parts, which its
   callers collect from the ship creatures that are already in the level (`ship+0x100` children list,
   entries with `+0x48 != 0`). It passes **owner = 0** and a **non-null target** (the guard
   `param_5 != 0` returns early otherwise), then positions, sides and registers each plane.
2. **`Aircraft_ArmAndLaunch` is owner-null-safe.** The only owner read is behind
   `param_2 != 0`. With owner 0 the owner Link (`body+0x4a8`, node `+0x4b0`) stays null,
   `logic+0xc8` (side) is **not** set, `body+0x248` is **not** written, and `logic+0x1ac` ("owner
   alive") = 0. `Aircraft_SetSide(logic, sideFloat)` afterwards is therefore **mandatory**.
3. **A mode-6 plane with no owner never loiters and never attacks.** `AircraftLogic_Mode6_Default`
   has a rule *ahead of* its state switch: "owner (`body+0x4b0`) null / dead / evac pod **and** state
   not in {6,7} → state 5 (TO_OUT_OF_SCREEN)". So state 0 becomes state 5 on the first tick, the
   plane flies out and is parked (state 6). State 1/2/3/4 are converted to 5 the same way.
4. **Mode 3 (`AircraftLogic_Mode3_Bomber`) never reads the owner at all** (verified: no `+0x4b0`
   access in `0x14000bd50..0x14000ceb0`), and mode 0 / mode 2 / the avoidance code all null-check it.
   Mode 3 is therefore the only vanilla mode in which an owner-less plane both attacks and leaves.
5. **Parking through state 5 is NOT recorded in the returned-group maps.** Only
   `AircraftLogic_Mode6_ParkOutOfBounds` writes those maps, and only when the plane crosses the level
   edge while in a state **outside {3,5,6,7}**. A state-5 plane that reaches the edge is parked by
   `AircraftLogic_CheckOutOfBounds(..., 6)` inside the dispatcher, so by the time
   `ParkOutOfBounds` runs the state is already 6 and it only repositions the body.
6. **Relaunch needs the logic destroyed and re-created**, plus a reposition. `Aircraft_ArmAndLaunch`
   skips the whole loadout block when `body+0xa20 != 0`, and neither launch path moves the body:
   a plane parked at the off-screen park point would be re-parked on the next tick. The vanilla
   reposition is `AircraftFormation_StartZigzagRun` (`0x14000da20`), which is what the formation
   manager uses when it relaunches parked planes.
7. **A body taken from a carrier is not re-parented by the arming tail.** The tail calls
   `Node::add` (`0x14027f970`, GlobalNode vtable `+0x50`), which returns 0 when the child's master
   Link (`Node+0x80`, node `+0x88`) is already set. A body created with
   `DefinePart(ALL_PARTS, moid, GlobalNode, 1)` already has the global node as master, so the call
   is a harmless no-op; a carrier child stays a carrier child.

---

## 1. Scripted group spawner `Aircraft_SpawnLineFormation` `0x140267700`

### 1.1 Real signature (Win64, mixed float/int registers)

From the prologue `0x140267700..0x14026778d` and the three call sites:

| arg | register / slot | meaning |
|---|---|---|
| 1 | `XMM0` (float) | **side**, e.g. `1.0` (player) or `-1.0` (enemy) |
| 2 | `RDX` (`float*`) | formation origin, a `Vec2` |
| 3 | `XMM2` (float) | steering angle written to `logic+0x70` (`+pi/2` / `-pi/2`) |
| 4 | `R9` | `CVec` of `0x18`-byte records, **plane node at record `+8`** (`begin=[R9]`, `end=[R9+8]`) |
| 5 | `[rsp+0x20]` (callee `[entry+0x28]`) | **target node**, must be non-null or the function returns |
| 6 | `[rsp+0x28]` | `Vec2*` "low corner" (passed as `Aircraft_ArmAndLaunch` arg 4) |
| 7 | `[rsp+0x30]` | `Vec2*` "high corner" (passed as `Aircraft_ArmAndLaunch` arg 5) |
| 8 | `[rsp+0x38]` | output `std::list` of `Link` (the "squad planes" list) |
| 9 | `[rsp+0x40]` (float) | forwarded as `Aircraft_ArmAndLaunch` arg 6 — **unused there** |

Note the `+8` correction: the callee's `[entry_rsp+0x28]` is the caller's `[rsp+0x20]` (the return
address is pushed), which is why the disassembly reads `[RBP+0x60]` with `RBP = entry_rsp-0x38`.

### 1.2 Behaviour (decompile, verified)

```text
if (records.begin == records.end || target == 0) return;
build a cursor vector of Vec2 (stride 8), first entry = origin,
    then alternate +-135 deg steps of 70 units (sign from origin.x >= 0)
for each 0x18 record:
    node = *(Body**)(record + 8)
    Aircraft_ArmAndLaunch(node, 0 /*owner*/, target, *lowCorner, *highCorner, arg9_float)
    setXposYpos(node, cursor[i])                 // 0x1400520b0
    Aircraft_SetSide(node->aircraftLogic, side)  // 0x14000e680, XMM1 = side
    *(float*)(node->aircraftLogic + 0x70) = angle
    Link_ConstructFromBody(tmp, node)            // 0x140194bd0
    push a Link copy into the output list        // New(0x28) + Link_CopyConstructor
free the cursor vector
```

It **never creates a body, never touches the carrier, never frees a logic**.

### 1.3 Exact arming call (`0x1402679a0..0x1402679c8`, disassembly)

```text
1402679a0  MOV  RBX, qword ptr [R15 + R8 + 0x8]   ; plane node from the record
1402679a5  MOVSS dword ptr [RSP+0x28], XMM6       ; arg6 (float) = spawner arg 9
1402679ab  MOV  RAX, qword ptr [RBP+0x70]         ; spawner arg 7 (high corner ptr)
1402679af  MOVSD XMM0, qword ptr [RAX]
1402679b3  MOVSD qword ptr [RSP+0x20], XMM0       ; arg5 = *highCorner  (Vec2)
1402679b9  MOV  RAX, qword ptr [RBP+0x68]         ; spawner arg 6 (low corner ptr)
1402679bd  MOV  R9, qword ptr [RAX]               ; arg4 = *lowCorner   (Vec2)
1402679c0  MOV  R8, R10                           ; arg3 = target node (spawner arg 5)
1402679c3  XOR  EDX, EDX                          ; arg2 = OWNER = 0
1402679c5  MOV  RCX, RBX                          ; arg1 = plane body
1402679c8  CALL 0x14002e930                       ; Aircraft_ArmAndLaunch
```

After the call: `setXposYpos` (`0x1402679d4`), `Aircraft_SetSide` with `XMM1 = XMM15` (the side
float, `0x1402679d9..0x1402679e4`), `*(float*)(logic+0x70) = XMM14` (`0x1402679f0`),
`Link_ConstructFromBody` (`0x1402679fe`).

### 1.4 `Aircraft_SetSide` `0x14000e680` (full disassembly)

```text
14000e680  CVTTSS2SI EAX, XMM1
14000e684  MOV  dword ptr [RCX+0xc8], EAX      ; logic side (int)
14000e68a  MOV  RAX, qword ptr [RCX+0x50]      ; the body (Link +0x48 node)
14000e68e  TEST RAX, RAX
14000e691  JZ   0x14000e69b
14000e693  MOVSS dword ptr [RAX+0x248], XMM1   ; body side float
14000e69b  RET
```

So: `void Aircraft_SetSide(AircraftLogic* rcx, float xmm1)`. Vanilla callers pass `1.0` / `-1.0`,
i.e. `logic+0xc8` = 1 / -1. The map index math in `AircraftLogic_Mode6_ParkOutOfBounds` and
`AircraftFormation_Update` accepts both `1` and `100` (`side/100 - 1` for `side >= 100`, index 0 for
`1..99`, enemy list for `< 0`).

### 1.5 Callers and where the bodies come from

| call site | function | side | angle | target | bodies |
|---|---|---|---|---|---|
| `0x1402cff88` | `SCR_CRAFTS_VS_CRAFTS` `0x1402cf4d0` | `1.0` | `+pi/2` | first enemy plane | planes of every ship in `CVec<Link>_143a158e0` |
| `0x1402d01fd` | `SCR_CRAFTS_VS_CRAFTS` `0x1402cf4d0` | `-1.0` | `-pi/2` | first player plane | planes of every ship in `CVec<Link>_143a159c0` |
| `0x1402d1335` | `BattleSpawner_SpawnCraftsVsMissile` `0x1402d0d20` | `1.0` | `+-pi/2` | `DAT_147fc73d8->node` (a spawned ground body) | planes of every ship in `_143a158e0` |
| `0x1402cb523` | `SCR_BOMBERS` `0x1402ca2b0` | float | float | node | planes of a ship |

In all of them the plane list is built by walking **`ship + 0x100`** (the Node children list; entry
`+0x10` = the child node) and keeping children with `+0x48 != 0`; the planes are then classified by
their loadout (`plane+0x3f8` looked up in `PLANE_LOADOUTS`) and grouped into flights of up to 3.
`SCR_CRAFTS_VS_CRAFTS` additionally writes a marker float into `plane+0xf8` and clears it at the end.

`SCR_BOMBERS` passes the two corner pointers **swapped** (`[rsp+0x28] = 0x1403c2bc8` high,
`[rsp+0x30] = 0x1403c2bc0` low) compared with the other two callers. Harmless, because arg 5
(the high corner) is only copied into the logic's run-bounds.

### 1.6 Exact call sequence for **one** standalone armed plane

```text
body = DefinePart(ALL_PARTS, <plane part moid>, GlobalNode /* *(void**)0x147fc6f88 */, 1)   // 0x14021b190
       (optionally write the loadout name into body+0x3f8 with String_AssignCopy 0x140017e20)
Aircraft_ArmAndLaunch(body, 0, targetNodeOrNull, lowCornerVec2, highCornerVec2, 0.0f)        // 0x14002e930
setXposYpos(body, spawnPos)                                                                // 0x1400520b0
Aircraft_SetSide(body->aircraftLogic, sideFloat)                                            // 0x14000e680
// optional: *(int*)(logic+0x118) = 3; AircraftLogic_SetState(logic, 3);  (see section 3)
// optional: append a Link of the body to the squad list 0x147fc73b0 (R-key recall)
```

Everything the mod needs is in section 7.

---

## 2. `Aircraft_ArmAndLaunch` `0x14002e930` — full contract

Signature (Win64): `RCX` plane Body, `RDX` owner Node, `R8` target Node, `R9` `Vec2` low corner,
`[caller rsp+0x20]` `Vec2` high corner. A 6th float at `[caller rsp+0x28]` is passed by every
vanilla caller (`1.0` / `0.75`) and is **not read** by the function.

Body, in order (decompile + tail disassembly `0x14002ee00..0x14002eec7`):

1. `SetLink(body+0x4a8, owner)` — call at `0x14002e974` (`RCX = RSI+0x4a8`, `RDX = owner`),
   function `0x140194de0`; the **owner Link**, node pointer `body+0x4b0`.
   `SetLink(link, 0)` is null-safe (clears the node, the id and the back-reference).
2. `*(u8*)(body+0x3c8) = 1` (`0x14002e979`), `*(u32*)(body+0x3cc) = 1` (`0x14002e980`).
   Entry registers: `RSI = body`, `RBX = owner`, `R12 = target`, `[RBP-0x59] = arg4`.
3. `if (body+0xa20 != 0) goto tail` — **when the plane already owns an `AircraftLogic`, the whole
   loadout block is skipped**. Both vanilla launch paths destroy the logic and null `+0xa20` first.
4. Otherwise: `New(0x1b0)` + `AircraftLogic_Constructor` → `body+0xa20`.
5. Skirmish re-pick: `g_useSkirmishProfile && owner != 0 && *(float*)(owner+0xad4) <= 0.0 &&
   profile skirmishLevel > 5` → random loadout of the craft (`plane+0x190` in `PLANE_TLL`) written
   into `plane+0x3f8`. **The `owner != 0` test is explicit** — with owner 0 this is skipped.
6. `plane+0x3f8` looked up in `PLANE_LOADOUTS` (`0x143a15a60`). Not found → only
   `AircraftLogic_ConfigureGun(logic, "ITEM_GUN37")`. Found → `ITEM_GUN37` when
   `g_useSkirmishProfile || g_useCachedProfile || node+0x9c`, then each part dispatched by ammo class
   (2 → list `+0x120`, 3 → `+0x130`, 4 → gun, 5 → `+0x140`).
7. Tail (`0x14002ee00`):
   - `body+0x2cc = body+0x2c8 = *(float*)0x1403bd004`;
   - `XMM7 = *(float*)(GetStats(body+0x188) + 0x158)` (nominal speed; skipped when `GetStats`
     returns null, in which case the previous `XMM7` is used);
   - `AircraftLogic_InitAndPickMode(logic, XMM1 = speed, R8 = body, R9 = &lowCorner,
     [rsp+0x20] = &highCorner)` (`0x14000ae90`);
   - `SetLink(logic+0x150, target)` — the logic's target Link, node at `logic+0x158`;
   - `*(float*)(body+0xf4) = -1.0`, `*(float*)(body+0x2dc) = 50.0`;
   - `CALL [vtable(body)+0x68]` — for `Body` (vtable `0x140352a30`) slot `+0x68` is the trivial
     getter `int GetState() { return *(int*)(this+0x48); }` at `0x140005e50`. A no-op.
   - `GlobalNode->vtable[+0x50](GlobalNode, body, 0, 0)` = **`Node::add` `0x14027f970`**
     (`*(void**)0x147fc6f88` is the global node; its vtable is the Node vtable `0x140372a40`).

### 2.1 What owner == 0 does, field by field

| field | with owner 0 | evidence |
|---|---|---|
| `body+0x4a8` Link / `+0x4b0` node | stays **null** (never written to a node) | `SetLink` with `RDX = 0` at `0x14002e974`; `SetLink` null path verified |
| `logic+0xc8` (side int) | **not written** → 0 (constructor default) | `AircraftLogic_InitAndPickMode` writes it only inside the `owner != 0` branch |
| `body+0x248` (side float) | **not written** | same branch |
| `logic+0x1ac` ("owner usable" byte) | **0** | `this->field103_0x1ac[0] = 0` in the null/dead/pod branch |
| skirmish random loadout | skipped | `param_2 != 0` in the condition |
| everything else | unaffected | no other owner access in the function |

Consequence: **after an owner-0 arming, `logic+0xc8` is 0.** `Aircraft_SetSide` must be called, or
`SideIdsSameOrParent` (collision filter, target selection, avoidance) treats the plane as a neutral
foe of everybody and `FireShell` fires with side 0.

### 2.2 `Node::add` `0x14027f970` — the re-parent step can silently fail

```text
if (child == 0) return 0;
if (*(Node**)(child + 0x88) != 0) return 0;   // master Link node (Link at Node+0x80)
...
SetLink(child + 0x80, this);                   // master = the new parent
insert into this->children (the list at Node+0x100)
if (vtable(child)[+0x70](child) > 0 && child->state != 2) child->state = 2;
```

* A body created by `DefinePart(ALL_PARTS, moid, GlobalNode, 1)` already has the global node as
  master → the call returns 0 and does nothing. **That is the desired state.**
* A plane part taken from a carrier creature (a child of `ship+0x100`, master = the ship) is
  **not** re-parented; it stays a child of the carrier. `Body_DetachAndPark` (`0x140027c80`) is the
  vanilla routine that really detaches a part (rotor parts, body-list entry, editor edges, then the
  same two vtable calls); it is called from `CreateMapAircraftGroup`, `Shop_RemoveStockItem`,
  `Shipworks_BuildAutoRepairSteps`, editor code — **not** from any launch path.

---

## 3. Owner dereference audit (is owner == 0 safe?)

Every `body+0x4b0` read in the aircraft code (bounded instruction scan of `0x140001000..0x1403505ff`
for the displacement `0x4b0`, 65 hits total, all aircraft ones listed):

| site | function | null-safe? |
|---|---|---|
| `0x14000af01`, `0x14000af1c` | `AircraftLogic_InitAndPickMode` | **yes** — `pNVar4 == 0 \|\| pNVar4->state == 0 \|\| Node_IsEvacPod(pNVar4)` |
| `0x14000cf60`, `0x14000cf7b` | `AircraftLogic_Mode6_Default` | **yes** — same triple test, then `local_120 = 0` |
| `0x14000bb25`, `0x14000bb40` | `AircraftLogic_Mode2_Interceptor` (state 0) | **yes** |
| `0x14000abfa`, `0x14000ac15` | `Aircraft_GetActiveEscapePod` | **yes** (body itself is not checked; the tick guarantees it) |
| `0x14000864b`, `0x140008666` | `Aircraft_CollectAvoidanceObstacles` (every tick) | **yes** — owner is only *excluded* from the obstacle list |
| `0x140285cfe..0x140285e3f` | `b2CFilter_ShouldCollide` | **yes** — plain `CMP [reg+0x4b0], 0` |
| `0x140015912`, `0x140016152` | `Body_CopyConstructor`, `Body_Constructor` | write (init) |
| — | `AircraftLogic_Mode3_Bomber` (`0x14000bd50..0x14000ceb0`), `AircraftLogic_Mode0_Fighter`, `AircraftLogic_Mode5_GunAttack`, `AircraftLogic_Mode4_TurnToTarget`, `AircraftLogic_Update`, `AircraftLogic_Tick`, `AircraftLogic_SetState` | **no `+0x4b0` access at all** |

### 3.1 Mode 6 (`AircraftLogic_Mode6_Default` `0x14000ceb0`) — the important one

```c
node = *(Node**)(body + 0x4b0);                       // owner
if (node == 0 || node->state == 0 || Node_IsEvacPod(node)) local_120 = (0,0);
else                                                 local_120 = owner pointer bits;
state = logic->state;
if ((state - 6 > 1) && local_120 == 0) { ...write state = 5 (clamping the run bounds)... }
... state switch (re-reads the state from memory) ...
```

* **state 0 with no owner → state 5 immediately.** The state-0 loiter branch
  (`if (local_120 != 0) { distance to Node_GetRootPart(owner) <= 2 * *(float*)(owner+0x1850) →
  keep circling }`) is unreachable without an owner; and the earlier rule already forced state 5.
* **state 1 / 2 / 3 / 4 with no owner → state 5 as well** (the rule only exempts 6 and 7).
* State 5 steers out (`retPosOrNegPiDividedByThree`), calls `setCreatureLocationFromSprite` and
  `AircraftLogic_CheckOutOfBounds(this, flight_state, 6)`.
* State 3 (ATTACK) is therefore unreachable in mode 6 without an owner, **even though the target
  selector would happily give it a target** (section 3.3).

### 3.2 Mode 3 (`AircraftLogic_Mode3_Bomber` `0x14000bd50`) — no owner at all

* `lVar6 = logic+0x158` (target). With no target → state 5 (or 7 without a body) after clamping the
  run bounds; state 5 → `AircraftLogic_CheckOutOfBounds(this, flight_state, **7**)`.
* With a target: `Aircraft_SetInterceptSolution`, `AircraftLogic_Mode4_TurnToTarget`,
  `AircraftLogic_UpdateAmmoTimers`; state 2 → 3 → 4 → 1 → 2 pass loop; state 3 fires rockets and (if
  the bomb list `+0x128` is non-empty and the run-in angle ≥ 1.7279 rad and the attack point is
  ≥ 100 away) calls `AircraftLogic_UpdateAttackRun`; the gun is never fired.
* It reads `Get_Profile_()+0xac` for the bomb pass. No owner, no carrier, no `+0x4b0`.

### 3.3 The per-frame target selector

`AircraftLogic_Tick` (`0x14000f7a0`, called from `creatureLogic` plane case `0x140038f75..0x140038f7c`)
runs `AircraftLogic_SelectTarget` (`0x14000fbc0`) → for mode 6 `AircraftLogic_State6_SelectTarget`
(`0x1400109c0`), then builds the flight-state block, calls the dispatcher
(`AircraftLogic_Update` `0x14000b370`), the avoidance and the flight forces, and finally
`AircraftLogic_Mode6_ParkOutOfBounds` when `logic+0x118 == 6`.

`AircraftLogic_State6_SelectTarget`:
* `SetLink(logic+0x150, 0)` **every frame**, then scans the global creature list
  `[DAT_143faa5d8, loopVar10e0_)` for live, non-pod, non-prize creatures that fail
  `SideIdsSameOrParent(logic+0xc8, (int)*(float*)(creature+0xad4))`, scores them and picks one.
* It **does not read the owner** — except in a buggy "shortcut" branch:
  `if (logic+0x108 == 0 || *(int*)(logic+0x48) == 0 || *(int*)(logic+0x3c4) != 500 || ...)`.
  The third test is an **out-of-bounds read**: `logic+0x3c4` is `0x214` bytes past the `0x1b0`-byte
  `AircraftLogic` (the crash chain at `0x140010a51` is documented in the plate comment). It is
  short-circuited as long as `logic+0x108 == 0`, which is the case for a standalone plane **until the
  formation manager links it as a follower** (`SetLink(logic+0x100, leaderBody)`).
* On a new target it forces state 3 only from state 4 (`state & ~5 != 0 || state == 5`, combined with
  the outer `state != 5 && state-6 > 1`). So states 0/1/2/3 never move to 3 here.

### 3.4 States 6 and 7

`AircraftLogic_Tick` returns early for states 6/7: `setCreatureLocationFromSprite(logic)` then
`setXposYpos(body, logic+0xf0)` (the park point). `AircraftLogic_SetState(logic, 6|7)` computes that
park point (`x = lvlLowXLowY-500` or `lvlHighXHighY+500`, `y = g_levelLowY-500`), moves the body
there, and (state 6 + skirmish flags + empty bomb/rocket lists) re-arms from `plane+0x3f8`. No owner
access.

**Answer to Q3:** nothing dereferences a null owner; owner == 0 is handled safely in every state and
mode. The real consequence is behavioural, not a crash: **in mode 6 an owner-less plane is forced to
state 5 on its first tick** (no loiter, no attack), and the only modes that work owner-less are 3
(bomber), 0 and 2 (both need `logic+0x158`).

---

## 4. Parking and the per-side "returned" maps

### 4.1 `AircraftLogic_Mode6_ParkOutOfBounds` `0x14000de80`

```c
body = logic->body;                       // logic+0x50, NOT null-checked (the tick guarantees it)
if (state - 6 < 2) {                      // state 6 or 7
    setXposYpos(body, logic+0xf0);        // hold at the park point
} else if ((state - 3 & ~2) != 0 &&       // state NOT 3 and NOT 5
           (body->positionX > lvlHighXHighY + 50 || body->positionX < lvlLowXLowY - 50)) {
    AircraftLogic_SetState(logic, 6);
    key   = body+0x188 (stats/part index)
    side  = *(int*)(logic+0xc8)
    root  = side < 0 ? &g_pLevelListHead (0x1403c6320)
                     : &g_aircraftFormationMapArray (0x1403c6380) + index*0x10
           index = side < 1 ? 0 : (|side| > 99 ? side/100 : side) - 1;  if (index > 3) LogFatalError + NULL ROOT
    find/insert the RbTree node keyed by `key` (RbTreeStride64_ConstructNode)
    append `logic` to that node's pointer vector (node+0x28 begin, +0x30 end, +0x38 cap)
}
```

Bounds used here: `lvlLowXLowY` = `0x1403c2bc0`, `lvlHighXHighY` = `0x1403c2bc8`, margin `50.0`
(`0x140352824`). **X only.**

### 4.2 `AircraftLogic_CheckOutOfBounds` `0x140008540`

Different bound globals: `0x143a1c368` (x high), `0x143a1c36c` (y high), `0x143a1c370` (x low),
`0x143a1c374` (y low), margin `50.0`; **a bound equal to 0.0 disables that side**. On a violation it
calls `AircraftLogic_SetState(logic, param_3)` and returns true.

### 4.3 The two parking routes

| route | who sets state 6 | recorded in the returned maps? |
|---|---|---|
| mode 6, state 5, plane leaves the level | `AircraftLogic_CheckOutOfBounds(..., 6)` inside the dispatcher | **NO** — by the time `ParkOutOfBounds` runs the state is 6, so it only repositions |
| mode 6, state 0/1/2/4, plane x outside `[low-50, high+50]` | `ParkOutOfBounds` | **YES** — `SetState(6)` + map insert |
| mode 3 / mode 0 / mode 2 state 5 | `AircraftLogic_CheckOutOfBounds(..., 7)` → state 7 | no (mode ≠ 6, `ParkOutOfBounds` is not called) |

So **an owner-less mode-6 plane (forced into state 5) is parked without ever entering the returned
maps**, and can therefore not be relaunched by the formation manager. To get a plane into the
returned map the mod must keep it in state 1 (or 0/2/4) while it crosses the edge — but the no-owner
rule converts those to 5 as well, so that needs either a fake owner or a patched dispatcher.

### 4.4 Who reads the maps

| map | address | writer | readers |
|---|---|---|---|
| `g_pLevelListHead` (parked **enemy**) | `0x1403c6320` | `ParkOutOfBounds` (side < 0) | `AircraftFormation_Update`, `Aircraft_ResetGroupMaps`, `DtorGlobal_LevelListHead` |
| `g_aircraftFormationMapArray` (parked, 4 sides) | `0x1403c6380..0x1403c63b0` | `ParkOutOfBounds` | same |
| `g_pEnemyAircraftMap` (live enemy) | `0x1403c6330` | `AircraftFormation_Update` | `Aircraft_CollectActiveCraft` (`0x14000a360`, mode-0 targeting), `AircraftLogic_CollectCreaturesBySide` (`0x14000a8f1`), `Aircraft_ResetGroupMaps` |
| `g_aircraftCraftMapArray` (live, 4 sides) | `0x1403c6340..0x1403c6370` | `AircraftFormation_Update` | same |

`AircraftFormation_Update` (`0x140009250`, every frame):
1. clears the five **craft** trees and rebuilds them from the global node's children
   (`*(void**)0x147fc6f88` + `0x100`): node non-null, `+0x48 != 0`, class `0xf`, `+0x3c4 == 500`,
   `+0xa20 != 0`, `state - 6 >= 2` → grouped by side (`logic+0xc8`) and type (`body+0x188`);
2. only when `stateSelectorAircraft_ == 4`: for each side it walks the **formation** tree and, for
   each type group with ≥ 3 parked planes — or 1–2 parked planes whose type has **no** live plane in
   the craft tree — pops up to 3 logics, forces state 3, clears the leader's `+0x150`/`+0x100`
   links, calls `AircraftLogic_SelectTarget(leader)`, links the followers' `logic+0x100` to the
   leader's body, and calls `AircraftFormation_StartZigzagRun(bodies, leaderLogic+0x158)`.

`Aircraft_ResetGroupMaps` (`0x14000e430`) clears all ten trees on level (re)load.

---

## 5. Relaunch gates and who writes the plane-part fields

### 5.1 The gate (`PlayerLaunchPlane` `0x14007a4c0` / `AiShipTick` `0x140065af0`)

Both scan the carrier vector `creature+0x14c8..+0x14d0` (stride `0x18`, part at entry `+8`) and
require, per part (disassembly of `0x14007a57e..0x14007a59f` and `0x140065af8..0x140065b2e`):

| test | instruction | field |
|---|---|---|
| `part != 0` | `TEST RAX,RAX` | — |
| `part+0x48 != 0` | `CMP dword [RAX+0x48],0` | alive/state |
| `part+0x888 != 1` | `CMP dword [RAX+0x888],1` | repair type |
| `part+0x890 != 0` | `CMP byte [RAX+0x890],0` | craft activated |
| `part+0x820 == 1.0` | `MOVSS XMM0,[RAX+0x820]` / `UCOMISS` | float |
| `part+0x24c == 0.0` | `MOVSS XMM0,[RAX+0x24c]` / `UCOMISS` | float (refuel counter) |

(An older note rendered the `+0x820` test as `*(float*)(*(void**)(part+0x80c)+0x14)`; the
disassembly shows a direct `[RAX+0x820]`. `+0x80c` is a **float** field, not a pointer — see below.)
The candidate is then chosen by `part+0x259` (`isRightDirection`): `!= 0` → the largest
`positionX`; `== 0` → the smallest.

### 5.2 Writers of those fields (whole-`.text` displacement scan, filtered to body/part/creature code)

| field | writer | address | value |
|---|---|---|---|
| `+0x24c` (float) | `Body_DeserializeHeaderProperty` | `0x140027786` | from the part definition |
| | `Creature_InitBaseFields` | `0x140072efa` | 0 (8 bytes: `+0x24c` and `+0x250`) |
| | `Body_DeepCopyFields` | `0x14001853e` | copy |
| | `SerializeHeader` | `0x140050e53` | (de)serialised |
| | **`Creature_RestoreDetachedParts`** | `0x140062eaf` | **`36000.0`** (battle teardown) |
| | `Squadron_UpdateFuelAndAmmo`, `AircraftGroup_MergeInto`, `CreateMapAircraftGroup`, `ReconcileMapAircraftGroupOwners`, `UpdateMapAircraftGroup` | strategic map only | |
| | `AiShipTick` `0x140064d47`, `AiShip_SteerController` `0x14006ce67` | **false positives** — a different 4×`0x78` state array at `creature+0xd8c` | |
| `+0x890` (byte) | `Body_InitDefaultFields` | `0x140049b9b` | 0 |
| | `Body_DeserializeHeaderProperty` | `0x140027874`, `0x140027881` | from the part definition |
| | `Body_DeepCopyFields` | `0x1400184d3` | copy |
| | **`Creature_CalculateStats`** | `0x140080915` | **0** for logic-500 parts when `*(u8*)0x1403ef368 != 0` |
| | **`Creature_CalculateStats`** | `0x140080a07` | **1** for logic-500 parts when the part passed the budget test and (`0x1403ef368 != 0` or the `bTestingEditorCraft` flag) |
| `+0x820` (float) | `Body_InitDefaultFields` | `0x1400499d2` | 0 (8 bytes) |
| | `Node_UpdateDesowning` | `0x140049cac` | from a parameter |
| | `Creature_CalculateStats` loop 1 | `0x1400808fa` | `EBX` (0) for **every** part |
| | `Creature_CalculateStats` loop 2 | `0x1400809db` | **1.0** when `part+0x820 != 0`, `stats+0xf0 == R15D` and the budget `XMM7 >= stats+0xec` (then `XMM7 -= stats+0xec`) |
| `+0x80c` (float) | `Body_InitDefaultFields`, `Creature_ResetChildAlpha`, `Creature_ResetLaunchItemField80c`, `Creature_EnablePartsWithPower/Weapons/Sensors`, `Creature_SetSensorPartsEnabled` | `0x1400499b9`, `0x14006bb9c`, `0x14006bbfc`, `0x14006d91c`, `0x14006e107`, `0x1400816ea`, `0x1400738ec`, `0x140079766` | 1.0 |
| `+0x888` (int) | `Body_InitDefaultFields`, `Body_DeserializeHeaderProperty`, `Body_DeepCopyFields`, `BodyList_RemoveBodyEntry` (`0x1400780f9`), `Shipworks_ReturnPendingPurchases` (`0x14007a718`), `Squadron_UpdateFuelAndAmmo` (`0x14011afe2`), `Editor_CollectPartsToPlayerEscadra` (`0x1400c2123`) | | |
| `+0x48` (state) | `Thunk_BodyKill` (Body vtable `+0x48` = `0x140049ea0`), `KillAndQueueDead` (`0x1402805e0`, vtable `+0x40`), `Node::add` (sets 2), `Body_InitDefaultFields`/Node ctor (2) | | |

**`+0x820` is a per-creature budget/supply flag.** It is only set to 1.0 by
`Creature_CalculateStats`, which walks the creature's own part vector
(`creature+0x1360..0x1368`). A body that is **not** a part of any creature never gets it, so a
freshly `DefinePart`-ed standalone plane has `+0x820 == 0` and `+0x890 == 0` and is invisible to
`PlayerLaunchPlane` / `AiShipTick`. That does not matter if the mod calls `Aircraft_ArmAndLaunch`
directly, but it matters if the mod wants to reuse the vanilla launch paths.

**`+0x24c` is not written during a battle** except by `Creature_RestoreDetachedParts` at teardown
(36000.0). So a plane parked mid-battle keeps `+0x24c == 0` and stays "launchable" by the gate.

### 5.3 What a relaunch must reset

Vanilla sequence (`PlayerLaunchPlane` `0x14007a60b..0x14007a685`, `AiShipTick`
`0x140065b8d..0x140065c02`) — identical in both:

```text
logic = body+0xa20
if (logic) { vtable(logic)[0](logic, 1 /*delete*/); body+0xa20 = 0; }   // AircraftLogic dtor
Body_AssignAircraftSlots(body)                                          // 0x140051580
Aircraft_ArmAndLaunch(body, owner, target, lowCorner, highCorner, 1.0f)  // 0x14002e930
if (BOOL_147fc6fdb) logic+0x118 = 0;
AircraftLogic_SetState(logic, 0)                                        // 0x14000ebb0
```

* `Aircraft_ArmAndLaunch` **skips the loadout** when `body+0xa20 != 0` → the old logic must be
  destroyed and nulled first (the body destructor `0x1400175ae` does the same thing when a body
  dies, so there is no double free as long as the mod nulls `+0xa20`).
* `Body_AssignAircraftSlots` (`0x140051580`) only labels the body's own slot vector
  (`Body+0x350`) with the parent's direction byte and name; for a standalone plane the vector is
  empty and it is a no-op.
* **Nothing repositions the body.** A plane parked by `SetState(6)` sits at
  `logic+0xf0` = `(lvlLowXLowY-500 | lvlHighXHighY+500, g_levelLowY-500)`, i.e. 500 units outside
  the level, and `AircraftLogic_Mode6_ParkOutOfBounds` re-parks any state ∉ {3,5,6,7} whose x is
  outside `[low-50, high+50]` on the very next tick. So a relaunch from the parked position needs
  either `setXposYpos` (+ `Body_SetLinearVelocity`) or `AircraftFormation_StartZigzagRun`.
* The scripted spawner always repositions after arming (`0x1402679d4`), which is the model to copy.

### 5.4 `Creature_RestoreDetachedParts` `0x140062e10` (battle teardown)

Walks the creature's detached-part vector `creature+0x1528..+0x1530` **backwards**; for every entry
with `node != 0`, `node+0x48 != 0` and `node+0x3c4 == 500`:

```text
if (creature->m_alignment > 0) { node+0x24c = 36000.0; Loadout_ApplyAmmo(profile); }
node+0x890?? no: node->isLoot = 1; node->layer (+0x1f0) = 2;
SetLink(node+0x?? logicL1Saved, 0); node->logicActive = 0; node->logicState = 0; node->meta = 0;
Creature_RefreshPartFromDefinition(creature, node, 1) or (…, 0);
else Body_ResetPartToDefinition(escadra, node) or node vtable[1](node)
unlink the entry and pop it
```

It does **not** reset `+0x48`, `+0x820` or `+0x890` (those come from
`Creature_RefreshPartFromDefinition` / `Body_ResetPartToDefinition`), and it does not touch a body
that is not in some creature's `+0x1528` vector.

---

## 6. Battle-end expectations (Q6)

* `SCR_COMBAT_ReturnToMap` (`0x1402ce060`): for every live creature in the global creature list
  `[DAT_143faa5d8, loopVar10e0_)` it calls `Creature_RestoreDetachedParts(creature)` (call at
  `0x1402ce34f`, `RCX = creature`, gated by `creature != 0 && creature+0x48 != 0` and
  `DAT_147fc6fb6 == 0`). Same pattern in `SCR_COMBAT_SKIRMISH_ReturnShips` (`0x1402ceb24`),
  `SCR_COMBAT_SKIRMISH_PVP_ReturnShips` (`0x1402cefff`), `SCR_MISSILE_Teardown` (`0x1402d4f76`),
  `MapCraft_ReturnChildrenToParent` (`0x1402cb6fa`).
* **Nothing in the battle manager requires a logic-500 plane to belong to a carrier.** The
  carrier-independent consumers are:
  - `AircraftLogic_Tick` — called from `creatureLogic`'s plane case (`0x140038f75..0x140038f7c`)
    purely on `body+0x3c4 == 500` and `body+0xa20 != 0`;
  - `AircraftFormation_Update` / `Aircraft_CollectActiveCraft` — walk the global node's children;
  - `b2CFilter_ShouldCollide`, `Weapon_FlakInterceptScan`, `BattleHud_DrawBodyMarkers`,
    `Body_UpdateHudMarkers` — body-level, owner null-checked.
  The carrier-dependent consumers are `PlayerLaunchPlane`, `AiShipTick` (both `+0x14c8`),
  `Creature_RestoreDetachedParts` (`+0x1528`) and the `Input_KeyUp` retarget loop (`+0x1528`).
* **What a mod-created standalone plane needs to disappear cleanly:**
  1. its `AircraftLogic` is freed by `Body_Destructor` (`0x1400175ae`: `if (body+0xa20) { vtable[0](logic,1); body+0xa20 = 0; }`), so destroying the body is enough — do **not** free the logic
     yourself and leave `+0xa20` dangling, and do **not** free it twice;
  2. no creature will restore it (it is in nobody's `+0x1528`), so the mod owns the body until the
     level is torn down;
  3. if the mod appended a `Link` to the squad list `0x147fc73b0` (the list the `R` key walks at
     `0x14018a5bc`), it must unlink it (`Link_UnlinkFromNode`) before the body dies, otherwise the
     `R` key dereferences a freed body;
  4. the parked maps are cleared by `Aircraft_ResetGroupMaps` on level load, so a logic pointer left
     in `g_aircraftFormationMapArray` / `g_pLevelListHead` does not survive the level.

---

## 7. The call list the mod needs

**(a) Create a standalone plane body in the level**

| call | address | signature / notes |
|---|---|---|
| `DefinePart` | `0x14021b190` | `void* DefinePart(void* allPartLibrary /*ALL_PARTS*/, char* moid, void* categoryLibrary, int count)`; clones the library part, `AssignRandomId`, loads it, then `categoryLibrary->vtable[+0x50](categoryLibrary, node, 0, 0)` = `Node::add`. Pass the **global node** `*(void**)0x147fc6f88` (`Level_m_world`) as the parent, exactly as `BattleSpawner_SpawnCraftsVsMissile` does at `0x1402d0d..`. Returns null if the moid is not found. |
| (optional) loadout name | `0x140017e20` | `String_AssignCopy(EscadraString* dest /*plane+0x3f8*/, const EscadraString* src)`; a library plane part's `+0x3f8` is probably empty, and an empty/unknown name arms only `ITEM_GUN37`. |
| (verify at runtime) | — | `*(int*)(body+0x3c4) == 500`, `*(int*)(body+0x188)` valid, `*(int*)(body+0x48) != 0`. `Body_InitDefaultFields` sets `+0x3c4 = 0`, `+0x1f0 = 1`; the part definition load should set `+0x3c4`. |

**(b) Arm it**

| call | address | signature |
|---|---|---|
| `Aircraft_ArmAndLaunch` | `0x14002e930` | `void(RCX body, RDX owner /*0*/, R8 targetNode /*may be 0*/, R9 Vec2 lowCorner, [rsp+0x20] Vec2 highCorner)` |
| `Aircraft_SetSide` | `0x14000e680` | `void(RCX logic, XMM1 float side)` — **mandatory** with owner 0 |
| `setXposYpos` | `0x1400520b0` | `void(RCX body, RDX Vec2* pos)` — after arming |

Low/high corner: the vanilla player launch passes
`{lvlLowXLowY.x-400, g_levelLowY-400}` and `{lvlHighXHighY.x+400, g_levelHighY}` (globals
`0x1403c2bc0/0x1403c2bc4`, `0x1403c2bc8/0x1403c2bcc`); the scripted spawner passes the raw
`&lvlLowXLowY` / `&lvlHighXHighY`. They become `logic+0x168/+0x194` (min) and `logic+0x170/+0x19c`
(max), the run bounds that state 5 clamps to `position ± 700`.

**(c) Set it flying**

| call | address | notes |
|---|---|---|
| — | — | After (b) the plane ticks by itself (`creatureLogic` → `AircraftLogic_Tick`). With `stateSelectorAircraft_ == 4` it is mode 6 / state 0. |
| `AircraftLogic_SetState` | `0x14000ebb0` | `void(RCX logic, EDX state)` — the only legal state writer |
| mode override | — | `*(int*)(logic+0x118) = 3; AircraftLogic_SetState(logic, 3);` → bomber, owner-free, leaves via state 5 → 7 |
| `AircraftFormation_StartZigzagRun` | `0x14000da20` | `void(RCX CVec<Body*> /*freed by the callee*/, RDX formationNodeOrNull)`; positions each body on a zigzag run-in and sets `Body_SetLinearVelocity(body, speed*-dir)` with `speed = logic+0x64`. Requires a real heap `CVec` (begin/end/cap) because it frees the buffer. |
| `Body_SetLinearVelocity` | — | used by the zigzag routine; the mod can call it directly after `setXposYpos` |
| (optional) squad list | `0x140194bd0` + list insert | `Link_ConstructFromBody` then push into the list at `0x147fc73b0` so the `R` key (`0x14018a5bc`) can recall it (`AircraftLogic_SetState(logic, 5)` for `+0x3c4 == 500`) |

**(d) Detect parked / returned**

* Parked: `*(int*)(logic+0x190) == 6` (or 7) — `AircraftLogic_Tick` returns early and holds the body
  at `logic+0xf0`. Body position = `body+0x128/+0x12c`.
* Returned-map membership: only via `AircraftLogic_Mode6_ParkOutOfBounds`, and only for a plane
  that crossed `x` outside `[lvlLowXLowY-50, lvlHighXHighY+50]` in state 0/1/2/4. The map roots are
  `0x1403c6320` (negative sides) and `0x1403c6380 + index*0x10`; the per-type node's pointer vector
  is at node `+0x28/+0x30/+0x38`. `AircraftFormation_Update` **pops** entries, so polling the map is
  racy; poll `logic+0x190` instead.

**(e) Re-arm and relaunch**

```text
logic = body+0xa20
if (logic) { vtable(logic)[0](logic, 1); body+0xa20 = 0; }     // AircraftLogic dtor, no double free
Aircraft_ArmAndLaunch(body, 0, target, lowCorner, highCorner)
Aircraft_SetSide(body+0xa20, side)
setXposYpos(body, spawnPos)   or   AircraftFormation_StartZigzagRun(vec{body}, target)
[mode override] AircraftLogic_SetState(body+0xa20, 0 or 3)
```

---

## 8. Hazards found

1. **`AircraftLogic_State6_SelectTarget` out-of-bounds read** (`0x140010a51`, `CMP dword [R14+0x3c4],500`
   on a `0x1b0`-byte object) — a documented crash chain. It is reached only when `logic+0x108 != 0`
   and `*(int*)(logic+0x48) != 0`, i.e. after the formation manager has linked the plane as a
   follower (`SetLink(logic+0x100, leaderBody)`). Keep an owner-less plane out of formation groups, or
   patch the displacement (`C4 03` → `48 00` at `0x140010a55`, see the plate comment; not applied).
2. **Null root in the parked-map write**: `ParkOutOfBounds` and `AircraftFormation_Update` compute
   `index = side/100 - 1` and call `LogFatalError("incorrect arrayPos: %d")` then **dereference a
   null root** when the index is > 3. `logic+0xc8` must be one of `-x`, `0..99`, or `100..400`.
3. **Side 0 is a real value**: with owner 0 and no `Aircraft_SetSide`, `logic+0xc8 == 0`, which
   `SideIdsSameOrParent` treats as hostile to everybody (avoidance radius 500 instead of 1000,
   every creature is a target, `FireShell` fires with side 0).
4. **Mode 6 + owner 0 = instant exit** (section 3.1). Not a crash, but the plane can never loiter or
   attack; it parks without entering the returned map.
5. **No reposition on relaunch** (section 5.3): a relaunched parked plane is re-parked on the next
   tick unless the mod moves it.
6. **`Node::add` returns 0 silently** when the body already has a master (section 2.2): a carrier
   child is not re-parented; a `DefinePart(..., GlobalNode, 1)` body already is.
7. **Double free**: `Body_Destructor` frees `body+0xa20`; the launch paths free it and null it. A mod
   must null `+0xa20` after any manual destruction, and must not destroy a logic that the body
   destructor will destroy again.
8. **Dangling `Link` in the squad list** `0x147fc73b0` if the mod appends one and the body dies.
9. **Empty level-object list**: `AircraftLogic_InitAndPickMode` scans `DAT_14801dd18..DAT_14801dd20`
   for the run bounds and then calls `Node_GetWorldPosition(0, …)` if that list is empty. Not
   owner-related, but an empty list is a crash.
10. Two different level-bound families are used for parking: `0x1403c2bc0/0x1403c2bc8` (mode-6
    post-tick park, X only) versus `0x143a1c368/36c/370/374` (`CheckOutOfBounds`, X and Y, a 0.0
    bound disables the check).

---

## 9. Verified vs open

### Verified (read in the 1.163 image this pass)

* `Aircraft_SpawnLineFormation` argument layout, guard, body source (callers' `ship+0x100`
  children), owner = 0, and the exact post-arming calls (`0x1402679a0..0x140267a00`).
* `Aircraft_SetSide` body (`0x14000e680`, 7 instructions).
* `Aircraft_ArmAndLaunch` contract, the `owner != 0` guards, the `body+0xa20 != 0` skip, and the
  tail calls including the `Node::add` re-parent and its `master != 0` rejection.
* Owner-null-safety of every aircraft `+0x4b0` reader (table in section 3) and the mode-6
  "no owner → state 5" rule ahead of the state switch.
* Mode 3 has no `+0x4b0` access at all.
* The two parking routes and which one writes the returned maps; the map addresses, the writer, the
  readers and the `Aircraft_ResetGroupMaps` reset.
* The launch gates at `0x14007a57e..0x14007a59f` and `0x140065af8..0x140065b2e`, and every
  whole-`.text` writer of `+0x24c`, `+0x820`, `+0x890`, `+0x888`, `+0x80c` listed in section 5.2.
* `Creature_CalculateStats` sets `+0x820 = 1.0` / `+0x890` only for parts of a creature.
* `Creature_RestoreDetachedParts` behaviour and its five teardown callers.
* `Body_Destructor` frees `body+0xa20`; `AircraftFormation_StartZigzagRun` positions bodies and
  frees its input vector.

### Open / not verified

* Whether a carrier's plane part really has `master (+0x88) == carrier` at launch time (so that the
  arming tail's `Node::add` silently fails). Read statically as "children of `ship+0x100`"; the
  alternative is that plane parts carry no master. Either way a `DefinePart(..., GlobalNode, 1)`
  body behaves correctly.
* The exact part **moid** to pass to `DefinePart` for a T-7 / LA-29 (the plane's `oid` at `+0x190` is
  the `CRAFT_*` name; whether `RecursiveFindMoid` matches it was not read).
* Whether `stateSelectorAircraft_` is 4 in the mod's battle (the notes say yes for campaign and
  Shipworks; it is 1/2/3 only in the missile and bomber scenes).
* The initial `+0x3f8` of a library plane part (probably empty → `ITEM_GUN37` only).
* The exact `+0x1528` filler (the push is not a direct displacement write; `0x140039372` in
  `creatureLogic` pushes into a `+0x1528` vector but in a different, non-plane case).
* Nothing here was run in the game; all of it is static analysis of the 1.163 image.
