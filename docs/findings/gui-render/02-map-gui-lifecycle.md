# Map GUI lifecycle, map modes and disappearing elements (1.163)

Program: `Highfleet.exe.unpacked.exe v1.163`, project `HighfleetServer`, image base
`0x140000000`. Study date: 2026-12-09. Read-only.

Scope: the strategic-map element lifecycle and the vanilla paths that activate,
deactivate, hide, halve, destroy or rebuild elements when a map mode / mission panel /
radio panel is engaged. Target symptom: a mod-added element that is visible, then
disappears or blinks when vanilla GUI code runs. A second part, added mid-run, covers
the world events that change map-GUI brightness (take-off, flight, landing, missile hit).

Related: [render pass](00-element-render-pass.md), [lighting](01-sprite-lighting.md),
[signatures](03-signatures-and-call-sites.md), `hf_graphics/gui-elements.md`,
`hf_graphics/strategic-map-gui.md`.

Status: **complete for the lifecycle core**; the per-element property pass
(`setupPropsSecondaryMapModes`, 35 KB) is only sampled. Tags: `[code]` read in Ghidra,
`[game]` observed in play, `[guess]` inferred, `[agent]` peer claim not re-checked.

## What was read

| address | function | method | result |
|---|---|---|---|
| `0x1401e2300` | `GUI_initializeFleetMapGui` | call scan + instruction scans (10,113 B body; not decompiled) | builds ~50 elements, no destroy calls, no idempotence guard |
| `0x1401bc500` | `Gui_ApplyMissionShipMapMode` | decompile + disassembly | toggles sprite stage, `+0xc7d`, calls strike-group builder |
| `0x1401bc600` | `Gui_ResetButtonDefaults` | decompile | resets 4 global toggle buttons and 3 globals |
| `0x14012db80` | `Gui_SetupPropsSecondaryMapModes` | decompile | 16-byte thunk to the 35 KB pass |
| `0x140146840` | `setupPropsSecondaryMapModes` | disassembly windows + function-scoped instruction scans | Gui vtable `+0x348`, per-element per-frame property refresh |
| `0x14015f6f0` | `Gui_HalveOpacityOnce` | decompile | one-shot `opacity *= 0.5`, latch `+0xc7c` |
| `0x14016c2a0` | `Gui_RestoreOpacityOnce` | decompile | one-shot `opacity += opacity`, latch `+0xc7c` |
| `0x14012d210` | `Gui_ActivateElement` | decompile | sets `+0xc7d=1`, recurses to flagged children |
| `0x14012ece0` | `Gui_DeactivateElement` | decompile | sets `+0xc7d=0`, same recursion |
| `0x14012db60` | `Gui_IsElementActive` | decompile | `vtable+0x78` = `state >= 2` |
| `0x14024c660` | `Gui_ClearActiveElement` | decompile | leave callback + unlink active element |
| `0x1401a9420` | `Gui_DestroyElementsByName` | decompile + disassembly | prefix match, then `vtable+0x48` |
| `0x140242920` | `Gui_DestroyElementsWithPrefix` | decompile | hard-coded prefix `"A_"` |
| `0x1401a9210` | `Gui_FindElements` | decompile | collects matches, active only |
| `0x1401a9170` | `FindGuiElement` | disassembly | first active, sorted early exit |
| `0x140269850` | `Gui_UnlinkAndFreeNode` | decompile | removes the registry node `+0xba8` |
| `0x14015cd50` | `Gui_ClearChildLists` | decompile | frees `+0xe70` vector, unlinks `+0xe88..+0xe90` links |
| `0x14015de50` | `GuiMapMap_RegisterHudMarkers` | decompile | opacity gate, marker registration, child broadcast |
| `0x1400f92b0` / `0x1400f9170` | `Escadra_Apply/ClearMapModeFields` | decompile | escadra body scale + `+0x461` map-mode flag |
| `0x14016c6d0` | `Gui_Update` | decompile | `vtable+0xa8`; calls `+0x348` then `Part_UpdateDispatch` |
| `0x140049ea0` | `Thunk_BodyKill` | decompile + disassembly | vtable `+0x48`; tail-calls `Node_KillSelf` |
| `0x1402805d0` | `Node_KillSelf` | decompile | `vtable+0x40(this, 1)` |
| `0x1402805e0` | `KillAndQueueDead` | decompile | kills children, `state=0`, queues dead node |
| `0x1401be250` | `CollectDeadNodes` | decompile | per-frame sweep, destructor, free |
| `0x14027f970` | `Node::add` | decompile | attach; `state=2` |
| `0x140281330` | `SetStatePushDeadList` | decompile | state setter; `0` queues dead |
| `0x140224ae0` | `Gui_InsertElementIntoGlobalList` | decompile | sorted insert into `GUI_ELEMENTS` |
| `0x1401636b0` | `Gui_LoadAndInitElements` | decompile + call scan | vtable `+0x30`; called from `CreateShell` |
| `0x1401ca120` | `Gui_CreateBlackOverlay` | decompile + disassembly | full-screen `BLACK` overlay, exact field offsets |
| `0x1402130b0` / `0x140213fc0` | `Gui_BlackoutOverlay_BeginClear/BeginOpaque` | decompile | arm the singleton `0x143a13b08` |
| `0x140251eb0` | `Camera_DeathCamFocus` | disassembly | arms a stage-`0x45` blackout on death cam |
| `0x140300c20` | `VideoTask_Dispatch` | decompile | task index 1 = fade scene, 0 = map/battle/menu |
| `0x1401c4ee0` | `Map_BuildMissileMarkers` | disassembly window | destroy `"MISSILE_MARK"` prefix, then rebuild |

Not decompiled whole (over the `0x2000` limit): `GUI_initializeFleetMapGui`,
`setupPropsSecondaryMapModes`, `Gui_RenderElementPass`.

## Element state fields

Offsets are from the `Gui`/`Body` base of the element (the object `New(0xe70)` allocates).
The image base is `0x140000000`; the addresses in the writer column are the instruction,
not the function entry.

