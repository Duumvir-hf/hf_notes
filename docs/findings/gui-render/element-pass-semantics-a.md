# `Gui_RenderElementPass` semantics A: input rows 1–15 (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date 2026-12-09.
Read-only.

Scope: verify the maintainer's table rows 1–15 (MAPMODE_CLOCK_HR through
MAPMODE_RADAR_DISPLAY) against the 1.163 bytes: names, behaviour, side effects, globals,
helper calls, addresses. Correct wrong claims; mark unverified ones.

Status: **complete for rows 1–15** (agent E2). Every row was re-anchored on the live program
by disassembly; no body over `0x2000` bytes was decompiled except the four small helpers
named in §4.

## 0. Program state note (maintainer change during the study)

While this note was being written the maintainer retyped the function's first parameter from
`Body *` to `GUI *`. Re-read after the change:

```text
PROTO  undefined Gui_RenderElementPass(GUI * param_1)
PARAM  param_1  type=GUI *  storage=RCX:8
LOCALS 369
```

(entry `0x14014f370`, 6 642 instructions, unchanged.)

**No row or address in this note changed.** All row evidence here comes from
`disassemble_bytes` windows, instruction scans and the 1.163 data section, none of which the
retype touches. What the retype does change is the *decompiler view*: everything the input
document wrote as `param_1[1].fieldN` (i.e. `sizeof(Body) + N`) now prints as a plain `GUI`
field. `Body` is `0xa40` bytes and the `GUI` extension begins at `+0xa40` (its first member is
the identifier `std::string`), so the two views are numerically identical:

| input-document spelling | real byte offset | this note |
|---|---|---|
| `param_1[1].field11_0x180` | `0xa40 + 0x180 = 0xbc0` | `element+0xbc0` (the "target" pointer) |
| `pBVar51 = param_1 + 1` (identifier) | `+0xa40` data, `+0xa50` len, `+0xa58` cap | same |
| `*(float*)(param_1->field159_0x949 + 0x13)` | `0x949 + 0x13 = 0x95c` | `element+0x95c` |
| `… + 0x43` | `0x98c` | `element+0x98c` |

`R15` is `param_1` throughout the function (set in the prologue, never reloaded), so every
`[R15 + N]` below is `element+N`.

## 1. What was read

| address | item | method | result |
|---|---|---|---|
| `0x14014f370` | `Gui_RenderElementPass` (0x8134 B, 6 642 instr) | no decompile; instruction scans + ~30 disassembly windows | 30 `memcmp` compare sites with literals; per-row body spans; field-offset census |
| `0x14033659a` | `memcmp` thunk | call sites | 30 uses in this function; rows 1–15 all dispatch through it |
| `0x140292a90` | `Get_Profile?` | callee name + call sites | profile pointer source for rows 1, 8, 9, 14 |
| `0x140244ae0` | `Game_TogglePauseForActiveProfile` (0x16 B) | decompile | `Hud_DrawPauseOverlay(Get_Profile_(), 1)`; row 7 |
| `0x14024af20` | `Gfx_DrawArcRing` (0x516 B) | decompile | 10-arg arc/annulus quad-strip, HGE `+0x2e0`; row 1 |
| `0x140265990` | `Math_OscillateSin` (0xa8 B) | decompile | `(sin(sec*rate+phase)+1)*0.5*(hi-lo)+lo`; rows 1, 4, 5 |
| `0x1402161e0` | `Gfx_LerpColour4ByTimeOfDay` (0x26a B) | decompile | 4-stop blend; reads `TIME_OF_DAY?` and `profile->endrace`, clamps to 22.0; row 9 |
| `0x14024a090` | `Gfx_DrawAxisArrow` (0x2e3 B) | decompile | 2 × `Gfx_DrawWorldLine`; rows 4, 6 |
| `0x1401a8710`, `0x14016f290`, `0x14016eb40`, `0x14016f120` | font + text helpers | call sites only | ABI table in §4 |
| data | string literals, media/font names, ~45 float constants | memory reads | tables below |

Not attempted, by rule: `decompile_function` on `0x14014f370`.

## 2. Verified rows

Dispatch shape for all fifteen rows is the same (confirmed at each site): length compare on
`element+0xa50`, then `memcmp(element+0xa40-or-heap, literal, len)` at `0x14033659a`, then
`TEST EAX,EAX / JNZ <next compare>`; the fall-through is the body. "Body entry" below is that
fall-through address. Compare addresses are the `CALL 0x14033659a` sites; "length" is the value
in the preceding `CMP R12,imm` where that immediate was readable, otherwise the literal's own
length (marked with an asterisk).

