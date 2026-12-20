# Element render pass and draw gates (strategic map, 1.163)

Program: `Highfleet.exe.unpacked.exe v1.163`, project `HighfleetServer`, image base
`0x140000000`. Study date: 2026-12-09. Read-only.

Scope: how a strategic-map GUI element becomes pixels — `Gui_RenderElementPass`, the draw
submission path, and every gate (active flag, stage, opacity, filter vector, frame stamp,
identifier dispatch) that can skip or double-draw an element.

Related: [sprite lighting](01-sprite-lighting.md), [lifecycle](02-map-gui-lifecycle.md),
[signatures](03-signatures-and-call-sites.md), `hf_graphics/strategic-map-gui.md`.

Status: **complete for the paths below** (agent A). Every address was re-resolved with
`get_function_by_address` on 2026-12-09 before use; entry points had not drifted. Nothing
in the program was modified.

## What was read

| address | function | method | result |
|---|---|---|---|
| `0x14014f370` | `Gui_RenderElementPass` (body `0x14014f370`–`0x1401574a4`, 0x8134 B, 6642 instr) | prologue/epilogue windows, 71 jump targets, string-reference scan, offset scan, call census | confirmed: it is an **identifier switch**, not a generic drawer |
| `0x14012e7e0` | `Gui_DrawElement` (16 B) | `disassemble_function` | it is a thunk: `Gui_RenderElementPass(this); return true` |
| `0x140360ed8` | GUI vtable (data) | `read_memory` | slot `+0x350` = `0x140361228` = `Gui_DrawElement` |
| `0x140005e60` | `Node_IsStateActive` (8 B) | `disassemble_function` | `return *(int*)(this+0x48) >= 2` |
| `0x14012db60` | `Gui_IsElementActive` (0x13 B) | `disassemble_function` | `return this->vtable[+0x78](this) != 0` |
| `0x14015cd50` | `Gui_ClearChildLists` (0xa0 B) | `disassemble_function` | two container resets + two field clears |
| `0x14030a6b0` | `VideoTask_RenderMapScene` (0x3fb4 B) | targeted `disassemble_bytes` windows, global-reference scan | sprite pass, stage loops, M11, shade, bloom, loop 2 |
| `0x14004dd50` | `Body_UpdateRenderTransform` (587 B) | `decompile_function` (already plated) | frame stamp, +0x95c projection, +0x98c opacity |
| `0x140033ac0` | `Body_GetInheritedLightShift` (0x36 B) | disassembly | opacity chain, **no global ambient** |
| `0x140033b00` | `Body_GetInheritedStage` (0x43 B) | disassembly | stage accumulates up the master chain |
| `0x1401726e0` | `Gui_TransformQuadsAndSubmit` (0x3be B) | `decompile_function` | quad batch → `*0x1439e8668 +0x2d8` |
| `0x1402fa100` | `Gui_FlushDrawList` (0x72 B) | disassembly | deferred draw list flush |
| `0x140168410` | `TextGrid_LayoutProjected` (0x3da B) | `decompile_function` | grid gate, colour, `+0x91c/+0x91d/+0x91e` |
| `0x14016da50` | `TextGrid_DrawCells` (0x383 B) | `decompile_function` | submit via `DAT_1439e8228 +0x2e0` |
| `0x140168c00` | `Slider_DrawTextGrids` (0x55f B) | not decompiled; call/offset evidence only | see "not read" |
| `0x1402566c0` | `Gui_SetScreenShade` (0x72 B) | disassembly | mode + node link + 6 scalars |
| `0x1401ca120` | `Gui_CreateBlackOverlay` (0x1c1 B) | `decompile_function` | full-screen `"BLACK"` mesh body, stage/colour/opacity/logic |
| `0x1402130b0`, `0x140213fc0` | `Gui_BlackoutOverlay_BeginClear` / `_BeginOpaque` | `decompile_function` + xref list (35 sites) | event-armed fade singleton `DAT_143a13b08` |
| `0x1402ac970` | `Screen_UpdateLevelSeria` (oversized, 118 KB) | xref scan + `disassemble_bytes` windows only | shade calls, blackout calls, candidate-C colour block |
| `0x140006d70`, `0x140011810`, `0x140194d20` | destructors used by `Gui_ClearChildLists` | `get_function_by_address` | `Array_DestroyStringRange32Alt`, `Link_UnlinkFromNode` |

Not attempted, by rule: `decompile_function` on `Gui_RenderElementPass`,
`VideoTask_RenderMapScene`, `Screen_UpdateLevelSeria`.

---

## 1. There are two draw paths, not one

A strategic-map GUI element reaches the screen through **two independent paths**, and a
symptom is usually one of them failing while the other still works:

| # | path | entry | what it draws | driven by |
|---|---|---|---|---|
| **P1** | body/sprite pass | `0x14030b9c0` loop in `VideoTask_RenderMapScene` | each body's **first sprite** (`body+0x8b8`) through `Hud_DrawSpriteAt`, or its mesh through vtable `+0x248` | the global body list `0x143a51280`, count `0x143a51154` |
| **P2** | element content pass | vtable slot `+0x350` → `Gui_DrawElement` `0x14012e7e0` → `Gui_RenderElementPass` `0x14014f370` | the **per-identifier content**: clock, alert hints, loot bar, map chart text, map marks, missile widgets, radar scopes, radio panels, fuel readouts | whoever calls the element's draw virtual (panels call it as their base draw, e.g. `Panel_Draw` `0x140167310`, `Slider_Draw` `0x140167cc0`, `Gui_Draw` `0x140166420`) |
| **P3** | text-grid pass | `TextGrid_LayoutProjected` `0x140168410` / `Slider_DrawTextGrids` `0x140168c00` | the `Distortion`/`TextGrid` nine-slice behind buttons (`element+0xb78`) | the same element draw virtual (`+0x2c8`) |

`Gui_RenderElementPass` is therefore **not** a generic "draw this element's sprites" routine.
It is a ~70-branch `name == "..."` switch that draws *vanilla map-HUD content*. This single
fact explains most of the reported behaviour:

* a mod element whose identifier is not in the switch gets **P2 = nothing**. Its `+0xb78`
  grid and `+0x8b8` sprite are still drawn — by P3 and P1 — which is why a mod button can
  show its plate but never its text/alarm content.
* pressing the same element into P2 is impossible from outside: the switch keys on the
  identifier string, so only an element that is *named* like a vanilla widget can reach
  those branches.

### 1.1 `Gui_DrawElement` and the vtable slot

```text
14012e7e0  SUB  RSP,0x28
14012e7e4  CALL Gui_RenderElementPass        ; RCX already holds the element
14012e7e9  MOV  AL,1
14012e7eb  ADD  RSP,0x28
14012e7ef  RET
```

