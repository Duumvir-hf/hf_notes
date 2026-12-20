# `Gui_RenderElementPass` semantics B: rows 16–30, globals, cleanup (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, project `HighfleetServer`, image base
`0x140000000`. Study date 2026-12-09, agent E3. Read-only: no rename, comment, tag,
`create_function`, `save_program` or transaction was issued; `switch_program` was never
called.

Scope: verify the maintainer's branch-table rows 16–30 (`MAPMODE_IRST_SCOPE` …
`FUEL_BUY_MAP`), the globals/static table, the `END_BRIEFING_TRAJ` static set, and the
Ghidra cleanup checklist; then rewrite the maintainer's document as
[`05-gui-render-element-pass.md`](05-gui-render-element-pass.md).

Status: **rows 16–30 verified against 1.163; the `END_BRIEFING_TRAJ` physics step itself is
not read line by line** (entry, statics, constants and call set are).

## What was read

| address / range | item | method | result |
|---|---|---|---|
| `0x14014f370`–`0x1401574a4` | `Gui_RenderElementPass` (6642 instr, 922 basic blocks, cyclomatic 533) | chained `disassemble_bytes` windows + filtered instruction scans | 34 identifier comparisons, 69 jumps to `0x14015743d`, 1 to `0x1401574a4` |
| `0x140152b57`–`0x140152bae` | `MAPMODE_IRST_SCOPE` body | full window | sprite[1] opacity toggle + `adjustPitchForShip?` |
| `0x140152bdb`–`0x140152ec5` | `MAPMODE_IRST_WATERFALL` body | full window | waterfall quad + red degree ticks |
| `0x140152eee`–`0x140152f6c` | `MAPMODE_ELINT_PNL` body | full window | two sprite opacity writes |
| `0x140152f99`–`0x14015352c` | `MAPMODE_ELINT_LIGHTS` body | filtered window (297 instr) | list, merge sort, 12 sectors, 3 quads, SFX |
| `0x140153558`–`0x140153648` | `RADIO_ENIGMA` body | full window | sprite angle lerp |
| `0x140153674`–`0x14015372e` | `EDC_TEST_DIF` body | full window | `"DIFFICULTY <N>"` |
| `0x14015375a`–`0x14015395b` | `TARKHAN_HELP` body | full window | 3-vertex pointer |
| `0x140153988`–`0x140153c99` | `SUBSYSTEM` body | full window | kill / move / 5 strings |
| `0x140153cc6`–`0x140153d65` | `TITLE_FRAME` body | full window | `CAMERA_FOLLOW` |
| `0x140153d92`–`0x1401545fa` | `TITLE_COUNTER` body | full window | `RF# 84344 DD:HH:MM:SS` |
| `0x14015462b`–`0x1401547f9` | `TITLE_MARK` body | full window | line to nearest mark, timer |
| `0x140154810`–`0x140154d57` | `BRIEFING_COUNTER` body | filtered + tail window | same clock + random glitch bump |
| `0x140154d6e`–`0x140156bb8` | `END_BRIEFING_TRAJ` body (0x1e4a B) | filtered scan: TLS calls, statics, constants, callees, reset/separate blocks | **entry, statics, constants, call set verified; physics not read** |
| `0x140156bcf`–`0x140156ddb` | `TUTORIAL_CORE_ESC_ALARM` body | full window | flash + detection circle |
| `0x140156df2`–`0x14015743d` | `FUEL_BUY_MAP` body | filtered window (304 instr) | city mini-map + fuel text |
| `0x140004a70` | `stringCompLengthAndContent` | signature | the second dispatch primitive (4 sites) |
| `0x14012e7e0`, `0x140360ed8` | thunk + GUI vtable | from `00-element-render-pass.md`, re-cited | not re-read here |
| `Body`, `GUI`, `Escadra` structs | field names | `get_struct_layout` | offsets confirmed |
| `0x1403c0d58`, `0x1439e8050/58/60/68`, `0x143a15a10`, `0x1403bd694` … | globals | `audit_global` + `get_xrefs_to` | names/uses confirmed |

## Dispatch shape (what the rewrite needs from E1's topic)

The chain is **length + compare + body**, and the compare has **two primitives**:

* `memcmp` `0x14033659a` — 30 sites, for identifiers whose length ≥ 7 (or whose comparison
  MSVC did not inline).
* `stringCompLengthAndContent` `0x140004a70` (`bool(string_record*, char*)`, body
  `0x140004a70`–`0x140004ab8`) — 4 sites, for the last four identifiers
  (`BRIEFING_COUNTER`, `END_BRIEFING_TRAJ`, `TUTORIAL_CORE_ESC_ALARM`, `FUEL_BUY_MAP`).

Counted from the live body: **34 comparisons, 34 branch bodies**, and the body of each
branch starts immediately after its conditional jump (the chain is linear; every body ends
in a jump to the epilogue). 69 jumps target `0x14015743d` and one targets the null-argument
epilogue `0x1401574a4`; those are **early-outs inside bodies**, not one per branch, so they
are not a branch count.

Reconciliation of the numbers in circulation:

| claim | what it actually counts |
|---|---|
| "30-branch if/else chain" (input doc §1) | the 30 **table rows**; four of those rows group several identifiers (`MAP_SKY`/`2`/`3`, `MAPMARK_MARK`/`RULER1`/`DEVIDER1`), so 30 rows = 34 identifiers |
| "~70 branches" (2026-12-09 note, blackboard) | 69 jumps to `0x14015743d` + 1 to `0x1401574a4` = 70 epilogue references |
| "identifiers with a branch" (00 note §3.2) | 34 real branches **plus** ~19 `FindGuiElement`/`Map_RegisterNamedRect` string lookups that live *inside* bodies |