| # | name (literal) | length | compare / body entry | behaviour in 1.163 | side effects / globals | evidence |
|---|---|---|---|---|---|---|
| 1 | `MAPMODE_CLOCK_HR` (`0x140365b70`) | 16 | `0x14014f469` / `0x14014f476`, ends `JMP 0x14015743d` at `0x14014f95b` | Gate: `profile->+0x2f8` (an hours quantity — it is added to `TIME_OF_DAY` and compared with `12.0`; the input doc calls it `alert`) ≠ 0 **and** `CreateTriggerVal(profile+0x3f0, "TUTORIAL")->+0x30 == 0`; otherwise returns (`0x14014f55d`). Start angle = `TIME_OF_DAY` folded into one 12-hour turn; end angle = `(TIME_OF_DAY + profile->alert)` in the same units (`0x14014f5d6`–`0x14014f635`); if `profile->alert >= 12.0` it degenerates to start 0 / sweep 2π (`0x14014f68e`–`0x14014f697`). Then one red annular sector, then three hint texts. | `Property_SetFloat(*(0x143a13a20)+0x1c0, 0.0)` before (`0x14014f66e`–`0x14014f67c`) and `1.0` after (`0x14014f948`–`0x14014f956`). No element field written. | `[code]` |
| 1a | ring call | — | `0x14014f6ea` | `Gfx_DrawArcRing(centre=&element+0x964, inner=60.0, outer=17.0, start=XMM6, end=XMM7, rgb=0xffdd2727, step=0.1, alpha=XMM8, alpha=XMM8, screenSpace=1)`; `XMM8 = Math_OscillateSin(10.0, 0.2, 1.0, 0.0)` at `0x14014f65a` | — | `[code]` |
| 1b | hint strings | — | `0x14014f783`, `0x14014f82e`, `0x14014f8dd` | `Gui_LookupStringByKey(ALERT_HINT1/2/3)` → `Text_DrawSingleLineFormat(font="flash_large", x=+0x95c, y=+0x960−35.0 / +0x960+XMM6 / +0x960+27.0, rgba=(alpha<<24) OR 0xffffff, 2, text)`; alpha = `min(osc,1.0)*255` | — | `[code]` |
| 2 | `SHIPDESC_MODULE` (`0x140366198`) | 15 | `0x14014f97f` / `0x14014f98c`, ends `JMP 0x140157438` at `0x14014fc66` | Font `flash_large_shadow` (`0x140353628`, scale 1.0); `CopyEscadraName(&local, element+0xc10)`; `String_SplitAtFirstMatch(sep=" " @0x140352a18)`; up to two `Text_DrawRotatedLabel` calls (`0x14014faba`, `0x14014fb10`). Then a second label from `element+0xc30`, **skipped when that string is exactly `"1"`** (length 1 and byte `0x31` at `0x14014fbe7`–`0x14014fbf3`), drawn at `trunc(x)−36`, `trunc(y)+26`. | none written; heap temporaries freed (`0x1403340d0`) | `[code]` |
| 3 | `INV_SLOT` (`0x1403639f0`) | 8 | `0x14014fc8a` / `0x14014fc97`, ends `JMP 0x14015743d` at `0x140150389` | Returns unless `element+0x88` (master) and `element+0xbc0` (target) are non-null and `Font_SetupByName` returns a font (`0x14014fcd0`–`0x14014fce5`). Name: if `target+0x3f8` string is non-empty → `CopyEscadraName(target+0x3f8)` (EDI=2), else `Gui_LookupStringByKey(target+0x190)` (EDI=4) (`0x14014fd13`–`0x14014fd5b`). Then: blueprint/repair path when `target+0x7ad != 0` → `repairPartsStats(target)` + `" PARTS"` (`0x1403661a8`); otherwise, when `Body_IsFromCurrentLocation(target)` (`0x140049540`) → `GetValue(target)` (or 0 when `target+0x2d4 == 0`) + `"$"` (`0x140354004`) (`0x14015013e`–`0x1501b0`). Count from `target+0x7a8` drawn only when `>1` or `target+0x7a4 != 0` (`0x140150246`). Contamination icon = quad `[0x14800eba0]` (`0x140150337`). | reads `element+0x98c` (the only opacity read in the function) at `0x14014fceb`, used as text alpha; heap temporaries freed | `[code]` |
| 4 | `LOOT_BOX` (`0x140363b18`) | 8 | `0x1401503ad` / `0x1401503ba`, ends at `0x140150829` | Returns if `element+0xbc0 == 0` (`0x1401503c1`) **or `ZOOM_LEVEL != 1`** (`0x1403c11cc`, `0x1401503ca`/`0x1401503d1`). Lens-distorts the element position (`0x1401503f0`). Wrapped label in `vcr_12` (`Text_DrawWrappedLines` `0x140150583`). Coin count = `floor(GetValue(target) * target+0x7a8 / 1000.0)` (`0x1401505d8`–`0x1401505f8`), stacked downward from a `12·scale` baseline with a `−6.0` per-icon step. Bar: `Gfx_DrawSolidRect` (`0x1401506d7`) + `loot_bar` sprite (`0x1439e8058`); pulse when `3600.0/target+0x3dc > elapsed` via `Math_OscillateSin(5.0, 0.0, 1.0, 0.0)` and `floorf` (`0x14015046c`–`0x1401504ca`). Finally `Gfx_DrawAxisArrow` from the world position to the element (`0x140150824`). | lazily caches `coin_small_01` into `0x1439e8050` and `loot_bar` into `0x1439e8058` (`0x1401505a7`–`0x1401505c4`, `0x1401506f5`–`0x140150716`); three `Gui_ApplyLensDistortion` calls (`0x1401503f0`, `0x1401507ad`, `0x1401507c8`) | `[code]` |
| 5 | `LOOT_BUTTON` (`0x140364730`) | 11 | `0x14015084d` / `0x14015085a`, ends `JMP 0x14015743d` at `0x1401509ed` | Returns if `element+0xbc0 == 0`. Walks the circular list at `target+0x100` and selects the **first node whose item `+0x3e4 != 0`** (`0x140150871`–`0x140150895`; result kept in `RSI`). Font from the element (`+0xd88/+0xda8/+0xdac`) at `0x1401508bb`; `Vec2_FloorIfGridEnabled` on `+0x95c`. No item (`RSI==0`): pulsing colour `Color_SetAlpha(element+0xa8c, osc)` → `Font_SetColor` → `Text_DrawRotatedLabel(element+0x3f8)`, then background name ← `gui_red_opaq` and `Gui_DrawScaledShape(element, 150.0, 50.0, 4)`. Item found: name copied/split at `" "` into two labels, bar via `Gfx_DrawSolidRect` + `loot_bar` (`0x1439e8060`), background name ← `gui_hud_opaq`, `Gui_DrawScaledShape(element, 150.0, 70.0, 4)`. Both paths end with `CALL [vtable+0x88]` (`GUI::Load`). | rewrites the element's **background media name at `element+0xab8`** every frame (`CopyString` at `0x1401509be` / `0x140150e79`), caches `loot_bar` at `0x1439e8060`, reads `g_pHighlightedGuiElement` (`0x1403c0d58`) at `0x140150934`/`0x140150d32` | `[code]` |
| 6 | `DESC_MAIN` (`0x1403541a0`) | 9 | `0x140150eaa` / `0x140150eb7`, ends `0x140150f45` | Returns if `element+0xbc0 == 0`. `Editor_FitZoomToCreature(1)` (`0x140150ec9`), `Node_GetScreenPosition` for the target then for the element, `Gfx_DrawAxisArrow(targetScreen, elementScreen, element+0x218, element+0x21c, 2.0, 0xffffffff, 3, 1, 0.0)` at `0x140150f3b`, `Editor_UndoZoom()` at `0x140150f40`. | temporary editor zoom change, undone in the same body — must stay paired | `[code]` |
| 7 | `MAP_CHART` (`0x140364dd8`) | 9 | `0x140150f65` / `0x140150f6e`, ends `JMP 0x14015743d` at `0x140150f73` | The body is exactly `CALL Game_TogglePauseForActiveProfile` + `JMP epilogue`. No drawing at all. | **toggles pause**: `Hud_DrawPauseOverlay(Get_Profile_(), 1)` (helper decompiled) | `[code]` |
| 8 | `MAP_MAP` (`0x140364b98`) | 7 | `0x140150f97` / `0x140150fa4`, ends at `0x14015126e` | Inlines the same 4-stop ramp as row 9 (`0xff627890`, `0xffff8b51`, `0xffffffff`, `0xffbb828b` at `0x140151000`–`0x140151034`): `t = TIME_OF_DAY` unless `profile+0x2e8 != 0`, in which case `t = 22.0` (`0x140150fa9`–`0x140150fbc`); `w = powf(abs(cosf(t/12·π)), 0.5)`; lerp between the stop pair selected by `t`. Multiplies the result by `DAT_1403bd68c` and writes the 16-byte RGBA into **every** sprite (`0x140151250`–`0x140151261`). Then `element+0x90c = 1.3`. | writes `DAT_1403bd68c` once (`0x140151211`; `max(x,0.85)` in one branch, `x += 0.02/5.0` in the other — no ceiling in this branch), writes `element+0x90c` (`0x140151263`) | `[code]` |
| 9 | `MAP_SKY`, `MAP_SKY2`, `MAP_SKY3` (`0x1403661f8`, `0x140366200`, `0x140366210`) | 7/8/8 | `0x14015128e`, `0x1401512b2`, `0x1401512da`; all fall through to one body at `0x1401512e7`, ends `JMP 0x14015743d` at `0x14015142a` | Same four stops, but delegated: `Gfx_LerpColour4ByTimeOfDay(&out, &c0, &c1, &c2, &c3)` at `0x140151358`. Then each RGB component is multiplied by `MAP_SKY_BRIGHTNESS` (`0x1403bd690`) and the 16-byte RGBA written to every sprite (`0x1401513bc`–`0x14015141a`). | writes `MAP_SKY_BRIGHTNESS` once, clamped to `[0.85, 1.0]` (`MAXSS 0x14035b8e0` at `0x140151382`, `MINSS 1.0` at `0x1401513a4`, store at `0x1401513ac`); does **not** touch `+0x90c` | `[code]` |
| 10 | `MAPMARK_MARK`, `MAPMARK_RULER1`, `MAPMARK_DEVIDER1` (`0x140363c40`, `0x140363c60`, `0x140363c70`) | 12\*/14/16 | `0x14015144f`, `0x140151474`, `0x14015149d`; one body at `0x1401514aa`, ends `JMP 0x140157438` at `0x1401515d1` | `d = (float)(hourCount? (double @0x143a119c8) − *(double*)(element+0xc70))`; if `d <= 0.1` return (`0x1401514aa`–`0x1401514c6`). Then `Font_SetupByName("vcr_14")`, text = `"%2.1f "` (`0x14036621c`) + localized `"HR"` (`Gui_LookupStringByKey(0x14035be3c)`) built with `String_ConcatCStrIntoResult`, one `Text_DrawSingleLineFormat`; Y = `+0x960 + 12.0` or `+0x960 + 26.0` (`0x140151511`, `0x140151532`). | none | `[code]` |
| 11 | `MAPMARK_RULER2` (`0x1403638b0`) | 14 | `0x1401515f6` / `0x140151603`, ends `JMP 0x14015743d` at `0x140151b42` | Returns if `element+0xbc0 == 0` (`0x140151603`). Projects both points (`Body_ProjectPointToScreen` ×2, `0x140151646`/`0x14015167c`), draws three lines through **HGE vtable `+0x2c8`** (`0x1401516d6`, `0x1401517b5`, `0x1401517f6`); colour white, or black when `element+0x9e0 != 0` (`0x140151690`–`0x140151697`). Distance label `"%i km"` in `vcr_14` (`0x14015190b`); bearing = `Text_RightPadInteger((int)angle)` + `'*'` (`String_PushBack(0x2a)` at `0x14015192a`) + second label (`0x140151967`). Registers its rect (`Map_RegisterObjectRect` `0x140151a26`). If `g_pHighlightedGuiElement == element` (`0x1401519ab`): `vcr_21` callout — `Gfx_DrawLineClippedToRect`, `Gfx_DrawSolidRect`, `Text_DrawWrappedFormat("%2.1f hr ago" @0x140366230)`. | `Map_RegisterObjectRect` side effect; heap temp freed | `[code]` |
| 12 | `MAPMARK_DEVIDER2` (`0x1403638c0`) | 16 | `0x140151b67` / `0x140151b74`, ends `JMP 0x14015743d` at `0x140152157` | Same shape as row 11 (project, three `+0x2c8` lines, `%i km`, `deg*`, `Map_RegisterObjectRect` at `0x14015203b`, highlighted callout) **plus** a `Gfx_DrawCircleClipped` at `0x140151e11`: centre = a point computed from the two projections, radius = `(float)(int)sqrt(dx²+dy²)` (`0x140151d81`–`0x140151dd6`), colour = the same white/black, `R9B=0`, clip bounds `±FLT_MAX`. | same as row 11 | `[code]` |
| 13 | `BRIEFING_CIRCLE` (`0x140353c08`) | 15 | `0x14015217c` / `0x140152189`, ends `JMP 0x14015743d` at `0x140152291` | `Gfx_DrawCircleClipped(centre=&element+0x95c, radius=element+0xc0c, argb=element+0xc00, R9B=1, flag=0, 3, element+0xc04, clipMin=&−FLT_MAX, clipMax=&+FLT_MAX)` at `0x1401521fb`. Label only when the string `element+0xc10` (len at `+0xc20`) is non-empty (`0x140152200`): `Text_DrawSingleLineFormat("vcr_14", x=+0x95c, y=+0x960−14.0, argb=element+0xc00, 2, label)`. | none | `[code]` |
| 14 | `MISSILE_MARK` (`0x140364558`) | 12\* | `0x1401522b5` / `0x1401522c2`, ends `JMP 0x14015743d` at `0x140152921` | Returns if `PLAYER_ESCADRA?` (`0x143a13eb0`) is null. Distance `d = (int)length(element(+0x128,+0x12c) − player(+0x150,+0x154))` in km (`0x1401522e3`–`0x140152314`). Range/speed come from the profile parts list `profile+0x568` and `ALL_PARTS` (`0x143a139f0`) + `GetStats` ×8 (`0x140152325`–`0x14015250b`); also `Gui_FindElements("MAPMODE_MISSILE_SW" @0x140364d50)` at `0x140152457`, freed at `0x140152576`. Colour: `0xffff0000` red, `0xffffffff` white chosen by `COMISS`/`CMOVA` at `0x140152596`–`0x1401525a5`. Draws a range circle (`Gfx_DrawCircleClipped` `0x140152678`), trajectory lines (four HGE `+0x2c8` calls), `"%i km"` in font **`VCR_12`** (`0x140366240`) at `0x1401528e0` and `"%2.1f hr"` at `0x14015291c`. | per-frame `Gui_FindElements` allocation + free; no globals written | `[code]` |
| 15 | `MAPMODE_RADAR_DISPLAY` (`0x140366258`) | 21 | `0x140152946` / `0x140152953`, ends `JMP 0x14015743d` at `0x140152b2d` | Returns if `PLAYER_ESCADRA?` is null. Sets the **master node's second sprite opacity** (`[element+0x88]->[+0x8c0][1]+0x128`) to `(player+0x4d0 != 0)` (`0x140152976`–`0x14015299d`). Sets the element's own first sprite opacity to 0/1 from the same field; when `player+0x4d0 == 0` it also writes `player+0x444 = 0` (`0x1401529c6`–`0x1401529d4`). Draws the radar texture through `Escadra_CreateTexture248` at `(x−128, y−128)` (`0x1403605cc = 128.0`, `0x140152a22`/`0x140152a30`). If `player+0x450 != 0`: sector half-angle `player+0x44c`, two `Vec2_Rotate` + two HGE `+0x2c8` lines (`0x140152a74`–`0x140152b27`). | writes sprite `+0x128` (opacity) on two different sprites; writes `player+0x444` | `[code]` |