| offset | size | meaning | writers / readers found |
|---|---|---|---|
| `+0x28` | u32 | body code mask; `& 0x4000f == 0x4000f` means "CODE_GUI, live" | tested by `Node::add`, `KillAndQueueDead`, `Gui_SetActiveElement` (`0x14025f1f0`), `setupPropsSecondaryMapModes` entry `0x1401468cc` |
| `+0x48` | i32 | **lifecycle state**: `0` dead/unlisted, `1` collector-claimed, `2` shown | see the state table below |
| `+0x78` | vtable | `IsActive` = `0x140005e60`: `return state >= 2` | testers everywhere, incl. `Gui_Update` `0x14016c6d0`, `Gui_ActivateElement` |
| `+0x100` | list | Node children list (the child bodies a `vtable+0x50` attach creates) | `Node::add`, `KillAndQueueDead` |
| `+0x1c0` | u64 | bit-mask flags used by render filtering | agent A's topic; not re-read |
| `+0x218`/`+0x21c` | f32 | hit-box width/height | `move_gui_rect` |
| `+0x2c0`/`+0x2c4` | f32 | fade-to-kill countdown / total | `Body_PreStepUpdate` `0x14001d4c8`..`0x14001d50e`; `Body_InitDefaultFields` `0x1400497d5` sets `+0x2c4=2.0` |
| `+0x3c4` | i32 | "logic id" (500 = roll alarm, 900 = GUI body, 910, 10000 = BLACK overlay) | `Gui_CreateBlackOverlay` `0x1401ca22a`, `Gui_SetupSpecialElement` `0x14012ef21` |
| `+0x3c8` | u8 | `logicActive` | `Gui_CreateBlackOverlay` `0x1401ca234`, `setupPropsSecondaryMapModes` `0x140147f99`/`0x140147fc0` |
| `+0x3cc` | i32 | element animation state (BLACK: 0..3; `RADIO_PANEL` close: 10) | `Gui_CreateBlackOverlay` `0x1401ca268`, `Gui_CloseRadioPanel` `0x1402431e8`, `Gui_BlackoutOverlay_*` |
| `+0x3d0`/`+0x3d4` | f32 | delay / duration for that animation | `Gui_CreateBlackOverlay` `0x1401ca23b`/`0x1401ca244` |
| `+0x418` | ptr | second-half base; `+0x70` from it is the shake base `0x488` | `GUI_initializeFleetMapGui`, `Gui_ApplyMapModePanelShake` |
| `+0x488`/`+0x48c` | f32 | shake base position | `GUI_initializeFleetMapGui`; see `strategic-map-gui.md` |
| `+0x8d8` | i32 | stage (-4, 2, 3, `0x3f`, `0x40`, `0x41`, `0x45` seen) | `GUI_initializeFleetMapGui` `0x1401e244e`, `0x1401e28fc`, `0x1401e29d6`, `0x1401e2ec5`, `0x1401e34bc`, `0x1401e3579`, `0x1401e499f`, `0x1401e49a9`; `Gui_CreateBlackOverlay` `0x1401ca208`; `Gui_CreateOverlayElement` `0x1401a6...` |
| `+0x8ec` | u8 | `meshRender` | `GUI_initializeFleetMapGui` `0x1401e358b`, `+0x90` (7 sites); `Gui_CreateBlackOverlay` `0x1401ca26e` |
| `+0x8f0` | u32 | `meshColor` (ARGB) | `GUI_initializeFleetMapGui` `0x1401e3592` (`0x01ff0000`), `0x1401e366d` (`0x0100ff00`), `0x1401e3748` (`0x01ffff00`), `0x1401e3823` (`0x01ff00ff`), `0x1401e38fe` (`0x0100ffff`), `0x1401e39d9` (`0x01ffffff`), `0x1401e3ab4`; `Gui_CreateBlackOverlay` `0x1401ca275` |
| `+0x8f8` | f32 | **opacity, 0..1**; read by `Body_UpdateRenderTransform` `0x14004df4b` | dozens; map-relevant writers in the table below |
| `+0x91c` | u16 | flags: `0x0100` set on `MAP_CHART`; `+0x91d`/`+0x91e` adjacent | `GUI_initializeFleetMapGui` `0x1401e245f` |
| `+0x958` | i32 | render frame stamp | `Body_UpdateRenderTransform` |
| `+0xa38` | u8 | `focusable` (hit-test participation) | `Gui_CreateBlackOverlay` `0x1401ca283`; `setupPropsSecondaryMapModes` `0x14014964f`, `0x14014996c` |
| `+0xa40` | string | identifier: data `+0xa40`, length `+0xa50`, capacity `+0xa58` | all lookups |
| `+0xba8` | ptr | **registry node in `GUI_ELEMENTS`** | `Gui_InsertElementIntoGlobalList`; cleared by `Gui_UnlinkAndFreeNode` |
| `+0xbd8` | ptr | secondary sprite used by `Gui_ApplyMissionShipMapMode` | `0x1401bc567` |
| `+0xc7c` | u8 | "opacity already halved" latch for `MapModeProps_*Float8f8` | `0x14015f6f0`, `0x14016c2a0` |
| `+0xc7d` | u8 | **panel switched on** (toggle state), not the draw state | `Gui_ActivateElement`/`DeactivateElement`, `Gui_ApplyMissionShipMapMode` |
| `+0xa50` | u64 | identifier length; `Gui_InsertElementIntoGlobalList` refuses length 0 at `0x140224b15` | `0x140224b15` |

### `+0x48` lifecycle states

| value | meaning | who writes it |
|---|---|---|
| `0` | dead: invisible, not in any lookup, not updated; sits in the dead list if queued | `KillAndQueueDead` `0x1402807xx` (`if (state != 0) { state = 0; push DeadNodeList; }`); `SetStatePushDeadList(node, 0)` `0x140281330`; mods (CCU `shared/gui.rs::set_gui_active` writes `0`) |
| `1` | claimed by the collector, destructor about to run | `CollectDeadNodes` `0x1401be250` calls `SetStatePushDeadList(node, 1)` immediately before `(*vtable)(node, 1)` |
| `2` | live and shown | `Node::add` (`0x14027fab3` when `vtable+0x70 > 0`); `Link_Reset`/node init `0x1401938b9`; mods (CCU writes `2`) |

`FindGuiElement` and `Gui_FindElements` both require `state != 0`, and `IsActive`
requires `state >= 2`, so **state 1 is findable but not updatable or drawable** — a
one-frame window inside the collector. States above 2 were not observed.

## The `GUI_ELEMENTS` registry

Verified on the live program:

* sentinel/head `0x143a13ac8`; count `0x143a13ad0` (`someKindOfGUICount`); node stride
  `0x18`, next at `+0x00`, element pointer at `+0x10`; **sorted by identifier**.
* `FindGuiElement` `0x1401a9170`: walks from the head, skips `state == 0`, compares
  `+0xa40` with `StrCmp` (`0x1401be3e0`), returns the first equal, **stops early when
  the compare says the list has moved past the name** (`0x1401a91e3`).
* `Gui_FindElements` `0x1401a9210`: same walk, collects every active match into a
  `CVec` (`+0/+8/+0x10`), third argument selects exact vs prefix.