The lookups that look like branches but are not: `ALERT_HINT1/2/3`
(`0x14014f734`, `0x14014f7e3`, `0x14014f88e`, inside `MAPMODE_CLOCK_HR`);
`MAPMODE_MISSILE_SW` (`0x140152450`, inside `MISSILE_MARK`); `RADIO_PANEL`
(`0x140152fb3`, inside `MAPMODE_ELINT_LIGHTS`); `CAMERA_FOLLOW` (`0x140153d49`, inside
`TITLE_FRAME`); `DIFFICULTY ` (`0x1401536b4`, inside `EDC_TEST_DIF`); `TITLE_MARK`
(`0x140154647`, inside `TITLE_MARK` itself, a self-lookup); `DETECTION_RANGE`
(`0x140156cde`, inside `TUTORIAL_CORE_ESC_ALARM`); `FUEL STORAGE` (`0x1401571c9`) and
`FUEL TANKS ` (`0x1401573bd`), both inside `FUEL_BUY_MAP`; and the whole battle-readiness /
radar-readout group `BRM_MAIN` (`0x1401551da`), `BRM_RDR` (`0x140155241`), `BRM_MAIN2`
(`0x14015536a`), `AEW` (`0x14015561f`), `V01` (`0x140155e8c`), `STG2` (`0x140155e93`),
`STG01` (`0x1401568f0`), `TRACKED` (`0x140156946`), `SPD %i`/`MSS %i`/`RNG %i`/`ALT %i`
(`0x140155f01`–`0x140156a64`), all inside `END_BRIEFING_TRAJ`.

Two epilogue entry points exist and both are used: `0x140157438` destroys one temporary
`EscadraName` at `[RBP+0xec0]` and falls into `0x14015743d` (stack-cookie check, then
restore). `EDC_TEST_DIF` (`0x140153729`) and `FUEL_BUY_MAP` (`0x140157438`) take the first
entry.

### Effect of the maintainer's `Body *` → `GUI *` retype

The retype was applied to the live program on 2026-12-09, after this study started. Checked:

* `get_function_signature 0x14014f370` still reports `param_count: 1`, return type
  `undefined`, `__fastcall`, 6642 instructions, 922 basic blocks, 690 calls, 133 string
  references. The prototype text does not expose the parameter type, and
  `get_function_variables` was not attempted (the parent reports it times out).
* `get_struct_layout GUI` gives size 3696 with `Body base` at `+0` (Body size 2624 =
  `0xa40`), so the old `param_1[1].fieldN_0xNNN` forms are `GUI + 0xa40 + 0xNNN`. Semantic
  addresses did not move.
* Rows 16–30 were all re-anchored from disassembly, so none of their evidence depends on the
  decompiler's array indexing. The two old-indexing claims in my rows that needed
  translation were `field11_0x180` → `this+0xbc0` (`SUBSYSTEM`) and `field46_0x25a + 0xe` →
  `this+0xca8` (`GUI::text`, `TITLE_COUNTER`).
* What could not be re-checked: the *displayed* variable names after the retype. The plate
  comment already said "Parameters: this - GUI element" before the retype, so the retype
  brings Ghidra in line with the plate rather than changing any conclusion.

## Rows 16–30, verified

`len` = the identifier length compared; `cmp` = the `LEA` of the literal / the `memcmp` or
`sclc` call; `body` = first instruction after the conditional jump.

| # | identifier | len | cmp site | body | verified behaviour |
|---|---|---|---|---|---|
| 16 | `MAPMODE_IRST_SCOPE` | 0x12 | `0x140152b47` / `0x140152b4e` | `0x140152b57`–`0x140152bae` | `sprite[1]->opacity(+0x128) = (PLAYER_ESCADRA?->teleIrst(+0x4dc) == 0.0) ? 1.0 : 0.0`, only when the master node (`this+0x88`) is non-null; then always `adjustPitchForShip?()` `0x140247f90` |
| 17 | `MAPMODE_IRST_WATERFALL` | 0x16 | `0x140152bc7` / `0x140152bce` | `0x140152bdb`–`0x140152ec5` | waterfall quad from `ShipCard_InitTextOverlays(0)` at `(x−90, y−50)`, scale `0.703125 × 0.625`; red (`0xffff0000`) degree ticks/labels every 10° over a 180° span, joined by `Gfx_DrawWorldLine` |
| 18 | `MAPMODE_ELINT_PNL` | 0x11 | `0x140152ede` / `0x140152ee5` | `0x140152eee`–`0x140152f6c` | `sprite[1]->+0x128 = (teleElint(+0x4d8)==0)`; `sprite[2]->+0x128 = (teleJammer(+0x4e0)==0)` |
| 19 | `MAPMODE_ELINT_LIGHTS` | 0x14 | `0x140152f85` / `0x140152f8c` | `0x140152f99`–`0x14015352c` | gates on `escadra != 0`, `[0x143a15a10]==0`, `FindGuiElement("RADIO_PANEL")==0`, `teleElint != 0`; builds a 24-byte list, `Fleet_ElintGrade` + `List_MergeSortByTargetF8`, bins bearings into 12 sectors of π/6, draws 12 oscillating lights, ≤5 strength bars, 2 danger quads, and plays `alarm_small_07` on a rising edge |
| 20 | `RADIO_ENIGMA` | 0x9 | `0x140153544` / `0x14015354b` | `0x140153558`–`0x140153648` | target angle `= (2π / notePanelCount) * (float)guiI1(+0xc00)`; each `sprite->+0x60` angle moves toward it by `0.2 * frac(delta/2π)` per frame |
| 21 | `EDC_TEST_DIF` | 0xb | `0x140153660` / `0x140153667` | `0x140153674`–`0x14015372e` | `"DIFFICULTY " + int(element->value(+0xa80))` in `dinpro_30_black`, colour `0xff656857`, one centred line at `(x, y−20)` |
| 22 | `TARKHAN_HELP` | 0xd | `0x140153746` / `0x14015374d` | `0x14015375a`–`0x14015395b` | 3-vertex pointer from the element to `(logicF4 +0x3dc, +0x3e0)`; submitted through `HGE(0x143a119e0)->vtable[+0x2d0]` = `RenderQuadBlend110` → `Gfx_SubmitTriangle` |
| 23 | `SUBSYSTEM` | 0x9 | `0x140153974` / `0x14015397b` | `0x140153988`–`0x140153c99` | tracked part at `this+0xbc0`; if null/dead → `Thunk_BodyKill(this)` (`vtable+0x48`); else moves itself via `setXposYpos`, registers a map rect, draws a callout line and up to 5 text lines in `vcr_14` (`0xffffde00` when selected) |
| 24 | `TITLE_FRAME` | 0xb | `0x140153cb2` / `0x140153cb9` | `0x140153cc6`–`0x140153d65` | if byte `0x143a1193c != 0`: `"CAMERA_FOLLOW"` in `vcr_14` at `(W/2−275, H/2−275−20)` = top-left of the centred 550×550 box |
| 25 | `TITLE_COUNTER` | 0xd | `0x140153d7e` / `0x140153d85` | `0x140153d92`–`0x1401545fa` | `this->+0xc0c += 0.02`; formats `"RF# 84344 DD:HH:MM:SS"` (clamped 0–99 per field) into `GUI::text(+0xca8)`; `safeSetBodyPosition(this, 0.0, 225.0)` |
| 26 | `TITLE_MARK` | 0xa | `0x140154617` / `0x14015461e` | `0x14015462b`–`0x1401547f9` | `Gui_FindElements("TITLE_MARK")`; while timer `+0xc0c > 0`, line to the first other mark within 200.0 units, `timer −= 0.02`; at 0 → `−1.0` (cooldown), then `+0.02` per frame until 0 → `0.5` |
| 27 | `BRIEFING_COUNTER` | 0x10 | `0x14035a100` / `0x140154803` (`sclc`) | `0x140154810`–`0x140154d57` | same `+0xc0c` clock and `"RF# 84344 DD:HH:MM:SS"` into `+0xca8`; then a ~2 %/frame chance (`HGE_RandFloat > 0.98`) to raise `MAP_POST_GLITCH_POWER 0x1403c0e60` to a new random value if it is not already higher |
| 28 | `END_BRIEFING_TRAJ` | 0x11 | `0x14035a120` / `0x140154d61` (`sclc`) | `0x140154d6e`–`0x140156bb8` | two-stage ballistic sim + telemetry; resets on `guiI1(+0xc00) != 0`; 14 TLS-guarded statics; **physics not read** |
| 29 | `TUTORIAL_CORE_ESC_ALARM` | 0x17 | `0x14035a350` / `0x140156bc2` (`sclc`) | `0x140156bcf`–`0x140156ddb` | if `logicF1(+0x3d0) != 0`: oscillating `renderGuiFlashes?` flash (`0xffa8fc00`); if `escadra != 0`: detection circle radius `escadra+0x174` colour `0xffffde00` at 50 % alpha; at `ZOOM_LEVEL==2` also the localised `DETECTION_RANGE` label in `vcr_21` |
| 30 | `FUEL_BUY_MAP` | 0xd | `0x1403663c8` / `0x140156de5` (`sclc`) | `0x140156df2`–`0x14015743d` | needs `escadra` and `CURRENT_LOCATION`; city mini-map within 2240.0, route lines, `FUEL STORAGE` tag for type-4 cities, player cross, fuel-range circle, `"FUEL TANKS <N>%"` |