### Field offsets used by these rows, verified against 1.163

Instruction census over the whole function (README-style filter on the operand text):

| field | accesses | verdict |
|---|---|---|
| `element+0x95c` / `+0x960` | 33 / 23, always `float` pairs, often via `LEA [R15+0x95c]` as a `Vec2*` | **screen position `Vec2`** — confirmed |
| `element+0x98c` | exactly **one** read, `0x14014fceb` (row 3) | **cached inherited opacity** — confirmed, no writer in this function |
| `element+0x90c` | exactly **one** access, a write of `0x3fa66666` (1.3) at `0x140151263` (row 8) | **body z** — confirmed |
| `sprite+0x118` | two `MOVUPS` writes (16 B), `0x140151253` (row 8) and `0x14015141a` (row 9) | **sprite RGBA** — confirmed |
| `element+0xbc0` | 12 reads, null-tested in rows 3, 4, 5, 6, 11, 12, 23 | **target `Body*`** — confirmed |
| `element+0x8c0` / `+0x8c8` | 12 / 4 reads, iterated as `8`-byte strides | **sprite vector begin/end** — confirmed |
| `element+0xa40/+0xa50/+0xa58` | entry only | identifier data/len/cap — confirmed |
| `element+0x964` | `LEA` as `Vec2*` into `Gfx_DrawArcRing` (`0x14014f69b`) | **a second `Vec2` immediately after the screen position**; meaning not read |
| `element+0xc00` | `R8D` colour of `Gfx_DrawCircleClipped` and `R9D` text colour (row 13); also `CMP`/`MOV` in the `BRM_*` region (`0x140155153`, `0x1401552c8`) | per-identifier field reuse: **ARGB colour for row 13**, something else for `BRM_*` |
| `element+0xc04` | stack arg 6 of `Gfx_DrawCircleClipped` (row 13) | int, meaning not read |
| `element+0xc0c` | `XMM1` radius of `Gfx_DrawCircleClipped` (row 13) | float radius |
| `element+0xc10..+0xc2f` | string (data `+0xc10`, len `+0xc20`) used by rows 2 and 13 | element text slot, reused by identifier |
| `element+0xc30..+0xc4f` | string used by row 2's second label | idem |
| `element+0xc70` | `double`, subtracted from `hourCount?` (row 10) | marker timestamp |
| `element+0xa8c` | colour int passed to `Color_SetAlpha` (row 5) | text colour |
| `element+0xab8` | background media name, rewritten by row 5 | `backname` (matches `gui-button-states.md`) |
| `element+0x9e0` | byte tested by rows 11/12 for the line colour | state byte, name not read |
| `element+0x3f8` / `+0x408` | string (data/len) used as text by rows 3 and 5 | element text slot |
| `element+0x190` | string used as a localization key by row 3 | type/oid key |
| `element+0x128` / `+0x12c` | world position floats (row 14 distance) | `Body` position — confirmed by `Body_ConfigureGuiShell` writing x/y there |
| `element+0x88` | master/parent node pointer (rows 3, 4, 15) | confirmed by use as `->[+0x8c0]` |
| `element+0xd88` / `+0xda8` / `+0xdac` | font name string / scale / int | matches `03-signatures-and-call-sites.md` |
| `target+0x100` | circular list head (row 5) | linked list of carried items |
| `target+0x3e4` | int tested `!= 0` to pick the active item (row 5) | matches the doc's `logicI1` |
| `target+0x7a8` / `+0x7a4` / `+0x7ad` / `+0x2d4` | count / count-override / blueprint byte / price float (rows 3, 4) | confirmed by use |
| `player+0x150/+0x154` | world position `Vec2` (row 14) | `Escadra` position |
| `player+0x4d0` / `+0x444` / `+0x44c` / `+0x450` | radar state (row 15) | float flag / int mode / float angle / byte gate |