The slot is data, not code: GUI vtable `0x140360ed8` + `0x350` = `0x140361228`, whose qword
is `0x14012e7e0` [code]. `0x14012e7e0` also appears in eleven other vtable-shaped data
runs (`0x14807f2d0`, `0x140361588`, `0x140362058`, `0x1403623e8`, `0x140362770`,
`0x140362af0`, `0x140362e50`, `0x1403631b0`, `0x140369b40`, `0x140369ea0`), i.e. every
`Gui`-derived class shares the same base draw and therefore the same switch. The return
value is always `true`; nothing gates on it.

---

## 2. The per-element path, gate by gate

Order below is the order the hardware sees a pixel. A failure at any gate produces
"element present in the list but nothing on screen". G0–G2 are per-frame; G3–G4 are
per-element and only execute if G0–G2 pass.

### G0 — the element must be in a draw list at all

| what | where | field |
|---|---|---|
| global sprite list | `0x143a51280`, count `0x143a51154` ([code] `0x14030b99b`, `0x14030b9a7`) | list entry = body pointer at `+0`, stride `8` |
| per-layer marker arrays | `0x143faa688 + layer*0xea600`, count `0x1403a51160 + layer*4` ([code] `0x14030d1a9`, `0x14030d174`) | entry = 24 bytes, body pointer at `+0`; the stage loop's filter vector uses body pointer at `+8` |
| per-layer counts alias array | `0x140395d1d0 + layer*4` used by loop 2 ([code] `0x14030de4f`) | second count source added to the first |

`0xea600 = 0x9c40 * 24`: 40 000 entries per layer, 60+ layers. A body that is in neither
list cannot be drawn by the scene at all, regardless of flags.

### G1 — `active`: `+0x48` is a state int, not a bool

```text
14030b9c3  TEST RCX,RCX                 ; body != null
14030b9c6  JZ   skip
14030b9cc  MOV  RAX,[RCX]               ; vtable
14030b9cf  CALL qword ptr [RAX + 0x78]  ; -> Node_IsStateActive
14030b9d2  TEST AL,AL
14030b9d4  JZ   0x14030bb02             ; skip body
```

and `0x140005e60` is the whole callee:

```text
140005e60  CMP dword ptr [RCX + 0x48], 0x2
140005e64  SETGE AL
140005e67  RET
```

**The active gate is `*(int*)(element+0x48) >= 2`** [code]. `+0x48` is a small state enum
(deactivate/activate ladder), so writing `1` or `0` to it — which a naive hook does when it
treats it as a boolean — disables the element exactly like writing 0 to a flag would, while
a write of `2` keeps it alive. `Gui_IsElementActive` `0x14012db60` is the same test through
the virtual:

```text
14012db60  MOV  RAX,[RCX]
14012db67  CALL qword ptr [RAX + 0x78]
14012db6a  TEST AL,AL
```

Any mod that gates on "active" must use `>= 2`, not `!= 0`.

### G2 — the frame stamp: `Body_UpdateRenderTransform`

```text
14030ba31  MOV  EDX,ESI                 ; the frame stamp taken once at 0x14030b8cf
14030ba33  MOV  RCX,R9                  ; body
14030ba36  CALL Body_UpdateRenderTransform
```

`Body_UpdateRenderTransform` `0x14004dd50` starts with

```text
if (*(int*)(this+0x958) != param_2) { ...everything...; *(int*)(this+0x958) = param_2; }
```

so the **second and later calls in the same frame do nothing** [code]. Everything the later
passes read is therefore whatever the first call produced:

| field | written by the transform | used by |
|---|---|---|
| `+0x95c` / `+0x960` | projected screen position | sprite origin, text-grid origin, marker placement |
| `+0x96c` | render angle | `Hud_DrawSpriteAt` rotation |
| `+0x970..+0x97c` | rotation matrix | sprite quad transform |
| `+0x980` / `+0x984` | `scaleX/z`, `scaleY/z` (`z` = product of `+0x90c` up the master chain) | sprite scale |
| `+0x988` | `ZOOM_LEVEL * 0.142857` when `scalable` (`+0x91d`), else `1.0` | sprite scale |
| `+0x98c` | opacity × every ancestor's `+0x8f8` (`Body_GetInheritedLightShift`) | sprite alpha, text-grid alpha |

Consequences that cause visible symptoms:

* **Skip by stale transform.** If the body was not in any list that frame (G0) but its
  `+0x958` holds the *current* stamp (because some other pass, or a mod, called the
  transform with that stamp), the transform is skipped and the element draws at the
  previous frame's projection — a one-frame flicker, or a sprite glued to a stale screen
  position while the map pans.
* **Double submission is not prevented by the stamp.** The stamp only prevents *recomputing*
  the transform. Drawing is a separate loop (G3), so a body present in two lists is drawn
  twice with identical data (see §4).
* `Body_GetInheritedLightShift` `0x140033ac0` multiplies `+0x8f8` up the `master` chain:
  `f = param * this->+0x8f8; while (node=node->+0x88, (node->+0x28 & 0xf)==0xf) f *= node->+0x8f8`.
  It reads **no global**: there is no ambient/light term here [code]. Halving `+0x8f8`
  (`Gui_HalveOpacityOnce` `0x14015f6f0`) therefore halves the alpha of the element
  *and all its descendants*, which is the "opacity halving" symptom.

### G3 — layer/filter selection inside the stage loops

Loop 1 walks layers `0x3c .. 0x45` (exit test `CMP EDI,0x46` at `0x14030d73b`). For every
24-byte entry of the layer array:

```text
14030d1d0  R9 = [RSI]                  ; entry->body
14030d1d3  TEST R12,R12 ; JZ 0x14030d299      ; R12 = filter vector [RBP+0xc8]
14030d1dc  TEST R9,R9   ; JZ 0x14030d5c9      ; null entry
14030d220  CMP [RCX],R9 ; JZ 0x14030d299      ; RCX walks filter entries +8, stride 0x18
...        else JMP 0x14030d5bd              ; not in filter -> skip, transform not called
```

**A non-empty filter vector is a whitelist.** Any body not in it is skipped *including* its
transform call (`0x14030d2e2`), so it keeps a stale `+0x958` and a stale projection. When
the vector is null the loop draws everything in the layer. Which vector is passed depends on
the caller of this scene path — the same code runs with and without it, which is why an
element can draw on one frame and not the next while nothing about the element changes.

After the filter, the shade abort test runs (`0x14030d299`, see §5). If it passes:

```text
14030d2db  EDX = [RSP+0x54]            ; frame stamp
14030d2e2  CALL Body_UpdateRenderTransform
14030d408  CMP byte ptr [RDI+0xe05], R15B   ; R15B = 0 here
14030d40f  JZ  0x14030d4e5                  ; skip marker draw, keep iterating
```

`+0xe05` is a per-body byte that suppresses the marker draw for that body [code at
`0x14030d408`]; it is not the same as `active`.

### G4 — P1: sprite vs mesh for the body

