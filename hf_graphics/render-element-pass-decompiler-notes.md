[Index](README.md) · [GUI_ClickFunc](click-func.md) · [Element-pass findings](../docs/findings/gui-render/05-gui-render-element-pass.md)

Filed **2026-12-11** from the maintainer's `gui_renderelementpass_re_notes.md`
(workspace root, 2026-12-09). It explains how to read the 30-branch dispatcher
in the decompiler; the per-branch audit with addresses from the live program is
[05-gui-render-element-pass.md](../docs/findings/gui-render/05-gui-render-element-pass.md)
and [element-pass-dispatch.md](../docs/findings/gui-render/element-pass-dispatch.md).
Where this page and those disagree, the dated Ghidra record wins.

# `Gui_RenderElementPass`: reading the decompiler output

## 1. Executive Summary
`Gui_RenderElementPass(Body *param_1)` is a monolithic, string-dispatched UI rendering function called from `Gui_DrawElement` (`0x14012e7e0`, GUI vtable `+0x350`).

Rather than using virtual overrides on `GUI` subclasses, the function checks the element's `CODE_GUI` flag, reads the element's name (`std::string` located immediately past `sizeof(Body)`), and dispatches through a **30-branch `if / else if` chain**.

Because MSVC aggressively inlined `std::string` (SSO), `std::vector`, and `std::list` operations across all 30 branches into one stack frame, the function ballooned to ~250 stack variables and caused Ghidra's type propagation algorithm to fail to settle.

---

## 2. Decoding the Decompiler Noise

Before reading any branch, mentally filter out these five recurring MSVC/Ghidra artifacts:

### A. `param_1` Type Mismatch (`Body *` vs `GUI *`)
`param_1` is typed as `Body *`, but the function immediately guards on `((param_1->base).base.code & CODE_GUI) == CODE_GUI`. Because `GUI` inherits from `Body`, every access to `param_1[1].*` is actually reading **subclass fields of `GUI`** at `sizeof(Body) + offset`.
* `pBVar51 = param_1 + 1` is the `std::string` element name/type identifier at the start of the `GUI` subclass extension.
* `*(float *)(param_1->field159_0x949 + 0x13)` and `+ 0x17` are the element's **screen-space `x` and `y` coordinates** (a `Vec2` at `Body + 0x95c`).
* `*(float *)(param_1->field159_0x949 + 0x43)` is the element's **opacity/alpha** (`Body + 0x98c`, range `0.0f`–`1.0f`).

### B. Inlined MSVC `std::string` (Small String Optimization)
MSVC's `std::string` is 32 bytes (`0x20`):
* `+0x00`: `union { char buf[16]; char* ptr; }`
* `+0x10`: `size_t length`
* `+0x18`: `size_t capacity` (default `0xf` = 15)

Whenever you see:
```c
if (0xf < capacity) { ptr = *(char **)ptr; }
```
that is just `str.c_str()`. Whenever you see:
```c
if (0xf < capacity) {
  if ((0xfff < capacity + 1) && (...)) { _invalid_parameter_noinfo_noreturn(); }
  free(ptr);
}
```
that is just `std::string::~basic_string()` with MSVC's `_Deallocate` big-allocation alignment check (`>= 4096` bytes). You can mentally collapse all of these blocks to `// ~string()`.

### C. `char *******` and `CONCAT71`
Because Ghidra's type propagation timed out, several `std::string` stack locals (`local_938`, `local_918`, `local_8d8`) got typed as `char *******`. They are ordinary 32-byte `std::string` objects. `CONCAT71(var._1_7_, var[0])` is Ghidra reconstructing a 64-bit pointer from the SSO `char[16]` union.

### D. The Highlighted-Element Check
You will see this exact pattern repeated in `LOOT_BUTTON`, `MAPMARK_RULER2`, and `MAPMARK_DEVIDER2`:
```c
lVar45 = SUB168(SEXT816(-0x7777777777777777) * SEXT816(DAT_1439e9390 - DAT_1439e9388), 8)
         + (DAT_1439e9390 - DAT_1439e9388);
if ((lVar45 >> 7 != lVar45 >> 0x3f) && (g_pHighlightedGuiElement == param_1))
```
This is compiler-optimized signed division of `(vec.end - vec.begin)` by element stride (`0xf0` / 240 bytes) checking `size != 0` on a global vector (`DAT_1439e9388`..`DAT_1439e9390`), followed by checking whether `param_1` is the currently hovered/highlighted GUI element.

### E. `_Init_thread_header` / `_Init_thread_footer`
In the `END_BRIEFING_TRAJ` branch, there are 14 consecutive TLS guard blocks checking `_tls_index` and calling `_Init_thread_header` / `atexit`. These are standard C++11 thread-safe `static` local variables declared inside that `if` branch.

---

## 3. Complete Branch-by-Branch Dispatch Map