* `Gui_InsertElementIntoGlobalList` `0x140224ae0`: sorted insert; guards `element != 0`,
  `(code & 0x4000f) == 0x4000f`, name length `+0xa50 != 0`, **`+0xba8 == 0`** (already
  registered); stores the new node in `+0xba8`.
* `Gui_UnlinkAndFreeNode` `0x140269850`: the only remover; requires the same code mask
  and `+0xba8 != 0`, splices the node, decrements the count, frees the node, clears
  `+0xba8`. Called from `Gui_Destructor` `0x14012b801`, `Load` `0x1402940f6`,
  `Profile_ResetForNewGame` `0x1402a6fb6`.

**Registration happens at creation, inside `CreateShell`.** The first element
`GUI_initializeFleetMapGui` builds is `MAP_CHART` (name at `0x140364dd8`); its creation
sequence at `0x1401e2371` is `New(0xe70)` → `GUI_DefaultConstructor` → `Level_m_world->vtable+0x50`
(attach) → `vtable+0x2c0` (= `Body_ConfigureGuiShell`) → `resetGuiStrings` → field
writes. `Body_ConfigureGuiShell` ends in `CreateShell` `0x14004edd0`, and `CreateShell`
calls `vtable+0x30` at `0x14004efda` = `Gui_LoadAndInitElements` `0x1401636b0`, which
calls `Gui_InsertElementIntoGlobalList`. So the element is in the registry before the
builder writes `stage`/`opacity`.

Consequence for a mod: a native-looking element created with the `+0x2c0` initializer
registers itself automatically, appears in `Gui_FindElements`, and becomes a target for
every prefix destroy (`"A_"`, `"MISSILE_MARK"`, `"PRESELECT"`, ...) and for the
15-character inline-string trap in `strategic-map-gui.md` (capacity `+0xa58 > 0xf`
means `+0xa40` is a pointer, so a naive `cstr_is` never matches a long vanilla name and
the mod concludes the cockpit panels are absent — this is a *mod-side* cause of the
overlay stopping, not an engine hide).

## Lifecycle: create -> show -> engage map mode -> hide -> destroy

```
New(0xe70) + GUI_DefaultConstructor                        0x140334094 / 0x14012a910
  -> attach to the world root              Level_m_world->vtable+0x50
     -> Node::add                         0x14027f970   (master set, child listed in +0x100, state = 2)
  -> Body_ConfigureGuiShell                vtable+0x2c0 = 0x14016a350
     -> CreateShell                        0x14004edd0
        -> vtable+0x30                    0x14004efda -> Gui_LoadAndInitElements 0x1401636b0
           -> Gui_InsertElementIntoGlobalList 0x140224ae0   (sorted insert, +0xba8 set, count++)
  -> resetGuiStrings                       0x14015cc30
  -> field writes                          stage (+0x8d8), opacity (+0x8f8), mesh (+0x8ec/+0x8f0), ...
  -> GUI::Load                             vtable+0x88 = 0x140163110 (resolve sprites)

per frame, while state >= 2:
  Gui_Update                               vtable+0xa8 = 0x14016c6d0
    -> vtable+0x348 = Gui_SetupPropsSecondaryMapModes 0x14012db80 -> setupPropsSecondaryMapModes 0x140146840
       (per-name: opacity fades, stage, focusable, logicActive, values)
    -> Part_UpdateDispatch
  GuiMapMap_RegisterHudMarkers             vtable+0xb0 = 0x14015de50 (early-out when opacity <= 0)

destroy:
  click / script -> Thunk_BodyKill             vtable+0x48 = 0x140049ea0
    -> Node_KillSelf                       0x1402805d0 -> vtable+0x40(this, 1)
       -> KillAndQueueDead                 0x1402805e0
          kill children (+0x100) via vtable+0x40
          remove from master (vtable+0x68)
          clear parent links
          state = 0, push DeadNodeList 0x143a2de10
  next frame:
  CollectDeadNodes                         0x1401be250 (called from SomethingPreTask 0x140287154)
    master == 0 -> state = 1 -> (*vtable)(node, 1)
       -> Gui_ScalarDeletingDtorED8        0x14012ca60 -> Gui_Destructor 0x14012b7a0
          -> Gui_UnlinkAndFreeNode         0x14012b801 (registry node freed)
          -> Body_Destructor
    unlink + free the dead-list node
```

Two guards make this path fragile and worth stating as confirmed facts:

* `KillAndQueueDead` only queues the node **if `state != 0`** (`0x1402807xx`). A mod that
  hid its element by writing `+0x48 = 0` and then lets the vanilla parent be destroyed
  gets an **orphan**: the parent clears its child list, the child is not queued, its
  `+0xba8` registry node stays, and `Gui_Destructor` never runs. The element is leaked
  and cannot be drawn by a parent pass, yet `FindGuiElement` may still return it after a
  mod writes `2` again.
* `CollectDeadNodes` only destroys a queued node whose `master` (`+0x88`) is null.
  Otherwise it logs `ERR: Collect_dead node with m_master = %I64i` and leaves the node
  queued. `KillAndQueueDead` normally clears the master first, so this is the failure
  mode when something re-attaches a dying node.

## Map-mode switch paths

A map-mode / mission / radio control is a **toggle**, not a menu rebuild. `GUI::_HandleClick`
`0x14012d050` first rejects the element when `+0xc7c != 0` (the opacity-halve latch —
`0x14012d094`), then requires `+0xca1 != 0` (`0x14012d0a1`), and then picks vtable
`+0x318` (`Gui_ActivateElement` `0x14012d210`) when `+0xc7d == 0` and `+0x320`
(`Gui_DeactivateElement` `0x14012ece0`) when it is set: `CMP [RBX+0xc7d], R8B` at
`0x14012d0b6`, `CALL [RAX+0x318]` at `0x14012d0bf`, `CALL [RAX+0x320]` at `0x14012d0c7`.
So the same latch that halves the radar-sector opacity also blocks its clicks while set.

`Gui_ActivateElement`:

* bails when `vtable+0x78` (state >= 2) is false;
* for each child whose body at `+0x50` has `(code & 0x4000f) == 0x4000f`, `+0xca1 != 0`
  and `+0xc7d != 0`, calls the **child's** `vtable+0x320` with `(child, ctx, 1)` — the
  recursion only touches children that are themselves already switched on;
* sets `this+0xc7d = 1`;
* `Sound_UpdateRadioBandNoises` `0x14013e460` and refreshes the media handle at `+0xb78`
  from the string at `+0xb18`.

`Gui_DeactivateElement` is the mirror: clears `+0xc7d`, plays `handleRadioPanelSounds?`,
refreshes `+0xb78` from `+0xab8`, and its `arg3` skips the active gate.