```text
14030ba3e  R11 = [body + 0x8b8]        ; first sprite, or null
14030ba48  JZ  0x14030baaf             ; no sprite -> try mesh
   ... push +0x98c alpha, +0x988 scale, +0x96c angle, +0x964 pos, +0x970 matrix
14030baa8  CALL Hud_DrawSpriteAt        ; (sprite, body, ...)  -> Sprite_PrepareRenderQuad
14030baaf  CMP byte ptr [body+0x8f4], 0
14030bab7  JZ   skip                    ; neither sprite nor mesh
14030bab9  CMP byte ptr [body+0x91d], 0 ; scalable
14030bac1  JZ   use 1.0 ; else XMM3 = ZOOM_LEVEL [0x1403c11c4]
14030bafc  CALL qword ptr [vtable + 0x248]   ; body mesh draw
```

So `+0x8b8` (sprite begin) and `+0x8f4` (own-draw flag; naming not confirmed — the
`+0x8ec` "meshRender" byte in `strategic-map-gui.md` is a different field) decide whether
the body contributes geometry at all. `+0x98c` is the alpha handed to the sprite; the
sprite's own colour `+0x118` is the RGB (see §3 and agent B's note).

### G5 — P2: `Gui_RenderElementPass` is entered only for GUI-coded nodes

```text
14014f370  TEST RCX,RCX ; JZ  epilogue
14014f421  MOV  EAX,[RCX+0x28]
14014f424  AND  EAX,0x4000f
14014f429  CMP  RAX,0x4000f
14014f42f  JNZ  0x14015743d            ; not a CODE_GUI node -> return, draw nothing
```

`(node->code & 0x4000f) == 0x4000f` is the same mask the scene uses for its `CODE_GUI`
tests (`0x14030d350`, `0x14030d42f`). An element that lost that bit — for example a body
rebuilt through a path that only sets the low `0xf` body nibble — keeps drawing its sprite
via P1/P3 but loses *all* of its P2 content. That is a real "text disappeared but the
button is still there" mechanism.

---

## 3. `Gui_RenderElementPass`: the identifier switch

### 3.1 Shape

```text
14014f435  RBX = element + 0xa40          ; identifier: data, len +0x10, cap +0x18
14014f43f  RDI = [RBX+0x18]               ; capacity
14014f443  CMP RDI,0x10 ; JC inline       ; capacity < 16 -> inline bytes
14014f449  MOV RCX,[RBX]                  ; else heap pointer
14014f44c  R12 = [RBX+0x10]               ; length
14014f450  R13D = 0x10
14014f456  CMP R12,R13 ; JNZ 0x14014f960  ; length != 16 -> next group
14014f462  LEA RDX, "MAPMODE_CLOCK_HR"
14014f469  CALL 0x14033659a               ; memcmp(str, literal, len)
14014f46e  TEST EAX,EAX ; JNZ 0x14014f960 ; mismatch -> next compare
```

The function is a chain of **length check + `memcmp` (`0x14033659a`) + branch body**. Each
body ends in `JMP 0x14015743d` (the epilogue). 71 jumps reach that epilogue; the last
branch body (`FUEL TANKS`, compare at `0x1401573bd`) falls into it. **No generic drawing
exists after the chain** — an unknown identifier runs all ~70 compares and returns.

Census of the 6642-instruction body [code]: 725 calls, 637 jumps, 30 `memcmp`, 4
`String_CompareLengthAndContent`, 21 `Font_SetupByName`, 19 `Text_DrawWrappedFormat`,
14 `Text_DrawSingleLineFormat`, 12 `Text_DrawRotatedLabel`, 36 `ScaleVector`,
23 `AddVectors`, 12 `Math_Vec2Divide`, 11 `Math_OscillateSin`, 7 `Gfx_DrawCircleClipped`,
8 `Gfx_DrawWorldLine`, 11 `Get_Profile?`, 6 `Map_RegisterObjectRect`, 1
`Gui_FindElements`, 1 `FindGuiElement`, 1 `renderGuiFlashes?` (`0x140156c92`),
3 `Gui_ApplyLensDistortion` (`0x1401503f0`, `0x1401507ad`, `0x1401507c8`).

### 3.2 Identifiers with a branch

Addresses are the `LEA` of the literal; the compare follows one instruction later.

| identifier | literal at | branch starts around | what the branch does (read) |
|---|---|---|---|
| `MAPMODE_CLOCK_HR` | `0x140365b70` | `0x14014f462` (length 16) | draws the clock; `flash_large` at `0x14014f725` |
| `ALERT_HINT1/2/3` | `0x140366168` / `0x140366178` / `0x140366188` | `0x14014f734` / `0x14014f7e3` / `0x14014f88e` | alert hint text |
| `SHIPDESC_MODULE` | `0x140366198` | `0x14014f978` (length 15, `CMP R12,0xf`) | ship description block, `flash_large_shadow` |
| `INV_SLOT` | `0x1403639f0` | `0x14014fc83` | inventory slot; reads `+0x98c` at `0x14014fceb` |
| `LOOT_BOX` | `0x140363b18` | `0x1401503a6` | loot box, `Gui_ApplyLensDistortion` at `0x1401503f0` |
| `LOOT_BUTTON` | `0x140364730` | `0x140150846` | loot button |
| `DESC_MAIN` | `0x1403541a0` | `0x140150ea3` | main description |
| **`MAP_CHART`** | `0x140364dd8` | `0x140150f5e` | chart text; body of the branch ends `JMP epilogue` at `0x140150f73` |
| **`MAP_MAP`** | `0x140364b98` | `0x140150f90` | time-of-day ramp; **writes `body+0x90c = 1.3`** at `0x140151263` |
| **`MAP_SKY`** / **`MAP_SKY2`** / **`MAP_SKY3`** | `0x1403661f8` / `0x140366200` / `0x140366210` | `0x140151287` / `0x1401512ab` / `0x1401512d3` | **the only sprite-colour writes**: `MOVUPS [RAX+0x118],XMM0` at `0x140151253` and `0x14015141a`, sprite loop over `+0x8c0`/`+0x8c8` |
| `MAPMARK_MARK` | `0x140363c40` | `0x140151448` | map mark; `%i km` formatting |
| `MAPMARK_RULER1` / `2` | `0x140363c60` / `0x1403638b0` | `0x14015146d` / `0x1401515ef` | ruler labels, `%2.1f hr ago` |
| `MAPMARK_DEVIDER1` / `2` | `0x140363c70` / `0x1403638c0` | `0x140151496` / `0x140151b60` | divider labels |
| `BRIEFING_CIRCLE` | `0x140353c08` | `0x140152175` | briefing ring |
| `MISSILE_MARK` | `0x140364558` | `0x1401522ae` | missile marker |
| `MAPMODE_MISSILE_SW` | `0x140364d50` | `0x140152450` | missile switch widget; `%i km` |
| `MAPMODE_RADAR_DISPLAY` | `0x140366258` | `0x14015293f` | radar display |
| `MAPMODE_IRST_SCOPE` | `0x140366270` | `0x140152b47` | IRST scope |
| `MAPMODE_IRST_WATERFALL` | `0x140366288` | `0x140152bc7` | IRST waterfall |
| `MAPMODE_ELINT_PNL` | `0x1403662a0` | `0x140152ede` | ELINT panel |
| `MAPMODE_ELINT_LIGHTS` | `0x1403662b8` | `0x140152f85` | ELINT lamps |
| `RADIO_PANEL` | `0x140365fb8` | `0x140152fb3` | radio panel |
| `RADIO_ENIGMA` | `0x140363fd8` | `0x140153544` | enigma readout |
| `DIFFICULTY` | `0x1403662e0` | `0x1401536b4` | difficulty label |
| `TARKHAN_HELP` | `0x140363f48` | `0x140153746` | help block |
| `SUBSYSTEM` | `0x1403662f0` | `0x140153974` | subsystem list |
| `TITLE_FRAME` / `TITLE_COUNTER` / `TITLE_MARK` | `0x140366300` / `0x140366320` / `0x140366340` | `0x140153cb2` / `0x140153d7e` / `0x140154617` | window-frame decorations |
| `CAMERA_FOLLOW` | `0x140366310` | `0x140153d49` | camera-follow indicator |
| `BRIEFING_COUNTER` / `END_BRIEFING_TRAJ` | `0x14035a100` / `0x14035a120` | `0x1401547f9` / `0x140154d57` | briefing counters |
| `BRM_MAIN` / `BRM_RDR` / `BRM_MAIN2` | `0x140366350` / `0x140366360` / `0x140366368` | `0x1401551da` / `0x140155241` / `0x14015536a` | "battle readiness" blocks |
| `AEW`, `V01`, `STG2`, `STG01`, `TRACKED`, `SPD %i`, `MSS %i`, `RNG %i`, `ALT %i` | `0x140366374`…`0x1403663a8` | `0x14015561f`…`0x140156a6b` | radar contact rows |
| `TUTORIAL_CORE_ESC_ALARM` | `0x14035a350` | `0x140156bb8` | tutorial alarm; **`renderGuiFlashes?` at `0x140156c92`** |
| `DETECTION_RANGE` | `0x1403663b8` | `0x140156cde` | detection range circle |
| `FUEL_BUY_MAP` | `0x1403663c8` | `0x140156ddb` | fuel-buy overlay |
| `FUEL STORAGE` / `FUEL TANKS ` | `0x1403663f8` / `0x140366408` | `0x1401571c9` / `0x1401573bd` | fuel readouts |