The function dispatches on `this->name` (stored at `param_1 + 1`). Note that three branches (`MAPMODE_CLOCK_HR`, `EDC_TEST_DIF`, and `END_BRIEFING_TRAJ`) are **inverted** in the decompiled `if` structure—their bodies appear further down in the function.

| # | Element Name | Purpose & Rendering Behavior | Notable Side Effects / Globals |
|---|---|---|---|
| 1 | `MAPMODE_CLOCK_HR` *(body at bottom)* | Draws an alert arc ring (`Gfx_DrawArcRing`) and 3 pulsing hint strings (`ALERT_HINT1`, `ALERT_HINT2`, `ALERT_HINT3`) when `profile->alert != 0` and `"TUTORIAL"` trigger is `0`. | Mutates shader param `*(DAT_143a13a20 + 0x1c0)` to `0.0` before drawing and `1.0` after. |
| 2 | `SHIPDESC_MODULE` | Draws module name (split into 1–2 lines via `String_SplitAtFirstMatch` on `DAT_140352a18`) using `flash_large_shadow`, plus a count/label at bottom-left unless the string is `"1"`. | Pure render. |
| 3 | `INV_SLOT` | Renders an inventory slot's item name (localized from `oid` or `logicS1`), price (`"$"` if not blueprint and in current location) OR repair cost (`" PARTS"` if blueprint), stack count, and contamination icon (`DAT_14800eba0`). | Reads `param_1[1].field11_0x180` as target `Body*`. Respects `IsInEditor`, `LOAD_CONSTRUCTOR_OR_EDITOR`. |
| 4 | `LOOT_BOX` | Only draws when `ZOOM_LEVEL == 1`. Applies lens distortion, draws wrapped label (`vcr_12`), draws coin icons (`coin_small_01`, 1 per 1000 value), draws progress bar (`loot_bar`) with blinking color when timer is low, and draws an axis arrow from world position to GUI element. | Lazy-loads `DAT_1439e8050` (`coin_small_01`) and `DAT_1439e8058` (`loot_bar`). |
| 5 | `LOOT_BUTTON` | Scans linked list at `param_1[1].field11_0x180 + 0x100` for an active item (`logicI1 != 0`). If none: draws `logicS1` and sets background sprite to `gui_red_opaq` (height `50.0`). If found: draws split item name, progress bar (`loot_bar` / `DAT_1439e8060`), and sets background to `gui_hud_opaq` (height `70.0`). Calls `Gui_DrawScaledShape` and vtable `[2].field1_0x8`. | Mutates `param_1[1].base.m_id` string every frame. |
| 6 | `DESC_MAIN` | Draws an axis arrow (`Gfx_DrawAxisArrow`) connecting target object (`field11_0x180`) to this GUI element while temporarily fitting editor zoom. | Calls `Editor_FitZoomToCreature(1)` / `Editor_UndoZoom()`. |
| 7 | `MAP_CHART` | Calls `Game_TogglePauseForActiveProfile()` and returns. | **Pure state mutation** inside render pass. |
| 8 | `MAP_MAP` | Computes a 4-stop time-of-day color ramp (`0xff627890`, `0xffff8b51`, `0xffffffff`, `0xffbb828b`) using `TIME_OF_DAY?` (clamped to `22.0` if `profile->endrace != 0`), scales by `DAT_1403bd68c` (`0.85`–`1.0` depending on `DAT_147fc6fd1`), writes RGBA to all `param_1->sprites`, and sets `param_1->z = 1.3`. | Mutates global `DAT_1403bd68c` and `param_1->z`. |
| 9 | `MAP_SKY`, `MAP_SKY2`, `MAP_SKY3` | Same 4-stop time-of-day ramp as `MAP_MAP`, but delegates interpolation to `Gfx_LerpColour4ByTimeOfDay` and uses `MAP_SKY_BRIGHTNESS` (`0x1403bd690`, `0.85`–`1.0`). Writes color to all `param_1->sprites` at `+0x118`. | Mutates global `MAP_SKY_BRIGHTNESS`. |
| 10 | `MAPMARK_MARK`, `MAPMARK_RULER1`, `MAPMARK_DEVIDER1` | If `hourCount? - param_1[1].joints > 0.1`, draws elapsed time formatted as `"%2.1f "` + localized `"HR"` in `vcr_14` below the marker (`+12.0` or `+26.0` Y). | Pure render. |
| 11 | `MAPMARK_RULER2` | Projects both `param_1` and linked anchor (`field11_0x180`) to screen, draws ruler line + arrowhead via `HGE` vtable `+0x2c8`, draws distance (`"%i km"`) and bearing (`<deg>*`) in `vcr_14`. If highlighted, draws a callout tooltip box (`vcr_21`). | Registers rect with `Map_RegisterObjectRect`. |
| 12 | `MAPMARK_DEVIDER2` | Copy-paste of `MAPMARK_RULER2`, with an additional `Gfx_DrawCircleClipped` call around the anchor point (compass/divider circle). | Registers rect with `Map_RegisterObjectRect`. |
| 13 | `BRIEFING_CIRCLE` | Draws a clipped circle at the element's screen position and an optional label (`vcr_14`) positioned above the circle radius. | Pure render. |
| 14 | `MISSILE_MARK` | Computes min launched range/speed across either active missile switches (`MAPMODE_MISSILE_SW`) or profile parts list (`field100_0x530`), colors red (`0xffff0000`) if out of range or white (`0xffffffff`) if in range, draws range circle, trajectory line + arrow, and `"%i km"` / `"%2.1f hr"` in `VCR_12`. | Allocates/frees temp `CVec<GUI>` via `Gui_FindElements`. |
| 15 | `MAPMODE_RADAR_DISPLAY` | Toggles sprite visibility based on `PLAYER_ESCADRA?->teleRadar`, renders radar texture (`Escadra_CreateTexture248`) at `-128, -128`, and draws two sector boundary lines if `radarSectorOn != 0`. | Resets `PLAYER_ESCADRA?->radarMode = 0` when `teleRadar == 0.0`. |
| 16 | `MAPMODE_IRST_SCOPE` | Toggles master node sprite alpha based on `PLAYER_ESCADRA?->teleIrst == 0.0` and calls `adjustPitchForShip?()`. | Mutates master node float at `+0x128`. |
| 17 | `MAPMODE_IRST_WATERFALL` | Renders IRST waterfall texture (`ShipCard_InitTextOverlays`) scaled `0.703125 x 0.625`, then draws red degree tick marks and labels (`flash_large_shadow`) along the bottom (`180px` wide) plus a center indicator line. | Pure render. |
| 18 | `MAPMODE_ELINT_PNL` | Sets sprite `[1]` alpha to `(teleElint == 0.0)` and sprite `[2]` alpha to `(teleJammer == 0.0)`. | Mutates sprite fields. |
| 19 | `MAPMODE_ELINT_LIGHTS` | Only runs if `PLAYER_ESCADRA?->teleElint != 0` and `RADIO_PANEL` is closed. Builds a temporary linked list of enemy fleets, grades ELINT threat (`Fleet_ElintGrade`), merge-sorts them, bins bearings into 12 clock sectors, blinks directional lights (`DAT_14800ec10`[12]), draws up to 5 signal strength bars (`DAT_14800ec08`), blinks danger lights (`DAT_14800ec78`, `DAT_14800ec70`), and plays `alarm_small_07` SFX. | **Heavy per-frame allocation** (`AllocArrayStride24` list + merge sort) and **audio playback** (`DAT_1439e8068` edge-trigger). |
| 20 | `RADIO_ENIGMA` | Smoothly interpolates sprite rotation (`pIVar4[1].classname.length`) toward target angle based on `param_1[1].meta` and `Localization_FindNoteMiniPanelEntry()`. | Mutates sprite rotation every frame. |
| 21 | `EDC_TEST_DIF` *(body at bottom of else)* | Draws `"DIFFICULTY <N>"` in `dinpro_30_black` (`0xff656857`) using vtable `[0xb].SomethingWithProperties`. | Pure render. |
| 22 | `TARKHAN_HELP` | Computes a tapered pointer triangle from element screen position to `(logicF4, field81_0x3e0)` and renders it directly via `HGE` vtable `+0x2d0` (`Gfx_RenderTriple`). | Pure render. |
| 23 | `SUBSYSTEM` | Tracks a ship subsystem (`field11_0x180`). If destroyed/null, self-destructs via vtable `[1].field1_0x8`. Otherwise updates its own position via `setXposYpos`, draws a callout line, and renders up to 5 text lines (`vcr_14`, yellow if selected in `DAT_1403eef78 + 0xbc0`). | Can destroy itself; mutates own position. |
| 24 | `TITLE_FRAME` | If `DAT_143a1193c != 0`, draws `"CAMERA_FOLLOW"` (`vcr_14`) at top-left of the `550x550` center frame. | Pure render. |
| 25 | `TITLE_COUNTER` | Increments timer at `param_1[1].material + 4` by `time_related_global?`, formats `"RF# 84344 DD:HH:MM:SS"` into `param_1[1].field46_0x25a + 0xe`, and calls `safeSetBodyPosition(param_1, 0.0, 225.0)`. | Mutates timer, string buffer, and position. |
| 26 | `TITLE_MARK` | Queries all `TITLE_MARK` elements via `Gui_FindElements`. If timer > 0, draws a white line to the first other `TITLE_MARK` within `200px` and counts down timer; when timer hits `0`, resets to `-1.0` cooldown, then back to `0.5`. | Per-frame `Gui_FindElements` allocation; mutates timer. |
| 27 | `BRIEFING_COUNTER` | Almost identical to `TITLE_COUNTER` (increments by `frame_time?`, formats `"RF# 84344 DD:HH:MM:SS"`), plus updates `DAT_1403c0e60` from `HGE` vtable `+0x110` if `> 0.98`. | Mutates timer, string buffer, and `DAT_1403c0e60`. |
| 28 | `END_BRIEFING_TRAJ` *(inverted `if`)* | **Full 2-stage ballistic missile trajectory simulator** (planet radius `6370.0`, gravity `9.8`, atmospheric drag, stage 1 fuel `10370.0`, stage 2 fuel `5250.0`, burn rate `80.515465`). Resets when `param_1[1].meta != 0`. Separates stage 1 when `DAT_1439e8094 == 0.0`, simulates both stages independently, records trail points every `>10.0` units, draws trajectory polylines, telemetry callouts (`dinpro_30_reg` / `vcr_21`), radar-detection warning lines, and impact shockwave circle (`DAT_1439e8104`). | **14 `static` locals** (`DAT_1439e8070`–`DAT_1439e821c`). Full physics step runs inside render pass. |
| 29 | `TUTORIAL_CORE_ESC_ALARM` | If `logicF1 != 0`, draws blinking green flash (`renderGuiFlashes?`). If `PLAYER_ESCADRA? != null`, draws yellow detection range circle (`Gfx_DrawCircleClipped`) and, at `ZOOM_LEVEL == 2`, draws localized `"DETECTION_RANGE"` label (`vcr_21`). | Pure render. |
| 30 | `FUEL_BUY_MAP` | Renders a mini-map of all discovered locations within `2240.0` units of `PLAYER_ESCADRA?`, draws route lines (`Gfx_DrawWorldLine`), location names + `"FUEL STORAGE"` tags (`dinpro_10_med`), player cross, fuel range circle, and `"FUEL TANKS <N>%"` (`dinpro_16_med`). | Pure render. |