### Per-row detail (addresses beyond the table)

**16 `MAPMODE_IRST_SCOPE`** [code]

```text
140152b57  RAX = [0x143a13eb0]        ; PLAYER_ESCADRA?
140152b61  JZ  epilogue
140152b67  RCX = [R15+0x88]           ; master node
140152b71  JZ  0x140152ba4            ; still calls adjustPitchForShip?
140152b73  XMM1 = [RAX+0x4dc]         ; Escadra.teleIrst (offset 1244 = 0x4dc)
140152b85  ESI = 1                    ; only when teleIrst == 0.0
140152b8e  XMM0 = float(ESI)          ; ESI is 0 from the prologue (0x14014f412-15)
140152b91  RAX = [RCX+0x8c0]          ; element sprite vector
140152b98  RCX = [RAX+0x8]            ; sprite[1]
140152b9c  [RCX+0x128] = XMM0         ; Sprite.opacity
140152ba4  CALL 0x140247f90           ; adjustPitchForShip?
```

The doc's "mutates master node float at `+0x128`" is wrong in two ways: the master node is
only a **gate**, and the write lands on the element's **sprite[1] `opacity`**. There is no
`+0x128` field on any node here (`Body+0x128` is `positionX`).

**17 `MAPMODE_IRST_WATERFALL`** [code] — gate `escadra != 0`; `x = this+0x95c − 90.0`
(`0x1403565a4` = 90), `y = this+0x960 − 40.0 − 10.0`; the quad comes from
`ShipCard_InitTextOverlays(0)` (`0x1400f3700`) and is drawn with `Gfx_QuadRenderEx`
`0x140172aa0` at `0x140152c54`, scales `0.703125` (`0x140366454`) / `0.625`
(`0x1403546ec`). Heading `= escadra+0x454 * 57.29578 − 23.04`, then
`dividePositive(·, 360, 1)` + `ceilf`. Font `flash_large_shadow` (`0x140353628`), format
`"%i"` (`0x14035bf28`), tick loop `0x140152d30`–`0x140152e63`, span constant `180.0`
(`0x1403565b4`), last segment `0x140152ebb`. Colours: `0xffff0000` (`EDI`).

**18 `MAPMODE_ELINT_PNL`** [code] — the "1" is not a literal: `LEA ESI,[R12−0x10]` where
`R12` is the identifier length (0x11), i.e. `len−16 = 1`. That is the same
identifier-length reuse that produces `LEA R8D,[R12−0x17]` in `MAPMODE_IRST_WATERFALL`.
Field names verified from the `Escadra` struct: `0x4d8 = teleElint`, `0x4dc = teleIrst`,
`0x4e0 = teleJammer`, `0x4d0 = teleRadar`.

**19 `MAPMODE_ELINT_LIGHTS`** [code] — the doc's summary is right in substance; verified
specifics: the grade table is a 13-int array at `[RBP+0xf90]` indexed by
`round(bearing / (π/6))` with wrap-around (`−π/6` at `0x1403527a8`, `12` at
`0x140354814`), so **12 sectors**; the light table is `0x14800ec10` and the loop bound is
`R13D = 0xc` (`0x14015322b`); bars use `0x14800ec08` and stop at 5 (`0x140352810`); danger
quads are `0x14800ec78` and `0x14800ec70`; `alarm_small_07` is the literal at
`0x1403662d0`; the edge latch is `byte 0x1439e8068` (read `0x140153472`, written
`0x1401534e4`); `Level_m_world` (`0x147fc6f88`) is passed as the sound owner; gates include
`byte 0x147fc6fca == 0` and a `[RBP−0x78] == 5` test before the sound. Cleanup is a `free`
(`0x1403340d0`) loop over the 24-byte list.