Names that are **absent** from the switch, and therefore have no P2 content:
`MAPMODE_FLEET`, `MAPMODE_INSTRUMENTS`, `MAPMODE_WIRES`, `MAPMODE_SHADOW`,
`MAPMODE_CARGO_*`, `MAPMODE_RADIO_HANDSET`, `MAPMODE_FUEL_HANDLE`,
`MAPMODE_MISSILE_TYPE_SELECT`, `MAPMODE_RADAR_BEARING`, `SHIPDESC_*` (except the module),
and every identifier a mod invents.

### 3.3 What the branches read and write

Confirmed field traffic inside the switch [code]:

| field | access | site |
|---|---|---|
| sprite colour `+0x118` (16 B) | **write** (both sites in the `MAP_SKY*` branch) | `0x140151253`, `0x14015141a` |
| body z `+0x90c` | **write** `0x3fa66666` = 1.3 (`MAP_MAP`) | `0x140151263` |
| opacity `+0x98c` | read | `0x14014fceb` (`INV_SLOT`) |
| sprite vector | read `+0x8c0` / `+0x8c8` | `0x140151234`/`0x14015123b`, `0x1401513f0`/`0x1401513f7`, `0x1401535bd`/`0x1401535c4` |
| identifier (native string) | read `+0xa40`, len `+0x10`, cap `+0x18` | `0x14014f435`–`0x14014f44c` |
| font name `+0xd88`, font scale `+0xda8`, `+0xca0`, `+0xab8` | read | (2026-12-07 scan, unchanged) |
| shader params | write via `Property_SetFloat` | `0x14014f8xx` region and grid path |

There is **no write of `+0x8f8` and no write of `+0x8d8` anywhere in the function** [code:
offset scan of all 6642 instructions]. The render pass cannot change an element's layer or
its own opacity. It can only change a sprite's RGB (`+0x118`) and, for `MAP_MAP`, the body
z. If a mod element's brightness changes, the write happened outside this function.

### 3.4 Submission from P2

Three submission routes appear in the call census:

| route | call | renderer global |
|---|---|---|
| batch of rotated quads | `Gui_TransformQuadsAndSubmit` `0x1401726e0` → `*(0x1439e8668 + 0x2d8)` | `DAT_1439e8668` (GUI renderer, one more HGE-shaped singleton) |
| single sprite | `Gfx_QuadRenderEx` `0x140172aa0` (2 calls inside the switch) | `newValidHGE` `0x1439e8670` |
| text grid | `TextGrid_DrawCells` `0x14016da50` → `*(0x1439e8228 + 0x2e0)` | `DAT_1439e8228` (grid renderer) |

`Gui_TransformQuadsAndSubmit` copies every 0x58-byte quad, subtracts the batch origin
(`param_1+5`/`+0x2c`), adds the passed offset, writes `angle`, `cos`, `sin`, zeroes two
scalars, and hands the whole array to `+0x2d8`. A zero rotation still writes
`angle=0, cos=1, sin=0` [code], so it cannot leave a stale rotation behind. Quad count is
derived from `(end-begin)/0x58` and is bounds-checked (`0x2e8ba2e8ba2e8ba` guard).

`Gui_FlushDrawList` `0x1402fa100` is a separate deferred list, not the element pass:

```text
1402fa106  EDX=0 ; ECX=0x3b ; CALL Hud_MarkerApplyBucketFade   ; 0x1403161a0
1402fa110  EAX=[0x148014e40] ; --EAX ; loop from last to 0
1402fa130  RAX=[0x14801dd00] ; RCX=[RAX+0x588] ; RBX=[RCX][idx]
1402fa145  TEST byte ptr [RBX+0x58], 0x4     ; JZ next
1402fa151  CALL [vtable+0x30] ; JZ next
1402fa15e  CALL [vtable+0x10]
```

It is a per-frame flush of queued draw entries with a `0x4` flag and two virtual calls; it
does not look at element names, active, stage or opacity.

### 3.5 Text-grid path (P3)

`TextGrid_LayoutProjected` `0x140168410`:

```text
lVar6 = grid pointer (+0xb78); if (lVar6 == 0) return;      ; gate 1
size = [+0x218]; if (!scalable) { if (gui) size /= 0.142857 }
else { if (shakeEnabled) size -= FAST_SHAKE + SLOW_SHAKE;
       size = size / Body_GetInheritedShadow(1.0) * ZOOM_LEVEL }
origin = (+0x95c, +0x960) - size*0.5, floored
colour  = (+0xb80, +0xb84, +0xb88) with alpha = +0x98c
TextGrid_DrawCells(grid, origin.x, origin.y)
Property_SetFloat([0x143a13a20]+0x1c0, 1.0); Property_SetFloat([0x143a13a30]+0x1c0, 1.0)
```