### 2.1 The gate each row applies before it draws

The most common real-world symptom ("the widget is in the list but nothing appears") is a row
body returning early. Gates observed inside these fifteen bodies, in order:

| row | gates, in order | skip target |
|---|---|---|
| 1 `MAPMODE_CLOCK_HR` | `profile->+0x2f8 != 0`; `TUTORIAL` trigger value `== 0` | `JZ 0x14015743d` at `0x14014f55f` |
| 2 `SHIPDESC_MODULE` | none (unconditional body); second label skipped if its text is `"1"` | `JZ 0x14014fc5f` |
| 3 `INV_SLOT` | `master != 0`, `target != 0`, font resolves; price needs `Body_IsFromCurrentLocation`; count needs `count > 1` | `0x14014fcd3`, `0x14014fcdc`, `0x14014fce5` |
| 4 `LOOT_BOX` | `target != 0`; `ZOOM_LEVEL == 1` | `0x1401503c4`, `0x1401503d1` |
| 5 `LOOT_BUTTON` | `target != 0` | `0x140150864` |
| 6 `DESC_MAIN` | `target != 0` | `0x140150ec1` |
| 7 `MAP_CHART` | none (always toggles pause) | — |
| 8 `MAP_MAP` | none | — |
| 9 `MAP_SKY*` | none after the dispatch | — |
| 10 `MARK/RULER1/DEVIDER1` | `(hourCount? − element+0xc70) > 0.1` | `0x1401514c6` |
| 11 `RULER2` | `target != 0` | `0x140151603` |
| 12 `DEVIDER2` | `target != 0` | `0x140151b74` |
| 13 `BRIEFING_CIRCLE` | none for the circle; label only when its string is non-empty | `0x140152200` |
| 14 `MISSILE_MARK` | `PLAYER_ESCADRA? != 0` | `0x1401522cc` |
| 15 `RADAR_DISPLAY` | `PLAYER_ESCADRA? != 0`; sector lines only when `player+0x450 != 0` | `0x14015295d`, `0x140152a43` |