**20 `RADIO_ENIGMA`** [code] — `Localization_FindNoteMiniPanelEntry()` (`0x1402164e0`)
returns a container; `count = (end−begin)/0x18` (magic `0x5555555555555556`); target
`= (2π/count) * (float)GUI::guiI1(+0xc00)`. Per sprite (`+0x8c0` vector) it adjusts
`Sprite+0x60` by `dividePositive(target − angle, 2π, 0) * (0.02 * 10.0)`, i.e. an eased
rotation of at most `0.2 rad` per frame. The doc's `param_1[1].meta` is wrong: `meta` is
`Body+0x1c0`, and no such access exists in this body.

**21 `EDC_TEST_DIF`** [code] — font `dinpro_30_black` (`0x14035c7c0`), `R9D =
0xff656857`, `R8D = 0`. The number comes from the element's own virtual **vtable `+0x2f8`**
(`0x1403611d0` → `Gui_GetNormValue` `0x14015f8d0`, which is `MOVSS XMM0,[RCX+0xa80]` =
`GUI::value`), truncated by `CVTTSS2SI`, formatted by `Text_RightPadInteger`, prefixed by
`"DIFFICULTY "` (`0x1403662e0`) through `String_ConstructFromCStr`, and drawn with
`Text_DrawSingleLineFormat` at `(this+0x95c, this+0x960 − 20.0)`, `R9D = 2` (centre).
The temp string is destroyed at `0x140157438`.

**22 `TARKHAN_HELP`** [code] — `width = [this+0x218] * 0.5`; base half-size
`clamp(width/10, min 2.0)` (`0x1403527e8` = 2). Target `(this+0x3dc, this+0x3e0)`;
`this+0x3dc` is `Body::logicF4`. Tip = `screenPos + normalize(target−screenPos)*width`;
tail = `target − normalize*50.0` (`0x140352824`). Three vertices + colour go into a
descriptor built by `GuiElement_Constructor` `0x14012b4f0` at `[RBP+0x580]` (count 3 at
`[RBP+0x690]`), submitted as `MOV RCX,[0x143a119e0]; CALL [RAX+0x2d0]`. Slot `+0x2d0` of
the HGE vtable (`0x1403672f0` + `0x2d0` = `0x1403675c0`) is **`RenderQuadBlend110`
`0x14016cd00`**, which is `ADD RCX,8; JMP 0x140085f80` = `Gfx_SubmitTriangle`. So
"`Gfx_RenderTriple`" in the input doc is the wrong callee name.

**23 `SUBSYSTEM`** [code] — `RBX = [this+0xbc0]`; dead when `RBX == 0` or
`[RBX+0xb8] == 0`, in which case `MOV RAX,[R15]; CALL [RAX+0x48]` =
**`Thunk_BodyKill` `0x140049ea0`** (not "vtable [1].field1_0x8"). Live path: `[RBX+0x210]`
(double) copied to a local, `CALL [RBX->vtable+0xe8]` fills a `Vec2`, `setXposYpos(this,
&v)` (`0x1400520b0`), selection colour from `[0x1403eef78]` (`DAT_1403eef78 != 0 &&
[singleton+0xbc0] == RBX` → `0xffffde00`, else `0xffffffff`), `Body_ProjectPointToScreen`,
`Map_RegisterObjectRect(this+0xdc8, &rect, this+0xdf8, …)`, `Vec2_FloorIfGridEnabled`,
`Gfx_DrawLineClippedToRect`, `[this+0xdf8] = 0`, `Font_SetupByName("vcr_14")`. Then five
independent guards draw wrapped lines: `guiS1` (`+0xc10`, len `+0xc20`), `guiS2` (`+0xc30`,
len `+0xc40`), `logicS1` (`+0x3f8`, len `+0x408`), `+0x418` (len `+0x428`), `+0x438` (len
`+0x448`).

**24 `TITLE_FRAME`** [code] — `TEST EAX,EAX / JNZ next` is the compare tail; body starts
`0x140153cc6` with `Font_SetupByName("vcr_14", 1.0, align = len−9 = 2, 0xffffffff)`. The
only gate is `byte 0x143a1193c != 0` (`0x140153ce5`). `[0x14036651c]` is `275.0`, so
`(W/2−275, H/2−275−20)` is the top-left of a 550×550 box centred on the frame. Label
literal `CAMERA_FOLLOW` `0x140366310`; call `Text_DrawRotatedLabel` `0x14016eb40`.

**25 `TITLE_COUNTER`** [code] — the timer is `this+0xc0c`, not `param_1[1].material+4`
(`material` is `Body+0x1c8`). `+0xc00..+0xc0f` are `GUI::guiI1/I2/I3` plus one unnamed
float at `+0xc0c` that is shared as a timer with `TITLE_MARK` and `BRIEFING_COUNTER`.
Decomposition constants: `/86400` (`0x14035b940`), `days*24*3600` (`0x140354824` = 24,
`0x1403605f8` = 3600), `/60` (`0x14035483c`). Prefix `"RF# 84344 "` (`0x140366330`) is
written with `CopyString` `0x1400056e0` (length 0xa); each field is clamped to 0–99 by
`ClampInt` `0x14001c790`, formatted by `Text_RightPadInteger` `0x1402692d0`, zero-padded
through `String_ConcatCStrIntoResult(&tmp,"0")` when below 10, and joined with `":"`
(`0x140355bc0`) by `rightPadEscadraWithParam` `0x14001c250`. The `BTS/BTR EBX,bit` +
`[RSP+0x70]` bookkeeping is the MSVC "which temporary strings are still alive" mask; the
temps are released with `String_Tidy` `0x140006d70` and the one heap case goes through
`free` `0x1403340d0` (the `CALL [0x1403517c0]; INT3` pair is
`_invalid_parameter_noinfo_noreturn`). Ends `safeSetBodyPosition(this, 0.0, 225.0)`
(`0x1403605d8` = 225).