Neither function touches `+0x48` or `+0x8f8`. The *visible consequence* of a toggle is
produced by the per-element pass below, which reads `+0xc7d` in at least ten branches
(`0x14014c5a2`, `0x14014c65a`, `0x14014c729`, `0x14014c7f2`, `0x14014c8bb`, `0x14014c984`,
`0x14014ca3e`, `0x14014cb07`, `0x14014cbd0`, `0x14014b2e4`).

### `setupPropsSecondaryMapModes` — the per-element, per-frame property pass

`Gui_Update` `0x14016c6d0` (vtable `+0xa8`) bails when `IsActive` is false, then calls
`[element+0x348]`. The slot is `0x14012db80` (`Gui_SetupPropsSecondaryMapModes`), a
16-byte thunk to `setupPropsSecondaryMapModes` `0x140146840` (35,619 bytes). The pass
therefore runs **for every live GUI element, every frame**, with `RCX` = that element
(`R14` inside).

Entry guard (`0x1401468cc`): `(element->+0x28 & 0x4000f) == 0x4000f`, else return. Then a
long chain of name tests (`+0xa40` length + `memcmp` at `0x14033659a`), and each branch
rewrites presentation fields of **that element**:

* opacity via a value the pass computes. Confirmed examples:
  * `0x14014958a` calls `Math_OscillateSin` `0x140265990` with a trough of `0.2`
    (`0x140352798`) or `0.75` (`0x14035470c`) selected by byte `0x1403bd3bf`, a crest of
    `1.0` (`XMM2`), rate `5.0` and phase `0`, and stores the result in `[R14+0x8f8]`
    `0x14014958f`, then overrides it to `R15D` when the byte `0x1403bd3c0` is non-zero
    (`0x1401495a5`). Re-read by the parent: the pulse range is `trough..1.0`, **not**
    `0.2..0.75`. A vanilla element in that branch pulses by design.
  * `0x14014969f`: `XMM0 = 1.0 - [linked+0x8f8]`, stored to `[R14+0x8f8]` `0x1401496a7`
    (`+0xbc0` is the linked object) — a cross-fade against a linked element's opacity.
  * the ammo-selector branch (`AMMO_SELECT2` `0x140364138`, `AMMO_SELECT_TXT` `0x140365e48`)
    sets `1.0`/`0.0` (`0x140149959`, `0x140149a2c`).
* `+0x3c8` (logicActive) `0x140147f99`, `0x140148233`, `0x140148494`.
* `+0xa38` (focusable) `0x14014964f`, `0x14014996c`.
* reads `+0xc7d` to choose display values (e.g. `0x14014c560`: `Editor_GetLastSelectedNodeB`
  `0x1400db0b0`, `FindGuiElement`, then `Gui_SetValueAndText` `vtable+0x2f0` with the
  selected value or `0`).
* reads `+0x8ec` (`0x14014cee1`) and `+0x8d8` (`0x14014d20f`) in mesh/stage branches.

This is why a mod element must not borrow a vanilla map-mode identifier: whatever branch
the vanilla pass applies to that name will run on the mod element every frame, and any
mod write of `+0x8f8`/`+0x8d8` will be overwritten at the next update.

### The opacity halve/restore pair

`Gui_HalveOpacityOnce` `0x14015f6f0` and `Gui_RestoreOpacityOnce` `0x14016c2a0`
are one-shot and idempotent:

```c
void Halve(el)   { if (el->+0xc7c == 0) { el->+0xc7c = 1; el->+0x8f8 *= 0.5f; } }
void Restore(el) { if (el->+0xc7c != 0) { el->+0xc7c = 0; el->+0x8f8 += el->+0x8f8; } }
```

Call sites (all inside `setupPropsSecondaryMapModes`):

| site | call | branch |
|---|---|---|
| `0x14014f1a3` | `Restore(R14)` | taken when `BL == 0` after the name/validation block at `0x14014f0f9`..`0x14014f14c` |
| `0x14014f1ad` | `Halve(R14)` | taken when `BL != 0` |
| `0x14014f247` | `Halve(R14)` | second name branch, after scanning the body list at `0x143a51150` |
| `0x14014f2a1` | `Restore(R14)` | when the scanned body `R13` passes `0x162fe0` and `0x073450` |

The two branches are symmetric: each frame exactly one of Halve/Restore runs for the
element, so the pair is self-healing and cannot accumulate. It is **not** a saved value
on a stack; the "saved" state is the `+0xc7c` byte plus the fact that halving is exactly
`*0.5` and restoring is exactly `+self`. The name strings beside the calls
(`ED_SAVELOAD_NAME` `0x14035c908`, `EDC_TEST` `0x14035c868`, `MAPMODE_RADAR_SECTOR`
`0x140364f78`, `MAPMODE_RADAR_GROUND` `0x140364fb0`) show the enclosing dispatch is not
map-only; the radar-sector pair is the map branch. **The element whose opacity is halved
is the element being updated (`R14`)**, whichever branch reached the call.

Failure mode: the latch only clears while the element is being updated. If the element is
hidden (`+0x48 = 0`) while `+0xc7c == 1`, it stays at half opacity; when it is shown
again, the next update restores it. There is no persistent 0 from this pair (the halving
is multiplicative at most once, and 0.5 is the floor).

### Which vanilla path toggles which field

| field | path | site |
|---|---|---|
| `+0x48 = 2` | attach a live element | `Node::add` `0x14027fab3`; node init `0x1401938b9` |
| `+0x48 = 0` | destroy | `Body_Kill` -> `KillAndQueueDead` `0x1402805e0`; `SetStatePushDeadList` `0x140281330` |
| `+0xc7d` | toggle a mode panel | `Gui_ActivateElement` `0x14012d210` / `Gui_DeactivateElement` `0x14012ece0`, via `GUI::_HandleClick` |
| `+0xc7d = 0` | finish mission-ship selection | `Gui_ApplyMissionShipMapMode` `0x1401bc58c` |
| `+0x8f8` | fade/pulse/cross-fade per name | `setupPropsSecondaryMapModes` (many sites, e.g. `0x14014958f`, `0x1401496a7`, `0x140149959`, `0x14014ba5f`, `0x14014bc45`) |
| `+0x8f8` | radar-sector one-shot halve | `Gui_HalveOpacityOnce` `0x14015f6f0` |
| `+0x8f8` | full-screen black overlay | `Gui_CreateBlackOverlay` `0x1401ca216` |
| `+0x8f8` | fade-out then self-destruct | `Body_PreStepUpdate` `0x14001d4ef` then `Thunk_BodyKill` `0x14001d50b` |
| `+0x8ec`/`+0x8f0` | mesh overlay colour | `GUI_initializeFleetMapGui` `0x1401e358b`/`0x1401e3592` and the six repeats; `Gui_CreateBlackOverlay` |
| `+0x8d8` | stage of the element | `GUI_initializeFleetMapGui` (17 writes), `Gui_CreateBlackOverlay` `0x1401ca208` |
| `+0x114` (sprite) | first sprite's stage offset `+1` | `Gui_ApplyMissionShipMapMode` `0x1401bc55d` |
| `+0x3cc` | element animation state | `Gui_CloseRadioPanel` `0x1402431e8` (10), `Gui_CreateBlackOverlay` `0x1401ca268` (0 or 2) |