Two of these are not obvious from the outside and are worth remembering: a strategic-map
`LOOT_BOX` draws **only at `ZOOM_LEVEL == 1`**, and an `INV_SLOT` without a `+0xbc0` target
draws **nothing at all**, including its own text.

### 2.2 Fonts and literals these rows consume (all re-read from 1.163 data)

| address | string | rows |
|---|---|---|
| `0x14035bdd0` | `flash_large` | 1 (ALERT_HINT*) |
| `0x140353628` | `flash_large_shadow` | 2 |
| `0x14035fff4` | `vcr_14` | 10, 11, 12, 13 |
| `0x14035bddc` | `vcr_21` | 11, 12 (callout plate) |
| `0x1403661b0` | `vcr_12` | 4 |
| `0x140366240` | `VCR_12` (uppercase — a different media name) | 14 |
| `0x1403661b8` | `coin_small_01` | 4 |
| `0x1403661c8` | `loot_bar` | 4, 5 |
| `0x1403661e8` / `0x1403661d8` | `gui_red_opaq` / `gui_hud_opaq` | 5 |
| `0x1403661a8` / `0x140354004` | `" PARTS"` / `"$"` | 3 |
| `0x140366224` | `"%i km"` | 11, 12, 14 |
| `0x140366230` | `"%2.1f hr ago"` | 11, 12 |
| `0x140366248` | `"%2.1f hr"` | 14 |
| `0x14036621c` / `0x14035be3c` | `"%2.1f "` / `"HR"` | 10 |
| `0x140352a18` | `" "` (line-split separator) | 2, 5 |