**26 `TITLE_MARK`** [code] — `Gui_FindElements(RCX="TITLE_MARK", RDX=&vec, R8D=0)`
(`0x1401a9210`). Timer `this+0xc0c`. While positive: for each other element, skip null and
self, `Vec2_Length(this+0x95c − other+0x95c) < 200.0` (`0x14035282c`), then
`Gfx_DrawWorldLine` `0x140248ba0` with 3 points, colour `Color_SetAlpha(0xffffffff, 0.1)`
(`0x14035278c` = 0.1). Timer path: `−0.02` clamped at 0, then `0xbf800000` (−1.0) when it
reaches 0; the "no target" path adds `+0.02` with `MINSS 0`, and when it becomes exactly 0
writes `0x3f000000` (0.5). The vector is released by the `~vector` helper `0x140006f20`.

**27 `BRIEFING_COUNTER`** [code] — identical clock to `TITLE_COUNTER` (same `+0xc0c`
timer, same `/86400 · 24 · 3600 · 60`, same `"RF# 84344 "` prefix — written with
`CopyCString` `0x140017e50` here). New fact the input doc only guessed at: the tail is

```text
140154cec  XMM6 = 1.0
140154cfa  CALL [HGE->vtable+0x110]      ; HGE_RandFloat(0.0, 1.0), 0x1401742d0
140154d00  COMISS XMM0, [0x140354740]    ; 0.98
140154d07  JBE  epilogue                 ; 98 % of frames do nothing
140154d1d  CALL … +0x110                 ; second sample
140154d23  XMM3 = [0x1403c0e60]          ; MAP_POST_GLITCH_POWER
140154d2e  JA  epilogue                  ; keep the larger existing value
140154d44  CALL … +0x110                 ; third sample
140154d4a  [0x1403c0e60] = XMM0
```

So it is a **random, upward-only kick of the map-post glitch scalar** on a briefing screen,
not a monotonic "update".

**28 `END_BRIEFING_TRAJ`** — see the statics section below. The dispatch body spans
`0x140154d6e`–`0x140156bb8` (`0x1e4a` bytes, 23.7 % of the `0x8134`-byte function).

**29 `TUTORIAL_CORE_ESC_ALARM`** [code] — `logicF1` (`+0x3d0`) is the flash timer;
`Math_OscillateSin(10.0, 1.0, 0.0)` + `0.5` + `floorf` produces the 0/1 blink, colour
`0xffa8fc00`, then `renderGuiFlashes?` `0x140243cf0` with `XMM1 = logicF1`,
`XMM2 = 0.05`, `XMM3 = [0x140352830]`. `ZOOM_LEVEL` (`0x1403c11cc`) == 2 gates the label;
the label position subtracts `[0x1403c11c4] * [escadra+0x174] + 21.0` — note that
`0x1403c11c4` is a *second* global Ghidra also names `ZOOM_LEVEL` (225 xrefs) and is not
the value just compared. Label text `DETECTION_RANGE` `0x1403663b8`, via
`Gui_LookupStringByKey` + `EscadraName_GetBuffer`, font `vcr_21` (`0x14035bddc`). Circle:
`Gfx_DrawCircleClipped(this+0x95c, radius = [escadra+0x174], 0xffffde00 at 50 %, flag 1,
clip ±FLT_MAX)`; `escadra+0x174` is unnamed in the `Escadra` struct.

**30 `FUEL_BUY_MAP`** [code] — gates `escadra != 0` and `CURRENT_LOCATION`
(`0x143a11940`) `!= 0`. Fonts `dinpro_10_med` (`0x1403663d8`) and `dinpro_16_med`
(`0x1403663e8`). City loop walks `[profile+0x210]..[profile+0x218]`, skips entries with
`[city+0x2e8] == 0`, and keeps those with `Vec2_Length(city+0x150 − playerPos) < 2240.0`
(`0x140366538`). Route loop: `Struct30_CopyConstructor` `0x14012c240` + `HasAllFlags`
`0x140049e00` + `Link_UnlinkFromNode` `0x140194d20` + `Gfx_DrawWorldLine`. Label loop:
`Hud_DrawRotatedLabelAndClear` `0x14024bc60`; `[city+0x25c] == 4` triggers
`EscadraName_AssignFromCStr("FUEL STORAGE")` + a second label. Player cross:
`Gfx_DrawWorldCross` `0x14024a380` with `18.0` (`0x14035de10`). Range circle:
`Math_Vec2Divide` / `Vec2_Add` / `Gfx_DrawCircleClipped`. Final text `"FUEL TANKS "` +
`Text_RightPadInteger(value * 100.0)` (`0x1403524e0` = 100) + `"%"`, one rotated label,
then `String_Tidy`.

## Globals and statics, verified