## Destroy / rebuild / clear paths

* `Gui_DestroyElementsByName(char *name)` `0x1401a9420` — despite the name it destroys by
  **prefix**: it calls `Gui_FindElements(name, &vec, false)` (`R8D = 0` at `0x1401a9441`)
  and then calls `[element + 0x48]` (`0x1401a9466`) on each match. Only active elements are
  found. Known map-relevant call: `Map_BuildMissileMarkers` `0x1401c4ee0` destroys
  `"MISSILE_MARK"` (`0x140364558`) and then re-creates markers, from `GUI_ClickFunc` at
  `0x14012fc48` and `0x14012fc8e`. `Battle_ApplySurvivorState` `0x1401bc6b0` destroys
  `"SHIPDESC_MAIN"` and `"PRESELECT"`.
* `Gui_DestroyElementsWithPrefix` `0x140242920` — prefix is **hard-coded `"A_"`**
  (string at `0x14036c790`, loaded at `0x14024294c`); same `vtable+0x48` trampoline; also
  clears `DAT_143a11961`. Callers:
  `creatureLogic` `0x140040bcf`, `Profile_ReplaceControlledShip` `0x1402a7d34`,
  `Profile_SetControlledShip` `0x1402a7e7b`. Any mod element whose name starts with `A_`
  is destroyed by these paths.
* `Gui_ClearChildLists(void *screenObject)` `0x14015cd50` — frees the pointer vector at
  `+0xe70`, compacts it, `Link_UnlinkFromNode`s each link in `[+0xe88, +0xe90)`, and
  zeroes the cached parent's `+0xa88`/`+0xe74`. It does **not** walk the Node child list
  at `+0x100`, so it detaches links but does not destroy child bodies. Called four times
  from `setupPropsSecondaryMapModes` (`0x14014c1ea`, `0x14014c30b`, `0x14014c4d6`,
  `0x14014cf26`), i.e. a mode-panel refresh can drop a mod child's *link* (its hit-test
  or back-reference) while the body survives.
* `Gui_ClearActiveElement` `0x14024c660` — calls the current active element's `vtable+0x330`
  (leave) and clears the active-element link `0x143a13e00`. Not a destroy.
* `GUI_initializeFleetMapGui` `0x1401e2300` — **creates only**. Its complete call list contains
  no `Gui_Destroy*`, no `Gui_ClearChildLists`, no `Thunk_BodyKill`; it ends by calling
  `selectMissileType` `0x140273640`, `setMissionBackground?` `0x1402743b0`,
  `PlayerFleet_UpdatePartStock` `0x140270cd0`, `GUI_InitializeElintPanel` `0x1401d9bf0`,
  `Gui_CreateRadarBackground` `0x1401ed460`, `handleIRST?` `0x1401dc...`,
  `setRadioBackground` `0x1401db7c0`. It is called from `mainDialogWithChoices` `0x1400af701`
  and the mission script `0x1402b3d6a`; there is **no guard** (`FindGuiElement("MAP_CHART")`
  and similar are absent), so a second call duplicates the whole cockpit. The script
  call site is preceded by `Gui_SetScreenShade(0, 0, 6.0, ...)` `0x1402b3d60`.

## What happens to a mod's children

* A child attached the native way (`parent->vtable+0x50(parent, child, 0, 0)`) is a
  `Node::add` child: it lives in the parent's `+0x100` DLL and gets `state = 2`.
* `KillAndQueueDead` walks `+0x100` and calls `vtable+0x40` on every child, so **a child
  dies with its vanilla parent**, even if the mod cached the pointer. The child's own
  `KillAndQueueDead` clears its links and sets `state = 0`.
* The child is also in `GUI_ELEMENTS` (its own `CreateShell` registered it), so after the
  parent dies, `FindGuiElement(childName)` returns nothing (state 0) but the registry node
  exists until the child's own destructor runs in `CollectDeadNodes`.
* Hiding with `+0x48 = 0` (the CCU pattern) is correct while the parent lives, but it makes
  the child invisible to the recursive kill (`if (state != 0)`), so a hidden child of a
  dying parent becomes the leak described above. The safe order is: re-show (`2`)
  → let the parent kill it, or keep the pointer out of the parent and re-create after the
  parent's death.
* `Node_ChildCallB0` `0x140280010` broadcasts the world-registration slot to children, and
  `GuiMapMap_RegisterHudMarkers` ends with it, so a live child is registered in the marker
  passes on its own even if the mod never calls the registration itself.

## Why an element disappears: five distinct mechanisms

1. **Destroyed** (`+0x48 = 0`, then unlinked and freed). Cause: prefix destroy
   (`"A_"`, `"MISSILE_MARK"`, `"PRESELECT"`), a parent's death, or an explicit
   `Thunk_BodyKill`. After `state = 0` the element is not found, not updated and not drawn;
   after `CollectDeadNodes` the pointer is dangling. This is the only permanent loss.
2. **Alive but not registered for drawing** — `GuiMapMap_RegisterHudMarkers` returns
   immediately when `opacity <= 0.0` (`COMISS` at `0x14015de98`, `JNC 0x14015e911` at
   `0x14015de9f`). Opacity `0` therefore
   removes the body from the HUD marker tables for that frame. The element still exists,
   still updates (`Gui_Update` does not test opacity) and can be restored by writing a
   non-zero opacity.
3. **Drawn, but dark** — a full-screen `BLACK` element above the map GUI (see the event
   section) or `MAPMODE_SHADOW` at stage `0x3f` (agent B / `strategic-map-gui.md`). No
   element is hidden; the pixels are multiplied or covered.
4. **Not rendered because the scene is elsewhere** — `VideoTask_Dispatch` `0x140300c20`
   selects a different routine when the task index (`R9D`, stored in `0x148015fc4`) is
   `1`: `VideoTask_RenderFadeScene` `0x14030e670`. The only caller with index `1` found is
   `ShipDesign_RenderPreviewFrame` `0x14024baa8`; `SomethingVideoTask` calls with `0`
   (`0x140317b23`, `0x140317d3e`). So a campaign take-off/landing does **not** swap the
   map renderer; the map scene keeps drawing.