So the text-grid alpha is `+0x98c` (the inherited opacity), the RGB is
`+0xb80/+0xb84/+0xb88` on the element, and `+0x91c` (`gui`), `+0x91d` (`scalable`),
`+0x91e` (`shakeEnabled`) change the *geometry*, not the colour. A grid with a null `+0xb78`
draws nothing — the "button plate visible, plate contents missing" symptom.

`Gui_ClearChildLists` `0x14015cd50` has nothing to do with drawing: it destroys the string
range at `+0xe70..+0xe78`, unlinks the node range `+0xe88..+0xe90` (stride 0x18, via
`Link_UnlinkFromNode` `0x140194d20`), and zeroes `+0xa88` and `+0xe74` on the object at
`+0xed8`. It is a teardown/rebuild helper, and a mod child that lives only in those vectors
disappears when it runs.

---

## 4. `VideoTask_RenderMapScene`: the frame in order

```text
0x14030b8cf   frame stamp taken once (HGE vtable +0x108)
0x14030b980    begin sprite target
0x14030b9c0    P1 loop: active -> filter -> transform -> Hud_DrawSpriteAt / mesh
0x14030bb1f    end sprite target, set render state
0x14030bc4a    high-zoom path (MAP_ZOOM_MODE==1): Map_RenderSkyLayers / Hud_MarkerRenderLayers
0x14030d0e0    stage loop 1: layers 0x3c..0x45, per-layer marker arrays
0x14030d299      per body: shade-abort predicate
0x14030d2e2      Body_UpdateRenderTransform
0x14030d4e5      Hud_MarkerType*Render per marker entry
0x14030d73b      loop-1 exit test (CMP EDI,0x46)
0x14030d9b0    map post-process ps_main (ShaderMapPostProcessing: brightness/contrast/glitch/screen_on)
0x14030d9b5    MAPMODE_FLEET re-drawn, after the map post
0x14030dae4    M11 seam  D3DEngine_FlushAndRestoreDefaultShader(engine, 1)
0x14030db24    screen-shade gate [0x14801fd0b]
0x14030db31    shade pass, mode [0x143a1196c] 1 or 2
0x14030ddcd    bloom/prebloom composite (gate [0x14801fd00] at 0x14030ddec)
0x14030de15    stage loop 2: resumes at the layer where loop 1 aborted, to 0x45
0x14030df2e      Body_UpdateRenderTransform + Hud_MarkerType*Render
0x14030dfde    end of scene
```

Loop 2 exists **because** loop 1 can abort: at `0x14030d299` the loop tests

```text
*(f32*)0x143a11968 != 0.0                       ; animated shade amount
&& shade node [RBP+0x20] != NULL
&& *(u64*)0x143a159b0 != 0                      ; the shade Link node (0x143a159a8 + 8)
&& (*(u32*)(node + 0x28) & 0x4000f) == 0x4000f  ; CODE_GUI
&& node == this body                            ; -> 0x14030dab5, abort loop 1
```

When it aborts, everything from the shade body's layer up to `0x45` is drawn only in loop 2,
i.e. **after** the shade and bloom. This is the mechanism by which one element (the shade
trigger, normally `QUIT_BLACK`) moves a whole band of GUI elements across a post-process.

### 4.1 Can one element be drawn twice in one frame?

Yes, in three independent ways:

1. **Both loops.** If loop 1 does not abort (no shade active), loop 2 is skipped — but if it
   *does* abort, the aborting body itself is not drawn in loop 1, and the elements *below*
   its layer were already drawn in loop 1 and are not revisited. The double-draw risk is for
   a body present in **two layers' arrays** (the marker arrays are per-stage buckets
   computed by `Body_GetInheritedStage`, so a body can be registered twice if it is
   re-registered after its ancestor stage changes).
2. **Two lists.** P1 iterates `0x143a51280`; the stage loops iterate `0x143faa688`. A body
   in both gets its sprite from P1 and its marker from the stage loop — by design.
3. **Two passes of the same list.** `0x14030ba36` (P1) and `0x14030df2e` (loop 2) both call
   the transform, but only the *marker* draw is repeated in loop 2, not `Hud_DrawSpriteAt`.

`Body_UpdateRenderTransform`'s stamp does **not** prevent any of these; it only skips work.
A mod that uses the stamp as a "have I drawn this frame" key therefore mis-detects a reused
stamp — exactly the `hf-ccu` v0.3.34 blink recorded in `strategic-map-gui.md`.

---

## 5. Event-dependent frame changes

> Two [game] observations drive this section: strategic-map GUI lighting changes with
> **take-off, flight, landing and being hit by a missile**, and the change affects
> **vanilla panels too** and is **sharp**, not a ramp. This section asks whether the render
> path itself changes, or only the frame's content.

### 5.1 Candidates, ranked by "can change all GUI uniformly and abruptly"

| rank | mechanism | writes | kind | where in the frame | sharp? | covers vanilla panels | covers M11 content |
|---|---|---|---|---|---|---|---|
| **A** | full-screen `"BLACK"` overlay body, `Gui_CreateBlackOverlay` `0x1401ca120` | `meshColor`, `opacity` `+0x8f8`, `stage` | **overlay polygon**, alpha-blended to black | body/sprite pass (P1), before the stage loop and M11 | **yes** — opacity steps to 1.0 in one frame; then fades over `duration` | **yes** | **no** (M11 is after P1) |
| **B** | screen-shade post-process, `0x14030db31` | six shader scalars | full-frame **post-process** | after stage loop 1 **and** after M11, before bloom and loop 2 | **yes** — a mode/scalar write, no easing of its own | **yes** | **yes** |
| C | per-sprite colour toggle in `Screen_UpdateLevelSeria` | sprite `+0x118` = `0x777777` or `0xffffff` | per-element RGB (~×0.47 / ×1.0) | gameplay tick, before the frame | yes, but per element | only if every element is visited | no |
| D | bloom/prebloom composite `0x14030ddcd` | additive bloom | full-frame post-process | after the shade | follows scene content, not events | yes | yes |
| — | `handleLightShifts?` `0x1401b2320` | HUD-marker light grid | per-marker | marker draw | — | **no** — ruled out for panels | no |
| — | `Body_GetInheritedLightShift` | nothing (reads `+0x8f8` only) | — | — | — | **no global term** | — |

Candidate A is new in this pass and matches the report best. `Gui_CreateBlackOverlay`:

```text
1401ca120  New(0xe70); GUI::GUI_DefaultConstructor(node, 0)
           Level_m_world->vtable[+0x50](node, 0, 0)       ; register as a body
           node->vtable[0xb]("BLACK", 0,0, frameW, frameH, ..., "flash_large_shadow", 1.0)
1401ca1xx  node->stage(+0x8d8)   = zOrder                  ; caller-chosen layer
           node->opacity(+0x8f8) = (fade==0) ? 1.0 : 0.0
           node->logic          = 10000                    ; fade/step logic
           node->logicActive    = 1
           node->logicF1        = delay  ; +0x3d0
           node->logicF2        = duration ; +0x3d4
           node->logicState     = (fade ^ 1) * 2           ; 2 = start opaque
           node->meshRender(+0x8ec) = 1
           node->meshColor (+0x8f0) = colour               ; caller ARGB
           SetLink(&DAT_143a13b00, node); SetLink(&DAT_143a1c230, node)
```

* It is a **normal GUI body**, so it is submitted by the body/sprite pass (P1, `0x14030b9c0`).
  The creation code adds no sprite (no `SetBackground` call), so `+0x8b8` should be null and
  P1 should take the mesh branch at `0x14030bafc` [inferred — the mesh path itself was not
  traced for this body]. Its **alpha is `+0x98c`**, which is `+0x8f8` times the master chain.
  The constructor sets `meshRender = 1` (`+0x8ec`) and `meshColor = colour` (`+0x8f0`) and
  then calls a vtable slot that presumably raises the `+0x8f4` draw flag P1 tests at
  `0x14030baaf`; that last step is **not confirmed**.
* `Gui_BlackoutOverlay_BeginOpaque` `0x140213fc0` (`0x36 B`, plated) get-or-creates the
  singleton `DAT_143a13b08` and forces state 2; `Gui_BlackoutOverlay_BeginClear`
  `0x1402130b0` arms the opposite transition. The state machine rotates `+0x3cc` between
  2 and 3, so the overlay is **sustained while the state lasts**, then fades out over
  `logicF2`.
* Call sites read (`Screen_UpdateLevelSeria`, 35 `Begin*` call sites in total):

  | site | call | colour | delay `XMM0` | duration `XMM2` | z-order |
  |---|---|---|---|---|---|
  | `0x1402b1908`–`0x1402b1915` | `BeginClear` | `0xff000000` | `0.5` (`0x1403527a4`) | `1.0` (`0x1403524d8`) | `0x45` (`R9D`) |
  | `0x1402b1d0e`–`0x1402b1d2e` | `BeginOpaque` | `0xff000000` | `0.5` | `1.0` | `0x45` (stack `[RSP+0x20]`) |

  Every `MOV EDX, 0xff000000` before a `Begin*` call in `Screen_UpdateLevelSeria` is black;
  the only other colours seen while scanning that function's immediates are `0x777777` and
  `0xffffff` in the candidate-C block (§5.4). **So A darkens, it does not brighten.**
* Stage `0x45` is the last stage of the stage loop and the same stage as the cursor and
  `QUIT_BLACK`. Because P1 runs before the stage loop, the overlay *also* sits under
  everything the loop draws; the ordering that matters for a mod is P1 < M11.
* **Transient or sustained?** A is *sustained* while `logicState != 3`: creation sets
  `opacity = 1.0` in a single frame (the sharp step), then the logic fades it over
  `logicF2`. If `duration` is 0, or the caller immediately arms `BeginClear`, the same
  machinery produces a one-frame flash. B is *sustained* for as long as the shade mode and
  scalars stay set — it is a mode, not a timer, so it produces no blink of its own. C is
  whatever HGE `+0x110` returns compared against `[0x1403527b0]` (could be a blink). D
  follows scene content continuously and is not event-locked.

### 5.2 The render path does not change; one full-frame post-process turns on and off

I found no take-off/flight/landing/missile branch inside `VideoTask_RenderMapScene`. The
scene's dispatch flags are read once and do not mention those events:

| global | site | meaning |
|---|---|---|
| `CAMPAIGN_MAP` `0x147fc6fd0` | `0x14030cee9` | campaign map vs. other scene |
| `0x147fc6fd2` | `0x14030cef2` | campaign/strategic pair used for the marker path |
| `MAP_ZOOM_MODE` `0x1403c11cc` | `0x14030b52d`, `0x14030bc22`, `0x14030ceff`, `0x14030d24e`, `0x14030d364` | high-zoom body-list switch |
| `0x147fc6f82` | `0x14030ae76` | scales the projection by `[0x14035279c]` (a size, not a colour) |
| `0x143a11961` | `0x14030e317` | gates the map-sky/profile block, not the panels |
| `0x14801fd00` | `0x14030ddec` | bloom composite on/off |
| **`0x14801fd0b`** | **`0x14030db24`** | **screen-shade pass on/off** |
| **`0x143a1196c`** | **`0x14030db31`** | **screen-shade mode: 1 = simple, 2 = six-scalar shader** |

Two whole-frame passes can change the picture, and the parent reconciliation
([04](04-draw-order-and-symptoms.md)) separates them: the **map post-process** at
`0x14030d9b0` (`ShaderMapPostProcessing`; brightness/contrast/glitch/screen-on, sharp) is
drawn *before* M11, and the **screen-shade post-process** at `0x14030db31` (mode + six
scalars, eased) is drawn after it. The paragraph below describes the shade; the map post is
the one that explains the event-driven brightness change of vanilla panels while an
M11-drawn sprite stays clean. It rewrites the
scene render target after everything from P1, the stage loop and M11 has been submitted, so
every vanilla panel and every mod sprite drawn up to that point is affected together — which
is exactly "vanilla panels change too".

Mechanics [code]:

```text
14030db15  JZ  0x14030dfde            ; no shade body, skip the whole block
14030db1b  CMP EDI,-0x1 ; JZ 0x14030dfde
14030db24  CMP byte ptr [0x14801fd0b], 0
14030db2b  JZ  0x14030ddcd            ; shade disabled -> straight to bloom
14030db31  EAX = [0x143a1196c]        ; mode
14030db37  CMP EAX,2 ; JNZ 0x14030dcb7
    ; mode 2: six scalars into the shader at (engine)+0x200
    ;   0x143a11968, 0x1403c0e58, 0x1403c0e5c,
    ;   0x143a11970, 0x1403c12e8, 0x1403c12ec
    ;   target RT 0x143a139d0 (or 0x143a139c0 in the mode-1 twin)
    ;   final quad draw at 0x14030dc6f / 0x14030dd53  CALL 0x1401725c0
14030dcb7  CMP EAX,1 ; JNZ 0x14030ddcd
    ; mode 1: same structure, screen-size scalars only
14030ddcd  bloom composite begins
```

and the single writer of those globals, `Gui_SetScreenShade` `0x1402566c0`:

```text
1402566cc  MOV [0x143a1196c], ECX          ; mode (1 or 2)
1402566e1  CALL SetLink(0x143a159a8, node) ; the shade node the loop tests via 0x143a159b0
1402566f2  MOVSS [0x143a11970], XMM0       ; scalar 4 from [rsp+0x70]
140256703  MOVSS [0x1403c0e58], XMM6       ; scalar 2 (XMM2 argument)
140256710  MOVSS [0x1403c0e5c], XMM7       ; scalar 3 (XMM3 argument)
14025671d  MOVSS [0x1403c12ec], XMM0        ; scalar 6 from [rsp+0x80]
140256725  MOVSS [0x1403c12e8], XMM1        ; scalar 5 from [rsp+0x78]
```