| address | symbol | type | used at | notes |
|---|---|---|---|---|
| `0x143a13eb0` | `PLAYER_ESCADRA?` | `Escadra*` | 15 sites in rows 16–30 | null gates almost every telemetry branch |
| `0x143a13e5c` | `graphicsFrameHeight` | `int` | `0x140153cf2`, `0x14015510f` | frame size |
| `0x143a158fc` | `graphicsFrameWidth` | `int` | `0x140153d15`, `0x1401550e9` | frame size |
| `0x143a1193c` | `DAT_143a1193c` | byte | `0x140153ce5` | `TITLE_FRAME` / `CAMERA_FOLLOW` gate |
| `0x143a11940` | `CURRENT_LOCATION` | pointer | `0x140156e02`, `0x14015722c` | `FUEL_BUY_MAP` gate + map centre |
| `0x143a15a10` | `DAT_143a15a10` | qword | `0x140152fa6` | must be **0** for ELINT lights; also read by `Gui_DrawFlashOverlay`, `MapMode_DrawRadarSweep`, `displayShortage`, `creatureLogic`; identity unresolved |
| `0x143a119e0` | `HGE` | `HGE_Impl*` | `0x14015393f`, `0x140154ce2`, `0x140154d0d`, `0x140154d34` | `+0x2d0` = `RenderQuadBlend110`; `+0x110` = `HGE_RandFloat` |
| `0x1439e8068` | `DAT_1439e8068` | byte | read `0x140153472`, write `0x1401534e4` | ELINT alarm edge latch (previous-state) |
| `0x1439e8050` / `0x1439e8058` | `DAT_1439e8050` / `_58` | `GfxQuad*` | `0x1401505a7/0c4/64c` | `coin_small_01` / `loot_bar`, lazily created in `LOOT_BOX` |
| `0x1439e8060` | `DAT_1439e8060` | `GfxQuad*` | `0x140150d7c/9e/dfe` | `loot_bar` for `LOOT_BUTTON` |
| `0x1439e9388` / `0x1439e9390` | `DAT_1439e9388` / `_90` | vector begin/end | `0x140150906`, `0x140151980`, `0x140151fc0` + counter at `0x1401519a5` | the "callout candidates" vector; entry stride 240 (`0xf0`) from the `0x8888888888888889` / `SAR 7` division |
| `0x1403c0d58` | `g_pHighlightedGuiElement` | `GUI*` | `0x140150934`, `0x140150dcd/0xdd5`, `0x1401519ab`, `0x140151fc0` | 53 readers; the second half of the highlighted-element idiom |
| `0x1403c0e60` | `MAP_POST_GLITCH_POWER` | float | `0x140154d23` (read), `0x140154d4a` (write) | `BRIEFING_COUNTER` random kick |
| `0x1403c11cc` | `ZOOM_LEVEL` | int | `0x140156cac` | `== 2` gates the detection-range label |
| `0x1403c11c4` | `ZOOM_LEVEL` (second symbol) | int | `0x140156cfa` | scales the label offset; distinct address from `0x1403c11cc` |
| `0x143a11880` | `DAT_143a11880` | float | `0x140157246` | fuel-map projection scale |
| `0x1403eef78` | `DAT_1403eef78` | pointer | `0x1401539dd` | subsystem selection singleton (`+0xbc0` compared with the tracked part) |
| `0x147fc6f88` | `Level_m_world` | pointer | `0x1401534cc` | SFX owner for the ELINT alarm |
| `0x147fc6fca` | `DAT_147fc6fca` | byte | `0x14015347b` | ELINT alarm gate |
| `0x14800ec00` | `DAT_14800ec00` | `GfxQuad*` | `0x140152cfc` | IRST waterfall tick quad (Gfx_QuadSetColour target) |
| `0x14800ec08` / `0xec10` | `DAT_14800ec08` / `_10` | quads | `0x140153319`, `0x14015325b` | ELINT strength bar / 12-light table |
| `0x14800ec70` / `0xec78` | `DAT_14800ec70` / `_78` | quads | `0x140153466`, `0x14015340e` | ELINT danger lights |
| `0x1403bd694` | `DAT_1403bd694` | float | `0x140155346` | set to `2000.0` when the booster separates; sits next to `DAT_1403bd68c` (`MAP_MAP` brightness) and `MAP_SKY_BRIGHTNESS` `0x1403bd690` |
| `0x148076c60` | `_tls_index` | int | `0x140154d6e` | TLS index of the `END_BRIEFING_TRAJ` statics |

The doc's `g_pHighlightedGuiElement` row is correct, but it is a **separate global from the
vector** and both halves of the idiom are needed: the doc's snippet shows only the count
test and the pointer test, which is right; what it does not say is that they are two
different objects and that the vector stride is 0xf0.

## `END_BRIEFING_TRAJ`: entry, statics, calls

* Entry `0x140154d6e`; `mov ebx,[0x148076c60]` then `GS:[0x58]` at `0x140154d74` is the TLS
  base, so every static is the MSVC C++11 thread-safe pattern
  (`CMP guard,N; JLE done; _Init_thread_header(&guard); if (guard == -1) {init; atexit; }
  _Init_thread_footer(&guard)`).
* **14 guarded statics**, guards in order:
  `0x1439e8078`, `0x8088`, `0x80b8`, `0x80f0`, `0x8100`, `0x8110`, `0x8138`, `0x8148`,
  `0x8168`, `0x81a0`, `0x81b0`, `0x81e8`, `0x81f8`, `0x8208`.
  Four `atexit` registrations (`0x140154e31`, `0x140154e79`, `0x140154fa3`,
  `0x140154feb`) are the non-trivially-destructible ones (`StringRecord30` via
  `0x14034cbd0`).
* Object layout implied by the guard spacing (sizes inferred, not from a decompile):
  `0x8070` (8 B), `0x8080` (8 B), `0x80a0` (24 B vector), `0x80c0` (48 B
  `StringRecord30`), `0x80f8` (8 B), `0x8108` (8 B) — the **primary/stage-2** group;
  `0x8130` (8 B), `0x8140` (8 B), `0x8150` (24 B), `0x8170` (48 B), `0x81a8` (8 B),
  `0x81b8` (48 B), `0x81f0` (8 B), `0x8200`/`0x8210` (scalars; the last block's float
  fields are read/written at `0x8210`–`0x821c`) — the **booster/stage-1** group.
  Total region `0x1439e8070`–`0x1439e821f`, ending just before the GUI renderer global
  `0x1439e8228`. This matches the doc's two-range row, but the doc's range boundary
  (`0x812c` / `0x8130`) cuts between the primary fields and the booster group at the right
  place; the *guard* addresses above are the exact anchor.
* Reset block `0x140155153`–`0x1401552cf`, gated by **`GUI::guiI1` (`this+0xc00`) != 0**
  (not `meta`). It writes `0x8070 = 0`, `0x8080 = 0`, `0x808c = π/6`, `0x8090 = 3200.0`,
  `0x8094 = 10370.0`, `0x8098 = 5250.0`, `0x809c = 80.515465`, clears the `0x80a0` vector,
  registers the named rect `BRM_MAIN` (`0x140366350`) into `0x80c0` via
  `Map_RegisterNamedRect` `0x1400560c0` + `Struct30_CopyConstructor` `0x14012c240`,
  registers `BRM_RDR` (`0x140366360`) into `0x81b8`, zeroes `0x80f8/0x8104/0x812c/0x81f0/
  0x821c/0x8108/0x8114/0x8118/0x811c/0x8120/0x8124/0x8128`, and finally clears
  `this+0xc00`.
* Stage separation `0x1401552d9`–`0x14015535c`: runs when stage-1 fuel
  `0x1439e8094 == 0.0` **and** byte `0x1439e812c == 0`; copies the primary position/velocity
  (`0x8070/0x8074`, `0x8080/0x8084`) into the booster (`0x8130/0x8134`, `0x8140/0x8144`),
  writes `DAT_1403bd694 = 2000.0`, and registers `BRM_MAIN2` (`0x140366368`) into `0x8150`.