5. **Stuck at half** — `+0xc7c` remains `1` while the element is not updated (hidden by
   `+0x48`, or not in the scene). Restored on the next update after it is shown again.

The classic "visible until I open a panel" case is (2) or (3): the panel click either
toggles `+0xc7d`, which makes the per-element pass write `+0x8f8 = 0`/`0.2` for the
affected names, or opens `RADIO_PANEL`/the mission panel, which arms the blackout/radio
fade globals. It is not a destroy.

## Event paths that touch the map GUI

Added 2026-12-09 from the `[game]` observation that strategic-map lighting depends on
take-off, flight, landing and being hit by a missile. The short answer: **these events do
not hide or destroy map GUI elements; they either (a) put a full-screen black overlay
above the GUI, (b) change the escadra's map-icon body scale, or (c) change the global
screen-shade amount.** The only destroy calls in the event scripts are the cleanup of the
overlay itself and the preselect/missile-marker rebuilds.

### The BLACKOUT overlay (`pixels dark, elements untouched`)

Singleton pointer `0x143a13b08` (a `Link` payload; the link object starts at
`0x143a13b00`).

`Gui_BlackoutOverlay_BeginClear` `0x1402130b0` (`fade = 1`) and
`Gui_BlackoutOverlay_BeginOpaque` `0x140213fc0` (`fade = 0`) are get-or-create:

* when `0x143a13b08 == 0` they call `Gui_CreateBlackOverlay` `0x1401ca120` with the fade
  flag;
* otherwise they store the incoming float into `+0x3d0` and force `+0x3cc` to `0` when it
  was `> 1` (clear) or to `2` when it was `< 2` (opaque); they return true only when the
  transition has already finished (`+0x3cc == 1` / `== 3`).

`Gui_CreateBlackOverlay`, exact field writes from the disassembly:

```text
name        "BLACK" (0x140353818), background "flash_large_shadow"
stage       +0x8d8 = zOrder (6th arg)                      0x1401ca201/0x1401ca208
opacity     +0x8f8 = 0.0 when fade==1, else 1.0             0x1401ca20e..0x1401ca216
logic       +0x3c4 = 10000 (0x2710)                         0x1401ca22a
logicActive +0x3c8 = 1                                      0x1401ca234
delay       +0x3d0 = arg2 (XMM1)                            0x1401ca23b
duration    +0x3d4 = arg4 (XMM3)                            0x1401ca244
state       +0x3cc = (fade ^ 1) * 2                         0x1401ca261..0x1401ca268
meshRender  +0x8ec = 1                                      0x1401ca26e
meshColor   +0x8f0 = colour (arg3, R8D)                     0x1401ca275
focusable   +0xa38 = arg7                                   0x1401ca283
links       SetLink(0x143a13b00, node), SetLink(0x143a1c230, node)
```

It is a real GUI body on the world root, `meshRender` on, pure black, at the caller's
stage. Callers set that stage to **`0x45`** in the paths read:
`Camera_DeathCamFocus` `0x140251efc` (death cam), `Dialogue_EvaluateMarkupTag` `0x140230bca`
(`BeginOpaque`), and `Screen_UpdateLevelSeria` passes a computed `RCX-0x1f` at
`0x1402b19c5`. Since the map panels are stage `0x3f`/`0x40`/`0x41`
(`GUI_initializeFleetMapGui`), a stage-`0x45` black element is drawn **after** them and
covers the cockpit as it fades in — the GUI is still there, only black on top.

`[game]` this matches the observation: the map dims when a missile hits (death cam) and
during the mission cutscenes, then comes back when the overlay fades out.

Destroying it: the mission script calls `[singleton->vtable + 0x48]` (i.e. `Thunk_BodyKill`)
directly at `0x1402ae077`, `0x1402aee59`, `0x1402bfd3b` and `0x1402c1ebf`, right after
`Gui_RemoveCursorTexture` `0x140242c10` and clearing the input byte `+0xaa`. So the
overlay is destroyed, not merely faded, at the end of a transition — and the pointer
`0x143a13b08` is what `BeginClear`/`BeginOpaque` check next time.

`Camera_DeathCamFocus` `0x140251eb0` (missile hit / flagship loss): it first
`SetStatePushDeadList(node, 2)` `0x140251ed0`, then if the singleton exists it resets
`+0x3cc` to `0` when it was `> 1` and writes `+0x3d0 = 0.3` (`0x140251f19`/`0x140251f1f`);
if not it calls `Gui_CreateBlackOverlay(1, delay 0.3, colour 0xff000000, duration 0.95,
parent 0, zOrder 0x45, flag 0)` `0x140251f09` with `XMM1 = 0.3` (`0x1403546b0`),
`XMM3 = 0.95` (`0x140354738`). `Nuke_Detonate` `0x14002bf9c` and `0x14002c0e1` set
`+0x8f8 = 1.0` on the flash bodies (they are the bright half, not the map).

### Take-off (`body scale`, not GUI state)

`Escadra_ApplyMapModeFields` `0x1400f92b0`, called from the function Ghidra labels
`Profile_InitTutorial` `0x140290210` at `0x140291685`. The call site sets the escadra's target,
calls the camera follow `0x140251fd0` and then walks the child list; the current name
`Profile_InitTutorial` (it was `Profile_InitTutorial` before the rename) covers more than the
tutorial path [guess] — see "Uncertain".

* if the attached body `+0x2c0` exists, writes `1.0` into `+0x564` and `+0x568..+0x57c`
  (skipping any field preset to `-1.0`);
* altitude / altitude-need `9000.0`, velocity coefficient `1.0`, `enginesOn = 1`;
* for the player escadra, `FindGuiElement("MAPMODE_THRUST_SLIDER")` then
  `vtable+0x2f0(slider, 0.0)` (`Gui_SetValueAndText` `0x14016be10`);
* re-rolls `+0x18c` between 300 and 600 and resets each missile property's `+0x16c`,
  burn generation and `+0x248 = 1.0`.

No GUI element is hidden, no opacity is touched. The effect a mod sees is the fleet icon
body changing scale (so anything a mod positions by reading that body moves/resizes).

### Landing / merge / return from combat (`body scale = 0`)