So a gameplay function can change the *entire map frame's* colour response in one call, with
no ramp: it writes six floats and a mode, and the next `VideoTask_RenderMapScene` applies
them to everything submitted before `0x14030db31`.

`Gui_SetScreenShade` callers that can plausibly fire during map play [code, trigger
conditions **not read**]:

| caller | site | mode |
|---|---|---|
| `Screen_UpdateLevelSeria` `0x1402ac970` (the strategic-level tick) | `0x1402c61f6` | `2` (`ECX=2` at `0x1402c61f1`) |
| `Screen_UpdateLevelSeria` | `0x1402c7205` | `2` (`ECX=2` at `0x1402c7200`) |
| `GUI_ClickFunc` `0x14012f120` | `0x14013444e`, `0x140139d19` | not read |
| unattributed region (inside/next to `Screen_UpdateLevelSeria`' span) | `0x1402b3d60`, `0x1402b6463`, `0x1402b6dc9`, `0x1402ba875`, `0x1402bb34a`, `0x1402bec4c`, `0x1402c118f` | not read |

Two shade calls inside `Screen_UpdateLevelSeria` plus seven in the adjacent unattributed
region are the strongest available signal that an event-driven change can rewrite the whole
frame. The *specific* trigger for each site (take-off vs. missile impact vs. landing) was
**not read**: those bodies are in the oversized functions this study may not decompile.
Treat the attribution to a named event as a `[guess]`; treat "the frame content is rewritten
after the GUI is submitted" as `[code]`.

### 5.3 Draw-order position, and what is inside or outside

| element / pass | before shade? | affected by the shade | notes |
|---|---|---|---|
| `"BLACK"` event overlay (candidate A) | yes — in P1, `0x14030b9c0` | **yes** | full-screen mesh, `meshColor` + alpha `+0x98c`; anything drawn later covers it, including M11 |
| P1 sprites (`Hud_DrawSpriteAt`, mesh) | yes, `0x14030b9c0` | **yes** | all body sprites, vanilla and mod, including a sprite reached through `body+0x8b8` |
| stage loop 1 marker content | yes, `0x14030d0e0` | **yes** | vanilla map widgets |
| mod sprites drawn from a detour on `Body_UpdateRenderTransform` at `0x14030d2e7` | yes, `0x14030d2e2` | **yes** | this is the `hf-ccu` seam |
| **M11 seam** `0x14030dae4` | yes (M11 is *before* the shade) | **yes** | a sprite submitted at M11 is inside the shade and inside the bloom source |
| shade pass `0x14030db31` | — | is the effect | gated only by `0x14801fd0b` and the shade body |
| bloom `0x14030ddcd` | after shade | sees the shaded image | gate `0x14801fd00` |
| stage loop 2 `0x14030de15` | after shade and bloom | **no** | the band from the shade body's layer to `0x45` |
| anything a mod draws from loop 2 / after `0x14030dfde` | after | **no** | outside the frame's post-process |

Practical consequence for the two observed symptoms:

* **Candidate A (the `"BLACK"` overlay) explains both at once.** It is submitted in P1, so
  every vanilla panel sprite drawn in P1 and every panel drawn by the stage loop is under
  it, but a mod sprite drawn from M11 or from the loop-1 transform detour is **over** it.
  When the event arms the overlay, the vanilla panels step to black in one frame while the
  mod's sprites stay at their normal brightness — the exact "mod elements do not match the
  vanilla panels" symptom, now locked to the event.
* **Candidate B (the shade) explains the reverse case.** A mod sprite drawn at M11 or from
  the loop-1 transform detour is **inside** the shade, so it changes with the vanilla panels
  and the mismatch disappears while the shade is on. A sprite drawn from loop 2 is outside
  and keeps its unshaded colour.
* The same pass is what the ESC menu uses (mode 1, `QUIT_BLACK` at stage `0x45`,
  `opacity 0.3`, `meshColor 0xff000000`). The abort test at `0x14030d299` therefore fires
  for both the ESC shade and the event shade; whichever node is linked at `0x143a159a8`
  decides where loop 1 stops.

### 5.4 Candidate C, and what I checked and did *not* find

The one per-element colour writer that is driven by world/clock state is inside
`Screen_UpdateLevelSeria`, in the block `0x1402c5eb6`–`0x1402c5fb4`:

```text
1402c5eb6  R12 = [R13+0x8c8] ; RSI = [R13+0x8c0]      ; a body's sprite vector
1402c5ed0  loop over sprites:
              target = (g147fc735c, g147fc7360)       ; +0x147fc735c / +0x147fc7360
              CALL 0x140018910 / 0x140018a90          ; lerp three floats
              sprite->position(+0x58, +0x5c) = target
1402c5f16  CALL [HGE vtable + 0x110]                  ; one float in XMM0
1402c5f2e  EDX = 0x00777777 ; EBX = 0x00ffffff
1402c5f45  COMISS XMM0, XMM12        ; XMM12 = [0x1403527b0]
1402c5f49  CMOVA  EDX, EBX           ; above threshold -> white, else grey
1402c5f51  CALL 0x140016fe0          ; pack ARGB
1402c5fa8  MOVUPS [secondSprite + 0x118], XMM3
```

This is a **sharp ×2 RGB step** (`0x777777` ≈ 0.47 vs `0xffffff` = 1.0) written to
`sprite+0x118` of the **second sprite** of one body's vector, selected by a value returned
from HGE vtable `+0x110` (the slot family that also returns the frame stamp at `+0x108`).
It is per-element, not GUI-wide, so it cannot explain the panel-wide change on its own; it
is recorded here because it is the only event/clock-shaped sprite-colour write found outside
`Gui_RenderElementPass`. Whether it is a blink or a state colour depends on what `+0x110`
returns and on `[0x1403527b0]` — **not read**.

Other results:

* No take-off / flight / landing / missile-hit branch, no alternate renderer, no early-out,
  and no changed body list inside `VideoTask_RenderMapScene` beyond the zoom/campaign/flag
  switches listed in §5.2 [code: full global-reference scan of the function].
* No event writes `+0x8d8`, `+0x91c`, `+0x91d` or `+0x91e` in the render path; the only
  event-shaped changes are the shade globals and the shade node link [code].
* `0x14801fd0b` has **read-only** xrefs (`0x1403045d7`, `0x14030874e`, `0x14030db24`,
  `0x14031052b`, `0x140312cf2`, `0x140317b77`). Its writer was not found as a direct
  reference; it is plausibly set in bulk with the surrounding graphics state. **Not read.**
* The six mode-2 scalars' semantics (which one is brightness, tint, blur or alpha) were
  **not read**; only their storage and their consumer are confirmed.
* Whether take-off itself calls `Gui_SetScreenShade` — unconfirmed. The strongest fact is
  that `Screen_UpdateLevelSeria`, the strategic-level tick, sets mode 2 in two places.

---

## 6. Confirmed / uncertain

Confirmed [code]:

1. `Gui_DrawElement` is a 16-byte thunk to `Gui_RenderElementPass`; the vtable slot is
   `+0x350` and returns `true` unconditionally.
2. `Gui_RenderElementPass` first requires `(node->code & 0x4000f) == 0x4000f`
   (`0x14014f421`–`0x14014f42f`) and then dispatches on the identifier string with
   length + `memcmp` at `0x14033659a`; unknown identifiers fall through to the epilogue
   `0x14015743d` without drawing.
3. The only sprite-colour writes in that function are `0x140151253` and `0x14015141a`
   (`MAP_SKY*`), and the only `+0x90c` write is `0x140151263` (`MAP_MAP`, 1.3).
4. The function never writes `+0x8f8` or `+0x8d8`.
5. Active means `*(int*)(+0x48) >= 2` (`0x140005e60`), reachable as vtable `+0x78`
   (`Gui_IsElementActive` `0x14012db60`).
6. `Body_UpdateRenderTransform` skips all work when `+0x958` equals the frame stamp, and
   `+0x98c` is the opacity product of the master chain (`Body_GetInheritedLightShift`
   `0x140033ac0`, which reads no global).
7. `Body_GetInheritedStage` `0x140033b00` *adds* `+0x8d8` along the master chain; stage is
   inherited, not local. It is used by `GuiMapMap_RegisterHudMarkers` (`0x14015df56`) and
   `GuiMapSky_RegisterHudMarkers` (`0x14015ea25`).
8. The stage loop's filter vector (`[RBP+0xc8]`) is a whitelist: absent body → no transform,
   no draw (`0x14030d1d3`, `0x14030d220`, `0x14030d5bd`).
9. Loop 1 aborts at `0x14030d299` on the shade body and loop 2 (`0x14030de15`) resumes at
   that layer; the shade pass is `0x14030db31`, gated by `0x14801fd0b` and mode
   `0x143a1196c`, and `Gui_SetScreenShade` `0x1402566c0` is its only writer.
10. Order is: P1 sprites → stage loop 1 → M11 → shade → bloom → stage loop 2.
11. The event-wide darkening is a full-screen `"BLACK"` GUI body (`Gui_CreateBlackOverlay`
    `0x1401ca120`): stage from the caller (`0x45` at the two sites read), `opacity` set to
    `1.0` in one frame, `meshRender = 1`, `meshColor = colour`, `logic = 10000` with
    `delay`/`duration` fields, armed through `Gui_BlackoutOverlay_BeginClear`
    `0x1402130b0` / `_BeginOpaque` `0x140213fc0` from `Screen_UpdateLevelSeria`
    (`0x1402b1915`, `0x1402b1d2e`, … 35 sites). It is submitted by P1, i.e. **before M11**.

Uncertain / not read:

* `body+0x8f4`'s name (the draw-own-geometry flag at `0x14030baaf`). The doc's `+0x8ec`
  "meshRender" is a different byte; do not conflate them.
* `Slider_DrawTextGrids` `0x140168c00` was not decompiled (0x55f B); its gates are assumed to
  mirror `TextGrid_LayoutProjected` on the strength of the shared `+0xb78`/`+0x98c` fields.
* Which vector is passed as the loop-1 filter and who fills it — not read. The test itself
  is confirmed; the producer is not.
* The six mode-2 shade scalars' meaning, and the exact event that triggers each
  `Gui_SetScreenShade` call site.
* What HGE vtable `+0x110` returns (`0x1402c5f28`, `0x1402c5f83`) and the value of
  `[0x1403527b0]`, i.e. whether candidate C is a blink or a state colour.
* The `logic = 10000` updater for the `"BLACK"` overlay — its per-frame `+0x8f8` curve was
  not read; only the creation-time step (`1.0`) and the `delay`/`duration` fields are
  confirmed.
* Whether `DAT_1439e8668` (quads), `DAT_1439e8228` (grids), `HGE` `0x143a119e0` and
  `newValidHGE` `0x1439e8670` hold the same object.

---

## 7. Rename and improvement suggestions

Recorded only; nothing was applied.

| address | current | suggestion | evidence |
|---|---|---|---|
| `0x14014f370` | `Gui_RenderElementPass` | `Gui_DrawElementContentById` | it is a per-identifier content switch reached from the element draw slot; the current name suggests a generic renderer |
| `0x140005e60` | `Node_IsStateActive` | `Node_IsDrawVisible` | the test is `state >= 2`, i.e. "is this node in a drawn state", not generic activity |
| `0x14030ba3e` region | none | `Body_DrawPrimarySpriteOrMesh` | one sprite (`+0x8b8`) plus one mesh virtual (`+0x248`) per body |
| `0x14801fd0b` | `DAT_14801fd0b` | `g_bScreenShadeEnabled` | read by all four scene renderers as the shade pass gate |
| `0x143a1196c` | `DAT_143a1196c` | `g_nScreenShadeMode` | written by `Gui_SetScreenShade`, tested as 1/2 at `0x14030db31` |
| `0x143a159a8` | `DAT_143a159a8` | `g_ScreenShadeLink` | `Gui_SetScreenShade` links the trigger body; the loop tests `+8` at `0x14030d2af` |
| `0x1439e8668` | `DAT_1439e8668` | `g_pGuiQuadRenderer` | receives the `Gui_TransformQuadsAndSubmit` batch at `+0x2d8` |
| `0x1439e8228` | `DAT_1439e8228` | `g_pTextGridRenderer` | receives every cell quad at `+0x2e0` |
| `0x143a13b08` | `DAT_143a13b08` | `g_pBlackOverlay` | the get-or-create singleton of `Gui_BlackoutOverlay_Begin*` |
| `0x143a13b00` | `DAT_143a13b00` | `g_BlackOverlayList` | `Gui_CreateBlackOverlay` links the overlay here |

## 8. Remaining questions

1. Who fills the loop-1 filter vector (`[RBP+0xc8]`) and why is it sometimes null? That
   determines whether a body is skipped before its transform.
2. The exact producer of the two 24-byte entry arrays: is a body inserted once per stage
   bucket, or can it appear in several? That decides the double-draw case in §4.1.
3. The trigger conditions of the `Gui_SetScreenShade` call sites and of the 35
   `Gui_BlackoutOverlay_Begin*` sites — the missing link between a named event
   (take-off / missile hit / landing) and the frame-wide change.
4. The semantics of the six mode-2 scalars.
5. `Slider_DrawTextGrids`' own gates (only `TextGrid_LayoutProjected` was read).
6. Whether any event passes a non-black colour to `Gui_CreateBlackOverlay` through a
   register computed earlier than the immediate scan could see (all immediates read were
   `0xff000000`).