* Physics constants present in the body (read as floats):
  planet radius `6370.0` (`0x140366544`, five uses) and `−6370.0` (`0x140366588`);
  gravity `9.8` (`0x1403664b0`); stage-1 fuel `10370.0` (`0x14036654c`); stage-2 fuel
  `5250.0` (`0x140366540`); burn `80.515465` (`0x1403664f4`); `3200` (`0x1403548c4`);
  `2000` (`0x1403548bc`); `2100` (`0x140366534`); `4459` (`0x14036653c`); `1400`
  (`0x14036652c`); `56` (`0x1403664e0`); `π/6` (`0x1403527a8`); `0.2094 rad` (12°,
  `0x140366444`); `1.7802 rad` (102°, `0x140366478`); `−1.36136 rad` (−78°,
  `0x140366558`); `0.343` (`0x14036644c`).
* Strings referenced inside the body: `BRM_MAIN`, `BRM_RDR`, `BRM_MAIN2`, `AEW`, `V01`,
  `STG2`, `STG01`, `TRACKED`, `SPD %i`, `MSS %i`, `RNG %i`, `ALT %i`; fonts `vcr_21`
  (`0x14035bddc`) and `dinpro_30_reg` (`0x14035f100`).
* 39 distinct callees: `_Init_thread_header/footer`, `atexit`, `StringRecord30_Constructor`,
  `Map_RegisterNamedRect`, `Struct30_CopyConstructor`, `IntStringPair_Destructor`,
  `Vec2_Rotate`, `AddVectors`, `ScaleVector`, `Gfx_DrawArcQuads`, `Vec2_FloorIfGridEnabled`,
  `Map_RegisterObjectRect`, `Gfx_DrawLineClippedToRect`, `Math_Vec2Divide`, `Vec2_Add`,
  `Font_SetupByName`, `Text_DrawWrappedFormat`, `subtractFloats`, `Vec2_Length`,
  `retLowestInterval`, CRT `pow`, `normalizeVectors`, `vector2InvertSigns`,
  `Vec2_NormalizeCopy`, `calculateVectorAngle`, `dividePositive`, `Vector12_Size`,
  `PtrFloatFlag_Copy`, `Vector12_PushBack`, `sqrtMagnitudeVector`, `Gfx_DrawWorldRect`,
  `Math_OscillateSin`, `floorf`, `Color_SetAlpha`, `Gfx_DrawWorldLine`, `Font_SetColor`,
  `Gfx_DrawCircleClipped`, `Vector12_At`.
* **Not read**: the trajectory integration itself (the loop bodies between
  `0x140155360` and the readout blocks), the telemetry callout geometry, and the
  radar-detection warning lines. The constant/call set is consistent with the doc's
  description, but the per-step arithmetic is unverified.

## Cleanup checklist: verified / changed / not read

| input-doc item | status in 1.163 |
|---|---|
| 1. Change `param_1` from `Body *` to `GUI *` | **done by the maintainer on 2026-12-09.** Every field this study touches at `≥ 0xa40` (`guid`, `guiI1 +0xc00`, the `+0xc0c` timer, `guiS1/2` `+0xc10/+0xc30`, `value +0xa80`) is outside `Body` (size `0xa40`), so `GUI*` is the correct type regardless of the decompiler view. The whole-body decompile was still not attempted, so the *resulting* variable names were not re-read here. |
| 2. Retype the mis-propagated `char *******` locals (`local_938`, `local_918`, `local_8d8`) and `Char16CharP` locals as `std::string`/`EscadraName` | **not read.** Local names only exist in the decompiler output; with the retype the old `param_1[1].*` shapes are stale anyway. Keep as a proposal but re-derive the local list after the retype instead of trusting the old names. |
| 3. Define `Vec2` at `Body + 0x95c` | **partly right, wrong name.** `+0x95c/+0x960` are read as a pair in `TARKHAN_HELP` (`0x140153793`), `TITLE_MARK` (`0x140154697`), `TUTORIAL` (`0x140156bf2`), `FUEL_BUY_MAP` (`0x140157278`-region) and via `Body_ProjectPointToScreen`. But they are the **cached projected screen position** written by `Body_UpdateRenderTransform` (`00-element-render-pass.md` §G2), not an authored field; `+0x98c` is the cached inherited opacity. A `Vec2` typedef is fine; the field must not be named as an authoring position (`Body+0x128/+0x12c` are the authored `positionX/Y`). |
| 4. Ignore `END_BRIEFING_TRAJ`, skip `0x140154xxx`–`0x140156xxx` | **right in substance.** The body is `0x140154d6e`–`0x140156bb8`, 0x1e4a bytes of the 0x8134-byte function (23.7 %), with 14 TLS statics. "~35 % of the CFG complexity" was not measured, so treat it as an impression, not a count. The exact skip range is `0x140154d6e`–`0x140156bb6`; `0x140156bb8` is the next compare. |

Additional artifact claims in the input doc §2, checked:

* SSO layout (32-byte string, capacity at `+0x18`, inline threshold 15): confirmed
  (`CMP qword [R8+0x18],0x10` at `0x140153f7d`, `MOV qword [RAX+0x18],0xf` at
  `0x140153ed1`), and the `CMP RDX,0x1000 / ADD RDX,0x27 / CMP RAX,0x1f /
  CALL [0x1403517c0]` sequence is the big-allocation `_Deallocate` alignment check
  (`0x140153fc0`–`0x140153fde`, repeated at `0x14015405f`, `0x1401541f7`, `0x140154298`,
  `0x140154434`, `0x1401544d5`). `[0x1403517c0]` is the imported
  `_invalid_parameter_noinfo_noreturn`.
* `CONCAT71` / `char*******` text: decompiler-only, **not read**.
* Highlighted-element idiom: confirmed, with the exact objects above (`0x1403c0d58` and the
  `0x1439e9388..90` vector). It appears in `LOOT_BUTTON` (`0x140150906`–`0x140150934`), in
  `LOOT_BUTTON` again through a `CMOVNZ` (`0x140150dcd`), in `MAPMARK_RULER2`
  (`0x140151980`–`0x1401519b2`) and in `MAPMARK_DEVIDER2` (`0x140151fc0`).