`Escadra_ClearMapModeFields` `0x1400f9170` is the mirror: body scale fields `0`,
`targetPos = position`, altitude/velocity/`enginesOn` `0`, `+0x461 = 0`, thrust slider
`1.0`, re-rolls `+0x18c` between 900 and 2700. Callers: `Fleet_CreateEscadraFromShips`
`0x1401c7216`, `Escadra_DetachShips` `0x140201b18`,
`Escadra_SplitDetachmentByFuelRange` `0x14020e73a`, `SCR_COMBAT_ReturnToMap` `0x1402ce4fa`,
`spawnEndgameShips?` `0x14026291e`, and the mission script `0x1402b1b3b`, `0x1402c2151`.
`Escadra_DetachShips` also writes the mission-selection flag `0x147fc6fd6 = 0`.

### Mission-ship selection and the button reset

`Gui_ApplyMissionShipMapMode` `0x1401bc500` (called from `GUI_ClickFunc` `0x140132a21`,
`0x1401332ac`, `0x1401338fe`, all behind `0x147fc6fd6 != 0` and the click button `R13D == 2`):

* `Gui_FindElements("MAPMODE_MISSION_SHIP", &vec, exact)` `0x1401bc536`;
* for each: `first sprite = [element+0x8c0][0]`, `[sprite+0x114] = 1` (stage offset);
* `Gui_SetSpriteAnimation([element+0xbd8], "button_03_on", 1, 0, 0)` `0x1401bc587`;
* `[element+0xc7d] = 0` `0x1401bc58c`;
* `SilentStrike_UpdateMissionPanel` `0x14027b460` — this is what writes `0x147fc6fd6`.

`Gui_ResetButtonDefaults` `0x1401bc600` (called from `GUI_ClickFunc` `0x140132446`,
`0x140132ad4`), the "leave the mode" path: walks the four-entry global button table
`0x143a15a70..0x143a15ad0` (stride `0x18`, element at `+8`), writes `+0xc00 = 0`,
`+0xe50 = 0xffff9900`, `+0xe08 = (float)(+0xbc0 != 0)`, sets sprite animation
`"switch_01"`; then `0x143a1c3e0 = 0`, `SetLink(0x143a13c60, 0)`, `0x147fc6fd7 = 0`
(the map-target-tool byte). It resets values, never hides or destroys.

The mission flag `0x147fc6fd6` (writers: `Level_ResetGlobalState` `0x1402cbf2b`,
`Escadra_DetachShips` `0x140201d61`, `SilentStrike_UpdateMissionPanel` `0x14027bf2e`) is the
"rear/adjust" mode gate that also makes `GUI_ClickFunc` route clicks into the mission-ship
branches; clearing it is what ends the mode, so a mod that draws while it is set must
handle both states.

### Radio panel (`open flag + global fade`, no destroy)

`Gui_CreateRadioPanel` `0x1401f0b20` sets `0x147fc6fd5 = 1` (also `radioInterceptionMinigame`
`0x1401efa8f`). `Gui_CloseRadioPanel` `0x140243110` finds `"RADIO_PANEL"` and stores
`10` in `+0x3cc` (`0x1402431e8`), sets `0x147fc6fd5 = 0` and unlinks `0x143a15ae8`. It
does not destroy the panel: closing is an animation state.

The per-element pass reads the flag at `0x14014ac63` and drives two global floats
`0x1439f1480` / `0x1439f1484` (clamped to `[0,1]`, `0x14014ac28`..`0x14014ac50`) — a
radio-panel fade rather than per-element opacity. A mod element that should track the
radio dimming has to read those globals, not `+0x8f8`.

### Battle outcome / preselect cards

`Battle_ApplySurvivorState` `0x1401bc6b0`: `Gui_FindElements("PRESELECT_DECK", exact)`, then
`Gui_DestroyElementsByName("SHIPDESC_MAIN")` and `("PRESELECT")`, rebuilds result cards,
restores `+0x8f8` on a list of bodies from a saved value (`0x1401bc8xx`), restores `+0x3c8`
bytes (the second loop), and sets `DAT_143a11962 = 1`. This is a real destroy-and-rebuild,
but of the pre-combat cards, not the map cockpit.

### Screen shade globals

`Gui_SetScreenShade` `0x1402566c0` writes `0x143a1196c` (mode), `0x143a11970`,
`0x1403c0e58`/`0x1403c0e5c`, `0x1403c12e8`/`0x1403c12ec`, and links the shade element at
`0x143944470`. The mission script calls it with mode `0` and no element
(`0x1402b3d60`) immediately before re-building the fleet map GUI, which is the "clear
any pending screen shade" step. The animated strength `0x143a11968` is the value
`VideoTask_RenderMapScene` tests before the post-process (see
`strategic-map-gui.md`), so a mission script that leaves it non-zero darkens the whole
frame — again "drawn but dark", not "element hidden".

### Summary of the event question

| event | route | elements hidden/freed? | pixels dark? |
|---|---|---|---|
| take-off | `Escadra_ApplyMapModeFields` `0x1400f92b0` | no | no (body scale only) |
| landing / merge / return | `Escadra_ClearMapModeFields` `0x1400f9170` | no | no (body scale only) |
| mission cutscene | `Screen_UpdateLevelSeria` -> `BeginClear/BeginOpaque` -> `Gui_CreateBlackOverlay` | no | **yes**, stage-`0x45` black overlay |
| missile hit / death cam | `Camera_DeathCamFocus` `0x140251eb0` | no | **yes**, stage-`0x45` black overlay |
| missile markers rebuilt | `Map_BuildMissileMarkers` `0x1401c4ee0` | **yes**, `"MISSILE_MARK"` prefix | - |
| radio panel | `Gui_CreateRadioPanel` / `Gui_CloseRadioPanel` | no (animated state `+0x3cc`) | via global `0x1439f1480/84` |
| ESC / quit menu | `QUIT_BLACK` + shade post-process (other note) | no | yes |

So "the GUI became dark after X" is an overlay or a global shade; "the GUI element
vanished" is the destroy/prefix or opacity-0 paths. The two must not be conflated when
diagnosing a mod.

Ranking these against the blackboard refinement ("uniform across all vanilla panels",
"sharp rather than a slow ramp"):

1. **Full-screen `BLACK` overlay** — uniform (it covers every stage `<= 0x45`, including
   all map panels), a discrete state switch (`+0x3cc` forced to `0`/`2`, opacity set to
   `0`/`1` at creation), then a **sustained** darkening held until the mission script
   destroys the singleton. The ramp to the new opacity is governed by `+0x3d4` (0.95 s in
   the death cam, 1.0 in the cutscene arms) — fast but not one frame. This is the best
   fit for "sharp change that affects vanilla panels too".
2. **Screen-shade mode** — `Gui_SetScreenShade` `0x1402566c0` writes the mode globals
   uniformly; a mode change is abrupt and sustained for as long as the mission script
   leaves it set. It hits everything drawn before the post-process.