## 3. Corrections to the input document

| # | input doc says | 1.163 shows | address |
|---|---|---|---|
| C1 | `MAP_SKY*` owns "the only sprite-colour writes" and `MAP_MAP` only sets z | the write at **`0x140151253` is in `MAP_MAP`** (body `0x140150fa4`–`0x14015126e`); the second write `0x14015141a` is in the sky body | `0x140151253`, `0x14015141a` |
| C2 | `MAP_MAP` "scales by `DAT_1403bd68c` (0.85–1.0)" | only the low clamp (`MAXSS 0.85`) is present in the MAP_MAP branch; the `MINSS 1.0` ceiling exists **only** in the sky branch | `0x1401511eb` vs `0x1401513a4` |
| C3 | row 10 compares `hourCount? - param_1[1].joints` | the subtrahend is a **`double` at `element+0xc70`**, not a `joints` field, and the difference is converted to float before the `> 0.1` test | `0x1401514aa`–`0x1401514c6` |
| C4 | `LOOT_BUTTON` "sets background sprite to `gui_red_opaq`" and "mutates `param_1[1].base.m_id`" | it rewrites the **background media name string at `element+0xab8`** (`CopyString`), then calls `CALL [vtable+0x88]` (`GUI::Load`) to re-resolve it; no `m_id` write exists | `0x1401509b7`–`0x1401509e7` |
| C5 | `MAPMODE_CLOCK_HR` draws "an alert arc ring" | it is a **clock-face sector**: start angle from `TIME_OF_DAY`, end angle from `TIME_OF_DAY + profile->alert`; only when `alert >= 12.0` does it become a full ring; colour `0xffdd2727`, radii 17/60 px, step 0.1 rad | `0x14014f5d6`–`0x14014f6ea` |
| C6 | `MAPMODE_CLOCK_HR` "3 pulsing hint strings" | correct, but the gate is `profile->alert != 0` **and** `CreateTriggerVal(...,"TUTORIAL")->+0x30 == 0` (tutorial finished ⇒ hints suppressed), not just `alert` | `0x14014f47b`–`0x14014f55f` |
| C7 | row 11/12 bearing is `"<deg>*"` | it is a literal **asterisk appended to the integer degrees**: `Text_RightPadInteger((int)deg)` then `String_PushBack('*')` — no degree glyph | `0x140151921`, `0x14015192a` |
| C8 | row 11 "arrowhead via HGE vtable `+0x2c8`" | `+0x2c8` is used **three** times in RULER2 and twice in DEVIDER2; it is a line draw, and the arrowhead is the third segment | `0x1401516d6`, `0x1401517b5`, `0x1401517f6` |
| C9 | row 12 "copy-paste of RULER2 with an additional `Gfx_DrawCircleClipped`" | the circle's radius is an **integer** (`(int)sqrt(...)`) and the call passes `R9B=0`, while row 13 passes `R9B=1` — the `R9` flag is per-call, not constant | `0x140151da6`, `0x140151e07` |
| C10 | row 15 "toggles sprite visibility based on `teleRadar`" | it toggles the **master node's second sprite** *and* the element's first sprite; the reset write is `player+0x444 = 0` | `0x140152992`, `0x1401529ac`, `0x1401529d4` |
| C11 | row 14 "profile parts list (`field100_0x530`)" | there is **no `+0x530` access** anywhere in the branch; the parts list is `profile+0x568` (read twice) reached through `ALL_PARTS` (`0x143a139f0`) | `0x14015232a`, `0x140152343` |
| C12 | row 14 "`%i km` / `%2.1f hr` in `VCR_12`" | fonts are case-sensitive strings; the missile branch loads **`"VCR_12"` (`0x140366240`)**, whereas rows 4/5 use lowercase `"vcr_12"` (`0x1403661b0`) | `0x1401527e8` vs `0x140150578` |
| C13 | row 2 "a count/label at bottom-left" | the second label is offset from the element by `−36` px in x and `+26` px in y; "bottom-left" is a fair description but the offsets are these, not a corner anchor | `0x14014fc0a`–`0x14014fc30` |
| C14 | doc §2.A "`param_1[1].*` is the GUI extension" | true, and since the maintainer's retype it also prints that way; `param_1[1].field11_0x180` == `element+0xbc0` exactly, because `Body` is `0xa40` bytes and `GUI` starts there | `0x14014f435`, `0x14014f9a6` |
| C15 | `Zoom_LEVEL == 1` gate "only draws when `ZOOM_LEVEL == 1`" | correct; the exact test is `CMP dword [0x1403c11cc],1 / JNZ epilogue` after the target null-check | `0x1401503ca`–`0x1401503d1` |