---

## 4. Key Globals & Static Variables Reference

| Address / Symbol | Type (Inferred) | Used In | Notes |
|---|---|---|---|
| `DAT_1403bd68c` | `float` | `MAP_MAP` | Brightness scalar (`0.85`–`1.0`), ramps at `frame_time / 5.0` based on `DAT_147fc6fd1`. |
| `MAP_SKY_BRIGHTNESS` (`0x1403bd690`) | `float` | `MAP_SKY*` | Same brightness scalar for sky layers. |
| `DAT_1439e8050` | `GfxQuad*` | `LOOT_BOX` | Cached `coin_small_01` sprite. |
| `DAT_1439e8058` | `GfxQuad*` | `LOOT_BOX` | Cached `loot_bar` sprite. |
| `DAT_1439e8060` | `GfxQuad*` | `LOOT_BUTTON` | Cached `loot_bar` sprite. |
| `DAT_1439e8068` | `bool` | `MAPMODE_ELINT_LIGHTS` | Previous blink state (edge detector for `alarm_small_07` SFX). |
| `DAT_1439e8070`–`DAT_1439e812c` | `static` struct | `END_BRIEFING_TRAJ` | Stage 2 / primary missile state (pos, vel, fuel, trail vector, telemetry rect, impact radius). |
| `DAT_1439e8130`–`DAT_1439e821c` | `static` struct | `END_BRIEFING_TRAJ` | Stage 1 booster state (pos, vel, trail vector, telemetry rect, sample timer `DAT_1439e821c`). |
| `g_pHighlightedGuiElement` | `Body*` / `GUI*` | `LOOT_BUTTON`, `MAPMARK_*` | Currently hovered GUI element. |

---

## 5. Actionable Ghidra Cleanup Checklist

If you want to make this function actually settle and read cleanly in Ghidra:

1. **Fix `param_1`'s type:** Change `param_1` from `Body *` to `GUI *` (after ensuring `GUI` inherits/embeds `Body` at `+0x0`). This will immediately eliminate all the `param_1[1].*` array-indexing noise and expose real field names.
2. **Apply `std::string` / `EscadraName` consistently:** Retype the mis-propagated `char *******` locals (`local_938`, `local_918`, `local_8d8`) and `Char16CharP` locals to your `std::string` struct type.
3. **Define `Vec2` at `Body + 0x95c`:** Replacing `*(float *)(param_1->field159_0x949 + 0x13)` and `+ 0x17` with `param_1->screenPos.x` / `.y` will clean up almost every branch.
4. **Ignore `END_BRIEFING_TRAJ` unless you need it:** That single branch accounts for ~35% of the function's CFG complexity and 14 TLS-guarded statics. If you are only patching HUD/map elements, you can safely skip `0x140154xxx`–`0x140156xxx`.