3. **Per-body flash** (`Nuke_Detonate` setting `+0x8f8 = 1.0`, `Body.lightPow` feeding
   `handleLightShifts?` `0x1401b2320` from `GuiMapMap_RegisterHudMarkers` `0x14015de93`)
   — neither uniform nor sustained: it is the bright event itself, one body at a time.
4. **`MAPMODE_SHADOW` / time-of-day** — static per-frame multipliers, not event-driven.

So the event paths act by **drawing a black polygon above the GUI** (and by switching the
global shade mode), not by hiding elements and not by a per-element brightness field.

## Confirmed / uncertain

Confirmed with inspected bytes/decompiles:

* the registry addresses, node layout, sorted insert, and the `CreateShell -> +0x30 ->
  Gui_InsertElementIntoGlobalList` registration chain (`0x14004efda`, `0x140224ae0`);
* `+0x48` state semantics and every transition (`Node::add`, `KillAndQueueDead`,
  `SetStatePushDeadList`, `CollectDeadNodes`);
* the destroy pipeline (`Body_Kill` -> `Node_KillSelf` -> `KillAndQueueDead` ->
  `CollectDeadNodes` -> `Gui_Destructor` -> `Gui_UnlinkAndFreeNode`);
* `+0xc7d` is the toggle byte, not the draw state; `IsActive` is `state >= 2`;
* `Gui_DestroyElementsByName` destroys by prefix and `Gui_DestroyElementsWithPrefix` uses
  the hard-coded `"A_"`;
* `+0x8f8` is opacity, `GuiMapMap_RegisterHudMarkers` early-outs at `<= 0`, and the
  Halve/Restore pair with latch `+0xc7c`;
* `Gui_Update` calls the 35 KB per-element property pass through `+0x348`;
* `Gui_CreateBlackOverlay` field offsets and the mission-script/death-cam use of the
  stage-`0x45` black overlay;
* `VideoTask_Dispatch` index `1` is the fade scene and the campaign callers pass `0`;
* the event paths darken by a stage-`0x45` `BLACK` GUI overlay and by the global screen
  shade; they do not hide or free map elements (the only destroy in them is the overlay's
  own cleanup and the preselect/missile-marker rebuilds).

Uncertain / not read:

* the complete name -> branch map of `setupPropsSecondaryMapModes` (35 KB; only ~6 regions
  read). Which map element gets which opacity sine/const is therefore not enumerated.
* the consumer of the element animation state `+0x3cc` and of `logic == 10000`. The
  blackout's opacity animation (0 -> 1 over `+0x3d4`) was not traced to a function; the
  mission script only arms state `+0x3cc` and destroys the object.
* whether vanilla ever writes `+0x48 = 1` outside `CollectDeadNodes` (not found).
* the four `Gui_ClearChildLists` call sites' branch purpose in the mode pass.
* the caller `0x140290210` (`Profile_InitTutorial`) of `Escadra_ApplyMapModeFields`: the
  8,206-byte body contains the target/camera/thrust-slider sequence that looks like the
  take-off order, but its real identity was not established.
* the element names built by `GUI_initializeFleetMapGui` (only `MAP_CHART` `0x140364dd8` was
  read by name; the other creations were counted, not identified).
* whether the blackout overlay's `+0x3cc` is also driven by `setupPropsSecondaryMapModes`
  (the function reads/writes `+0x3c8` and `+0x3cc` of the element under update, and the
  overlay is a GUI element, so it may be — not verified).
* the module behind the indirect `0x14808769c` data reference in the video-task area.

## Rename and improvement suggestions

Recorded only; nothing was renamed.

| address | current name | suggested | evidence |
|---|---|---|---|
| `0x1401a9420` | `Gui_DestroyElementsByName` | `Gui_DestroyElementsByPrefix` | it passes `R8D = 0` (prefix mode) to `Gui_FindElements` at `0x1401a9441` and destroys every match |
| `0x140242920` | `Gui_DestroyElementsWithPrefix` | `Gui_DestroyA_PrefixedElements` | prefix is the literal `"A_"`, not a parameter |
| `0x14012db80` | `Gui_SetupPropsSecondaryMapModes` | `Gui_OnSecondaryProps` | 16-byte thunk to the per-element pass, vtable `+0x348`, called from `Gui_Update` |
| `0x140146840` | `setupPropsSecondaryMapModes` | `Gui_RefreshElementProperties` | 35 KB per-name/per-frame property refresh (opacity, stage, focusable, values); the current name implies a one-shot map-mode setup |
| `0x14015f6f0` / `0x14016c2a0` | `MapModeProps_Halve/RestoreFloat8f8` | `Gui_RadarSectorOpacityHalve/Restore` (if the branch identity is proven) or keep the field-based name | the pair is a generic one-shot opacity halve with latch `+0xc7c`, called for the radar-sector branch; "map-mode props" is the enclosing pass, not the operation |
| `0x14015de50` | `GuiMapMap_RegisterHudMarkers` | `GuiMapMap_RegisterInWorldLists` | it is vtable `+0xb0`, registers the body in the HUD marker tables and broadcasts to children; it does not only register markers |
| `0x140224ae0` | `Gui_InsertElementIntoGlobalList` | `Gui_RegisterElementInGlobalList` | inserts exactly one element into the sorted `GUI_ELEMENTS` list |
| `0x140243110` | `Gui_CloseRadioPanel` | `Gui_BeginRadioPanelClose` | it sets `RADIO_PANEL+0x3cc = 10` and clears the open flag; it never destroys or hides the panel |
| `0x140251eb0` | `Camera_DeathCamFocus` | keep; note the blackout side effect in the plate | it arms/destroys the stage-`0x45` overlay as part of the death cam |

## Remaining questions

1. Which branch of `setupPropsSecondaryMapModes` owns each `MAPMODE_*` name, and what
   opacity/stage does each branch write? (Needs a bounded instruction scan over the whole
   35 KB body keyed on the string addresses near each branch.)
2. Who animates `+0x3cc` for the `BLACK` overlay and for `RADIO_PANEL`? Not found; the
   mission script only sets the state.
3. Is `+0x48 = 1` ever a steady state in normal play, or only the collector's transient?
4. Does `Gui_ClearChildLists` (four calls in the mode pass) run for map-mode panels, and
   does it break a mod child's hit-test link without killing the body? (The call sites
   were located but not their enclosing names.)
5. Does anything else call `vtable+0x48` on map-mode elements, or is `Thunk_BodyKill` reachable
   only through the prefix destroys and the mission-script overlay cleanup?