## 4. Helpers and ABI used by these rows

All argument positions follow Microsoft x64 (arg 5+ at `[rsp+0x20]`, …). Signatures below were
reconstructed from the call sites in this function and from the four small helpers that were
decompiled.

| helper | address | arguments as used | side effects that matter in a render pass |
|---|---|---|---|
| `Get_Profile?` | `0x140292a90` | none → `Profile*` in RAX | none; the profile pointer is the source of `alert (+0x2f8)`, `endrace (+0x2e8)`, `parts (+0x568)` |
| `CreateTriggerVal` | `0x14005c0b0` | `(profile+0x3f0, EscadraName* out, EscadraName* key)` → node; value read at `+0x30` | allocates the out string (freed by the caller) |
| `Gfx_DrawArcRing` | `0x14024af20` | `(Vec2* centre, f32 innerR, f32 outerR, f32 startAng, f32 endAng, u32 rgb, f32 step, f32 a0, f32 a1, char screenSpace)` — 6 args on the stack from `[rsp+0x20]` | builds a quad strip and submits through **HGE vtable `+0x2e0`**; when `screenSpace==0` it applies `TARGET_SCREEN`/shake/`ZOOM_LEVEL` and it always adds the pan globals `0x14801fd10`/`0x14801fd14`; so `screenSpace=1` means "already screen coordinates" |
| `Math_OscillateSin` | `0x140265990` | `(f32 rateRadPerSec, f32 low, f32 high, f32 phase)` → f32 | pure, but the phase is **wall clock** (`_Xtime_get_ticks`), so the value is not frame-deterministic — do not use it as a test oracle |
| `Gfx_LerpColour4ByTimeOfDay` | `0x1402161e0` | `(float* out, float* c0, float* c1, float* c2, float* c3)` → out | reads `TIME_OF_DAY?` (`0x143a119d0`) and `profile->endrace`; forces `t = 22.0` when `endrace != 0`; no global writes. Five arguments, the fifth on the stack |
| `Gfx_DrawAxisArrow` | `0x14024a090` | `(Vec2 from, Vec2 to, f32 width, f32 height, f32 colour, u32 ?, u32 style, char flag, f32 alpha)`; width/height in `XMM2`/`XMM3` | emits two `Gfx_DrawWorldLine` calls; both points are by value in `RCX`/`RDX` |
| `Gfx_DrawCircleClipped` | `0x140244b00` | `(Vec2* centre, f32 radius, u32 argb, bool flag, byte, int 3, int n, Vec2* clipA, Vec2* clipB)` (see `03-signatures-and-call-sites.md`) | dereferences both clip pointers without a null check; rows 11/12/13 all pass `±FLT_MAX` locals. The `R9B` flag is `1` in row 13 and `0` in row 12 — meaning **not read** |
| `Gui_DrawScaledShape` | `0x140052070` | `(Body* body, f32 width, f32 height, int sides)`; row 5 passes `150.0 / 50.0 / 4` and `150.0 / 70.0 / 4` | builds an ellipse mesh and calls body vtable `+0x1f8` |
| `Map_RegisterObjectRect` | `0x140056310` | not read in detail; called with a rect built from the projected points (rows 11, 12) | mutates a global registry during a render pass — it is the correct hook if you need a marker's screen rect |
| `Game_TogglePauseForActiveProfile` | `0x140244ae0` | none | `Hud_DrawPauseOverlay(profile, 1)`; **row 7 mutates game state from the draw pass**, so drawing that element is not idempotent |
| `Editor_FitZoomToCreature` / `Editor_UndoZoom` | `0x1400c09e0` / `0x1400da830` | `(int 1)` / none | change the camera zoom for the duration of the body; row 6 always restores it, so a mod that skips the tail leaves the zoom fitted |
| `Gfx_QuadPositionFromExtents` | `0x1401725c0` | `(GfxQuad* quad, f32 x, f32 y)` | used as the "draw sprite at" call in rows 3, 4, 5, 15; whether it submits or only positions+submits internally is **not read** |
| `Sprite_LoadByNameAndSetFields` | `0x14021b0a0` | `(name, …)` → `GfxQuad*`; used to fill the cached bar/coin globals | allocates and caches; the cache is the `0x1439e8050`-family globals |
| `ResManager_GetAnimation` | `0x140170230` | `([0x143a119e8], name)` → quad | fills `DAT_1439e8050` (`coin_small_01`) |
| `Font_SetupByName` | `0x1401a8710` | `(char* name, f32 scale in XMM1, int R8D, int R9D)` → font | sets the current font used by the following text calls — order matters inside a body |
| `Text_DrawSingleLineFormat` | `0x14016f290` | `(font, int x in EDX, int y in R8D, u32 argb in R9D, int mode=2, char* text on stack)` | immediate draw; mode 2 in every call read |
| `Text_DrawRotatedLabel` | `0x14016eb40` | `(font, x XMM1, y XMM2, argb R9D, …4 stack slots incl. the text pointer)` | immediate draw |
| `Font_SetColor` | `0x14016f120` | `(font, u32 argb)` | mutates the font record's colour |
| `Color_SetAlpha` | `0x1400494b0` | `(u32 argb, f32 alpha)` → u32 | pure |
| `Property_SetFloat` | `0x1400a0010` | `(propertyNode, float* value)` | writes a shader property; rows 1 mutes `(0x143a13a20)+0x1c0` for the ring and restores 1.0 |
| `Gui_LookupStringByKey` | `0x1401ae090` | `(EscadraName* out, char* key)` | allocates the out string; key is a literal (`ALERT_HINT*`, `HR`) |
| `CopyString` / `CopyEscadraName` | `0x1400056e0` / `0x140004d90` | `(EscadraName* dst, const char* / EscadraName* src)` | allocates; `String_Tidy` (`0x140006d70`) frees the temporaries |
| `String_SplitAtFirstMatch` | `0x1400a39e0` | `(out, in, char* sep)` | used with `" "` for the two-line labels |
| `String_ConcatCStrIntoResult` | `0x1400115e0` | `(out, char*)` | row 10 formats `"%2.1f "` then appends `"HR"` |
| `Gfx_DrawSolidRect` | `0x14024a900` | not read | filled rect; used for the loot bar and the callout plate |
| `Gui_FindElements` | `0x1401a9210` | `(char* identifier)` → `CVec<GUI>` on the stack | allocates a vector the caller must free (`0x1403340d0` at `0x140152576`); row 14 |
| `Escadra_CreateTexture248` | `0x1400f48c0` | `(Escadra*, int, Vec2*?)` | creates/returns a quad for the radar sweep texture; row 15 |