* TLS/`atexit` statics: confirmed, 14 headers + 4 `atexit` calls, all inside
  `END_BRIEFING_TRAJ`.

## Corrections to the input document

| input doc says | 1.163 shows |
|---|---|
| "30-branch `if/else if` chain" | 30 table rows, **34 identifiers / 34 bodies**: 30 `memcmp` (`0x14033659a`) + 4 `stringCompLengthAndContent` (`0x140004a70`). The 69 epilogue jumps are early-outs inside bodies. |
| §2A: `param_1` is `Body *` and `param_1[1].*` reads GUI fields | `param_1` is **`GUI *`** since 2026-12-09 (maintainer retype). The identifier is `GUI::guid` (`+0xa40`); GUI embeds `Body` (size `0xa40`) at `+0`. |
| `MAPMODE_IRST_SCOPE` "mutates master node float at +0x128" | writes `sprite[1]->opacity(+0x128)` of the element; the master node (`this+0x88`) is only a non-null gate (`0x140152b67`). |
| `RADIO_ENIGMA` uses `param_1[1].meta` | uses `GUI::guiI1` `+0xc00` (`0x1401535ad`); no `meta` access. |
| `TITLE_COUNTER` timer at `param_1[1].material + 4` | timer is the unnamed float at `this+0xc0c` (`0x140153d9a`); shared with `TITLE_MARK` and `BRIEFING_COUNTER`. |
| `EDC_TEST_DIF` "vtable `[0xb].SomethingWithProperties`" | vtable **`+0x2f8`** (`0x14015369a` → `Gui_GetNormValue` `0x14015f8d0`, returns `GUI::value +0xa80`). |
| `TARKHAN_HELP` renders "via `Gfx_RenderTriple`" | `HGE->vtable+0x2d0` = `RenderQuadBlend110` (`0x14016cd00`) → `Gfx_SubmitTriangle` (`0x140085f80`). |
| `SUBSYSTEM` "self-destructs via vtable `[1].field1_0x8`" | `CALL [vtable+0x48]` = `Thunk_BodyKill` (`0x140049ea0`) at `0x140153c91`. |
| `END_BRIEFING_TRAJ` "resets when `param_1[1].meta != 0`" | resets when `GUI::guiI1(+0xc00) != 0` (`0x140155153`), and clears it after initialising (`0x1401552c8`). |
| `BRIEFING_COUNTER` "updates `DAT_1403c0e60` if `> 0.98`" | it compares a fresh `HGE_RandFloat(0,1)` with `0.98`, then reads glitch power and only raises it (`0x140154d00`–`0x140154d4a`). |
| "three branches are inverted in the decompiled `if` structure" (rows 1, 21, 28) | at the assembly level all three have a **contiguous body immediately after the compare** (`MAPMODE_CLOCK_HR` `0x14014f476`, `EDC_TEST_DIF` `0x140153674`, `END_BRIEFING_TRAJ` `0x140154d6e`). "Body at bottom" describes Ghidra's nested-else rendering, not the binary. |
| `DAT_1439e8070`–`0x812c` / `0x8130`–`0x821c` "static struct" | 14 separate guarded statics, not one struct each: 6 in `0x8070..0x812f`, 8 in `0x8130..0x821f`; exact guard addresses in the statics section. |
| `g_pHighlightedGuiElement` (no address) | `0x1403c0d58`; the idiom's other half is the `0xf0`-stride vector at `0x1439e9388/0x1439e9390`. |

## Confirmed / uncertain

Confirmed `[code]`:

1. 34 identifier comparisons, two primitives (`memcmp` ×30, `stringCompLengthAndContent` ×4);
   the four `sclc` branches are `BRIEFING_COUNTER`, `END_BRIEFING_TRAJ`,
   `TUTORIAL_CORE_ESC_ALARM`, `FUEL_BUY_MAP`.
2. The branch bodies of rows 16–30 start at the addresses in the table and are contiguous
   to the next compare; no inverted body.
3. `Escadra::teleElint/teleIrst/teleJammer` = `+0x4d8/+0x4dc/+0x4e0`; `GUI::guiI1` =
   `+0xc00`; `GUI::value` = `+0xa80`; `GUI::text` = `+0xca8`; `Body::logicF1` = `+0x3d0`,
   `logicF4` = `+0x3dc`; the `+0xc0c` float timer.
4. `END_BRIEFING_TRAJ`: entry, 14 guards, reset trigger, separation trigger, constants,
   strings, 39 callees.
5. `BRIEFING_COUNTER` is the only writer of `0x1403c0e60` inside this function, and it only
   raises it, with `p ≈ 0.02` per frame.
6. `SUBSYSTEM` kills itself through `Thunk_BodyKill`; `RADIO_ENIGMA` targets `guiI1`.

Uncertain / not read:

* The identity of `DAT_143a15a10` (ELINT gate) — read by `Gui_DrawFlashOverlay` and
  `MapMode_DrawRadarSweep` as well; no writer found through xrefs.
* The meaning of `escadra+0x454` (IRST heading) and `escadra+0x174` (detection radius) —
  unnamed fields in the `Escadra` struct.
* The `END_BRIEFING_TRAJ` integration loop and telemetry layout (entry/statics/calls only).
* The exact virtual at `[tracked+0xe8]` in `SUBSYSTEM` (fills a `Vec2`; likely a
  world-position getter).
* Whether `HGE->vtable+0x2d0` is ever rebound per element; in this build it is
  `RenderQuadBlend110` in the static vtable at `0x1403672f0`.
* The decompiler's post-retype variable names (no whole-body decompile).

## Remaining questions

1. Is `GUI::guid` the intended semantic name for the dispatch key, or is `+0xa40` a
   separate "identifier" field that the struct layout has mislabelled as `guid`?
2. What writes `DAT_143a15a10`, and is its zero/non-zero test a "no modal overlay" gate?
3. Which city class owns `+0x2e8` (discovered flag) and `+0x25c == 4` (fuel storage) in
   `FUEL_BUY_MAP`?
4. Does anything else write `GUI::guiI1` besides the IRST `RADIO_ENIGMA` reader and the
   `END_BRIEFING_TRAJ` reset? That would decide whether `+0xc00` is a per-element mode or a
   launch request.