## 5. Confirmed / uncertain

Confirmed `[code]`:

1. Rows 1–15 all dispatch through `memcmp(0x14033659a)` with the literals listed in §2; the
   fifteen names in the input document are correct.
2. Body entries are the fall-throughs listed in §2. Row 7 is the smallest (2 instructions);
   rows 9 (`0x1401512e7`–`0x14015142a`) and 10 (`0x1401514aa`–`0x1401515d1`) are also short.
3. Row 7 (`MAP_CHART`) performs **no drawing** — it only toggles pause.
4. `element+0x95c/+0x960` is the screen position, `+0x98c` the inherited opacity (read once),
   `+0x90c` the z (written once, `1.3`), `+0x118` the sprite RGBA (two writes), `+0xbc0` the
   target pointer. All match the input document.
5. `Gfx_DrawArcRing`, `Math_OscillateSin`, `Gfx_LerpColour4ByTimeOfDay`, `Gfx_DrawAxisArrow`
   and `Game_TogglePauseForActiveProfile` signatures/behaviours as in §4.
6. `Gfx_LerpColour4ByTimeOfDay` itself clamps `TIME_OF_DAY` to `22.0` when
   `profile->endrace != 0`; `MAP_MAP` replicates that with `profile+0x2e8`, so `+0x2e8` is
   `endrace`.
7. Rows 11/12 register a rect with `Map_RegisterObjectRect`; row 13 does not.
8. Row 15 writes sprite opacity at `Sprite+0x128`, not a "visibility" flag.

Uncertain / not read:

* `element+0x964` — a second `Vec2` used as the arc-ring centre; its meaning is not read.
* `element+0xc04` (int argument of the row-13 circle) and the `R9` flag of
  `Gfx_DrawCircleClipped` (`1` in row 13, `0` in row 12).
* `element+0x9e0` — byte that switches the ruler/divider line colour from white to black.
* `Gfx_QuadPositionFromExtents` — whether it submits the quad or only positions it.
* `Gfx_DrawSolidRect` and `Map_RegisterObjectRect` argument lists.
* Which of `player+0x4d0` / `+0x444` / `+0x44c` / `+0x450` are `teleRadar`, `radarMode`,
  sector angle and `radarSectorOn`; only the use pattern was read.
* Rows 11/12's callout rect geometry beyond "`Gfx_DrawLineClippedToRect` + `Gfx_DrawSolidRect`
  + `%2.1f hr ago`".
* Row 1's exact angular normalisation (the ±π folds at `0x14014f5ab`–`0x14014f635`); the
  "one 12-hour turn" reading fits every branch but was not proven algebraically.

## 6. Remaining questions

1. What does `element+0x964` hold, and why is the arc ring centred there rather than at
   `+0x95c`? (Both are written by `Body_UpdateRenderTransform`-adjacent code? Not checked.)
2. Field reuse at `+0xc00`: row 13 treats it as ARGB, the `BRM_*` branch compares it with an
   int. Which identifiers own which meaning?
3. Row 5 rewrites `element+0xab8` and calls `GUI::Load` every frame. Is that what native code
   relies on, or an accidental per-frame re-resolve that a mod could avoid?
4. Row 7's pause toggle inside a draw call: is it reached once per frame or once per element
   draw call? (Callers of the element's draw virtual were not traced here.)
5. The semantics of `target+0x3dc` (the divisor in row 4's `3600.0/target+0x3dc` pulse gate).
