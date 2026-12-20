# Landing ship-selection and ESC: native visibility state (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date 2026-12-09.
Read-only.

Scope: the native state that replaces the map screen on the landing ship-selection screen,
and the native state that keeps it drawn but dimmed under the ESC menu. CCU's overlay
currently stays on the landing screen and vanishes under ESC.

Status: **complete for the native predicates**; the CCU-side input that flips `map_ready()`
under ESC is analysed from code but not proven in a run (see §7).

Tags: `[code]` read in Ghidra, `[game]` observed/logged, `[guess]`.

## 1. The two answers

Both transitions are about **who covers the map**, not about the map shutting down. In both
cases the strategic-map GUI is still built, active (`+0x48 == 2`) and drawn; the game only
puts something above it.

| transition | what the game does to the map | native predicate |
|---|---|---|
| landing ship selection ("choose ships to land in docks") | map GUI unchanged, covered by a full-screen stage-`0x44` `BLACK` element built for the screen | `prelanding_panel_up()` = a `PRELANDING_*` element exists and is active at stage `0x44`, and/or the `BLACK` singleton `0x143a13b08` is alive with `+0x8d8 == 0x44` |
| ESC menu | map GUI unchanged, black `QUIT_BLACK` at stage `0x45` (opacity 0.3) plus the mode-1 screen-shade post-process | `quit_menu_up()` = `QUIT_BLACK` element active, or the flag `0x147fc6fcd != 0` |

Recommended CCU gate:

```text
hide                       if prelanding_panel_up() || !cockpit_panels_present()
draw at M11 (not hide)     if quit_menu_up()      // M11 is before the shade pass: the game dims it
```

`cockpit_panels_present()` is already CCU's `COCKPIT_BUILT` (`MAPMODE_INSTRUMENTS` /
`MAPMODE_FLEET` in the registry). It is what covers the *landed city* screen, where the whole
map GUI really is destroyed (§4).

## 2. What was read

| address | function | method | result |
|---|---|---|---|
| `0x1401dbdc0` | `Landing_BuildPrelandingPanel` | decompile | builds `PRELANDING_TXT`, `_TXT_HINT`, `_MINIFIG`, `_DESCRIPTION`, `_OK`, `_CANCEL` + `BLACK`, all stage `0x44` |
| `0x140040491` | `creatureLogic` (call site) | disassembly window | the only caller; guarded on the player creature's `+0x461 == 0` and `+0x368 == 0` |
| `0x1401dd500` | `Landing_BuildFrame` | decompile | `LANDING_FRAME` stage `0x41`, `LANDING_RADIATION`, `LANDING_DOOR`, link `0x143a13bc8` |
| `0x1402be259`, `0x1402c083e` | mission script (no function) | disassembly | build `LANDING_FRAME`; set `MAP_ZOOM_MODE = 2`, `0x147fc6fc4 = 3`, `0x143a11961 = 1` |
| `0x140223ef0` | `Hud_CloseLandMode` | decompile | destroys `LANDMODE_`, `SHIPDESC_MAIN`, `HIRE_FUNDS`; clears `0x143a11922`, `0x147fc6fc8` |
| `0x1402109d0` | `Hud_ShowLandModePrompt` | decompile | same destroy set; land-mode flags |
| `0x1401ecb10` | `Gui_BuildQuitMenu` | decompile + disassembly | builds `QUIT_BLACK` (stage `0x45`, opacity 0.3, black mesh, focusable) + `QUIT_*`; sets shade mode 1 and its five scalars; sets `0x147fc6fcd = 1` |
| `0x140243530` | `Menu_SetupQuitScreen` | decompile | copies `QUIT_BLACK`'s fields back into the shade globals, destroys `QUIT*`, clears `0x147fc6fcd` |
| `0x1402566c0` | `Gui_SetScreenShade` | decompile | the shared shade setter (mode, link, four scalars) |
| `0x14030d299`..`0x14030d2cf` | `VideoTask_RenderMapScene` abort test | disassembly | the game's own "shade is up" predicate; jumps to `0x14030dab5`, i.e. past the rest of loop 1, to M11 |
| `0x14030db31`..`0x14030ddcc` | shade pass | disassembly | mode 2 = six-param shader, mode 1 = full-screen two-quad pass |
| `0x1401a68d0` | `Gui_CreateOverlayElement` | decompile | `QUIT_*` buttons: stage `0x45`, parented to the cursor body |
| `0x14012d370` | `GuiElement_HandleMouseButton` | decompile | the only non-compass caller of `Gui_SetActiveElement`; needs `+0xca2` (drag capture) |
| `0x14025f1f0`, `0x14024c660` | `Gui_SetActiveElement`, `Gui_ClearActiveElement` | decompile | `ACTIVE_DIALOG` is the drag-capture element, not a dialog flag |
| `0x140300c20` | `VideoTask_Dispatch` | decompile | the map renderer is chosen while `IS_IN_CAMPAIGN?` (`0x147fc6fd0`) is set |
| — | CCU `map_overlay.rs` v0.3.59 vs v0.3.60 | `git show` | v0.3.59 = M11 only; v0.3.60 = stage detour + M11 fallback |

Not decompiled: `creatureLogic` (oversized), `buildLandingFrame`'s callers (not functions),
`Gui_RenderElementPass`.

## 3. The landing screen is two different screens

Three separate native GUIs are involved. Only the first one is the screenshot ("black screen,
yellow text, ship preview, knobs floating over it").

| # | screen | builder | elements | stage |
|---|---|---|---|---|
| 1 | **pre-landing / dock assignment** — "choose ships to land in docks" | `Landing_BuildPrelandingPanel` `0x1401dbdc0`, called from `creatureLogic` `0x140040491` | `PRELANDING_TXT`, `PRELANDING_TXT_HINT`, `PRELANDING_MINIFIG` (one per ship), `PRELANDING_DESCRIPTION`, `PRELANDING_OK`, `PRELANDING_CANCEL`, plus a full-screen `BLACK` | `0x44` |
| 2 | descent HUD (radiation gauge + dock doors) | `Landing_BuildFrame` `0x1401dd500`, called from the mission script at `0x1402be259` / `0x1402c083e` | `LANDING_FRAME`, child `LANDING_RADIATION`, child `LANDING_DOOR` | `0x41` |
| 3 | landed city / land mode | `Hud_ShowLandModePrompt` `0x1402109d0` and friends; torn down by `Hud_CloseLandMode` `0x140223ef0` | `LANDMODE_*`, `SHIPDESC_MAIN`, `HIRE_FUNDS`, `HOUSE_SUPPLIES` | — |

Screen 1 is the one in the bug report. Proof: the public GUI dumps (see §4) show
`PRELANDING_OK`/`PRELANDING_TXT`/`MINIFIG_NUMBER`/`BLACK` and **all** map elements active at the
same time; screens 2 and 3 do not co-exist with the map GUI in those dumps.

### 3.1 Screen 1: `Landing_BuildPrelandingPanel` `0x1401dbdc0`

Entry conditions (`creatureLogic` `0x140040440`..`0x14004048f`): the global player creature
`0x143a13eb0` is non-null, its map-mode byte `+0x461 == 0` and its landing value
`+0x368 == 0`. When the same check fails it calls `0x140263540` instead. That is the whole
"the player has touched down" test; no GUI state is consulted.

Field writes, read from the decompile:

```text
Gui_CreateBlackOverlay(1 /*fade*/, 0.5f delay, 0xff000000, 1.0f duration, 0 /*parent*/, 0x44 zOrder, 1 flag)   0x1401dbe7f
  -> the "BLACK" element: 1920x1080, stage 0x44, opacity 0 -> 1, logic 10000, meshRender 1, pure black
PRELANDING_TXT          stage +0x8d8 = 0x44   0x14036d198   (localised title; displayTextOnCreature_("SETUP_LANDING") at the end)
PRELANDING_TXT_HINT     stage = 0x44         0x14036d1a8   (only while trigger LANDING == 0)
PRELANDING_MINIFIG      stage = 0x44, focusable = 1, link = the creature   (Gui_BuildMinifigCard, one per fleet ship;
                        sprite "sign_landing", or "sign_indocks" when creature->m_incity != 0)
PRELANDING_DESCRIPTION  stage = 0x44         0x14036d1f0   (DAMAGE / EXPENDABLES / USVH / RADIATION rows, per ship)
PRELANDING_OK           stage = 0x44, align 2, opacity 0.3 or 1.0, focusable depends on the tutorial trigger
PRELANDING_CANCEL       stage = 0x44, align 2
```

The ship "preview" is the `PRELANDING_MINIFIG` row: one card per ship with the landing/docks
sign, sized and positioned by the fleet count, each followed by its description block. The
title and the rows are localised strings looked up by key, which is why "choose ships to land
in docks" is not in the executable.

Nothing in this function hides, deactivates or destroys any map element. It only creates.

### 3.2 Screen 2: `Landing_BuildFrame` `0x1401dd500`

One-shot, guarded by the link at `0x143a13bc8` (`+8` = node `0x143a13bd0`, initialised by
`InitGlobal_LandingFrameLink` `0x140003c36`). It builds `LANDING_FRAME` (12 chars, so it does
appear in a GUI dump *if* it exists) with:

```text
name        "LANDING_FRAME" (0x14036ec08)
stage       +0x8d8 = 0x41                               (end of the builder)
opacity     +0x8f8 = 1.0
focusable   +0xa38 = 0
logic       +0x3c4 = 0xdac (3500), logicActive +0x3c8 = 1, logicState +0x3cc = 9
shakeEnabled = 1
backgrounds "window_01", then sprite 1 "geiger_01", then sprite 1 "geiger_02"
children    LANDING_RADIATION (Gauge, 170x170, "geiger_arrow_01")
            LANDING_DOOR     ("door_01", "door_02", x = frame width, y = height/2 + 1000)
```

Callers `0x1402be259` / `0x1402c083e` are mission-script code (no function object), and they
set the GUI-init floats `0x148075ce8` / `0x148075cec` first, then after the call:

```text
0x1402be27f  0x1403c0e44 = [0x140352824]
0x1402be287  0x1403c11cc = 2          ; MAP_ZOOM_MODE = 2
0x1402be291  0x147fc6fc4 = 3          ; the map/scene selector
0x1402be321  0x143a11961 = 1          ; landing-visuals flag, read at 0x14030e317 in VideoTask_RenderMapScene
0x1402bec51  0x143a11961 = 0          ; later in the same script
```

`0x143a11961` is also set by `Battle_UpdateBackgrounds` and cleared by
`Gui_DestroyElementsWithPrefix`. It gates an extra block at the end of the map renderer, not
the map GUI.

`LANDING_FRAME` did not exist in any of the 23 dumps of the 2026-12-09 run, including the
landing sequence — so screen 2 is a scripted/cinematic landing, not the dock-assignment screen,
and it is **not** a usable gate for the reported symptom. (This also explains hf_ally v0.11.7:
a `LANDING_DOOR` gate never matched.)

### 3.3 The "landing in progress" global `0x147fc6fd4`

This is the flag `Gui_BuildQuitMenu` reads to add the `QUIT_CANCEL_LANDING` button
(`0x1401ecf6a`), i.e. the game's own "a landing is under way" state:

| address | value | writer |
|---|---|---|
| `0x1402bc67d` | `1` | mission script, in a loop over creatures testing `creature+0xb6d != 0` |
| `0x1402bff14` | `1` | mission script |
| `0x1402c2412` | `1` | `Screen_UpdateLevelSeria` |
| `0x1402bc5c5`, `0x1402bfe5c` | `0` | mission script |
| `0x140211467` | `0` | `City_EnterShipworks` |
| `0x140223e88` | `0` | `Creature_CreateEngineThrustEffects` |
| `0x140269298` | `0` | `tutorialFundsMusic` |
| `0x1402cbf1d` | `0` | `Level_ResetGlobalState` |

`0x147fc6fd4 != 0` is a legitimate "landing sequence running" predicate. It was **not**
verified against the pre-landing frame (no dump carries global values), so the element
predicate in §5 is preferred; this one is the cheap fallback.

## 4. What the GUI dumps prove

Log `Modloader/logs/Highfleet_2026-12-09_12-19-31.log`. The dumps list the `GUI_ELEMENTS`
registry with `act=` = `+0x48`. They prove presence and the state field, **not** stage,
opacity or draw order.

| dump | moment | elements | what changed |
|---|---|---|---|
| #2–#11 | map | 251 | baseline cockpit: `MAP_CHART`, `MAP_ESCADRA`, `MAP_LOCATION` x102, `MAP_MAP`, `MAP_SKY*`, `MAPMODE_FLEET`, `MAPMODE_IRST`, `MAPMODE_LAND`, `MAPMODE_RP`, `MAPMODE_SHADOW`, `MAPMODE_TERMO`, `MAPMODE_WIRES`, `MAPMODE_ASK` |
| #15 | click `LOOT_BOX` | 225 | still the full map |
| #16 | click `BLACK` | 228 | + `BLACK`, `MINIFIG_NUMBER`, `MSG`, `PRELANDING_OK`, `PRELANDING_TXT`, `PRELANDING_*` — **every map element still `act=2`** |
| #17 | click `PRELANDING_OK` | 227 | same, pre-landing screen accepted |
| #18 | click `HOUSE_SUPPLIES` | **4** | `HOUSE_SUPPLIES`, `LANDMODE_EXIT` x2, one long-named element. The whole map GUI is **gone** |
| #21 | click `MAP_LOCATION` | 218 | the map is back (new cockpit after take-off) |
| #22 | click `QUIT_WINDOWS` (inside ESC) | 223 | exactly #21 + `QUIT_BLACK`, `QUIT_CANCEL`, `QUIT_LOADGAME`, `QUIT_TITLE`, `QUIT_WINDOWS`; **no map element changed** |

Three facts follow directly:

1. **Pre-landing**: the map cockpit is alive and unchanged; the black screen is a cover.
2. **ESC**: the map cockpit is alive and unchanged; the menu only *adds* elements.
3. **Landed city** (`#18`): the cockpit is destroyed. That case CCU already handles through
   `COCKPIT_BUILT`, which is why only the pre-landing screen shows the bug.

## 5. Predicate 1 — "map screen replaced" (landing)

The map screen is **covered**, not replaced: `BLACK` (full-screen, stage `0x44`,
`Gui_CreateBlackOverlay` `0x1401ca120`) is drawn after the map panels (`0x3c`..`0x41`) and after
`LANDING_FRAME` (`0x41`), and under the pre-landing panel (also `0x44`, created after it).

Recommended native predicate:

```text
prelanding_panel_up() =
      element_active("PRELANDING_TXT")        # 14 chars, inline identifier, 0x14036d198
   || element_active("PRELANDING_OK")         # 13 chars, inline, 0x140364e18
   || black_cover_at_stage_0x44()             # *(u64*)0x143a13b08 != 0 && *(i32*)(elem+0x8d8) == 0x44
```

Both names are short enough for the inline `+0xa40` form, unlike `PRELANDING_TXT_HINT` (19),
`PRELANDING_MINIFIG` (18), `PRELANDING_CANCEL` (17) and `PRELANDING_DESCRIPTION` (21), which need
the capacity-`+0xa58` heap form.

- `element_active` is a plain `GUI_ELEMENTS` walk with the documented field rules: node stride
  `0x18` from `0x143a13ac8`, element at `+0x10`, count `0x143a13ad0`, identifier data `+0xa40`
  (inline only when capacity `+0xa58 <= 0xf`), state `+0x48` (require `>= 2`).
- `0x143a13b08` is the `BLACK` singleton payload (link object at `0x143a13b00`); the stage is
  `+0x8d8`. `0x44` is unique to this screen among the five
  `Gui_CreateBlackOverlay` callers: `Landing_BuildPrelandingPanel` passes `0x44`,
  `Camera_DeathCamFocus` `0x140251f09` and `Level_RetireHouse` `0x14020eaac`
  pass `0x45`, `BeginClear`/`BeginOpaque` `0x1402130e2`/`0x140213ff1` take the caller's stage.
- Do **not** gate on `LANDING_FRAME`/`LANDING_DOOR`: they belong to the scripted descent HUD
  (stage `0x41`) and were absent for the whole run.
- `0x147fc6fd4 != 0` is an acceptable cheap alternative (see §3.3), at the cost of one
  unverified assumption.

Reading it, with the registry layout of note 02:

```text
head    = *(u64*)0x143a13ac8          ; sentinel of the sorted list
count   = *(u32*)0x143a13ad0
node    = head
while node != head:
    elem = *(u64*)(node + 0x10)
    if elem != 0 and *(i32*)(elem + 0x48) >= 2:
        cap = *(u64*)(elem + 0xa58); len = *(u64*)(elem + 0xa50)
        if cap <= 0xf: data = elem + 0xa40 else: data = *(u64*)(elem + 0xa40)
        compare data/len against "PRELANDING_TXT"
    node = *(u64*)node
write  = *(usize*)0x143a13b08
if write != 0 and *(i32*)(write + 0x8d8) == 0x44: covered
```

`+0x48 >= 2`, never `!= 0`: `1` is the collector's transient state (02 §`+0x48`).

What a mod gets if it instead attaches the overlay to the map GUI natively (the N3 recipe): it
is drawn at the panel's own stage (`<= 0x41`), so the stage-`0x44` cover hides it with the
panels and no gate is needed. Only the seam draw (M11, after the whole stage loop) floats above
the cover — which is exactly the reported symptom.

## 6. Predicate 2 — "map drawn but dimmed" (ESC)

### 6.1 The ESC menu does not hide the map

`Gui_BuildQuitMenu(int mode)` `0x1401ecb10`:

1. Returns immediately if an active `QUIT_CANCEL` exists (0xb-length identifier compare over
   `GUI_ELEMENTS`) — the menu is a singleton.
2. Creates `QUIT_BLACK` and, from the disassembly:

```text
0x1401ecda6  +0x8d8 = 0x45                       stage
0x1401ecdb0  +0x8f8 = 0x3e99999a (0.3f)          opacity
0x1401ecdc6  +0x8ec = 1                          meshRender
0x1401ecdcd  +0x8f0 = 0xff000000                 meshColor (pure black)
0x1401ecdd7  +0xa38 = 1                          focusable
0x1401ecdde  +0xa3b = 1                          accepts the wheel (02 does not name this byte)
0x1401ecdf9  +0x3e4 = [0x143a1196c]              remembers the previous shade mode
0x1401ece1a  +0x3d0 = [0x1403c0e58]  0x1401ece2a  +0x3d4 = [0x1403c0e5c]
0x1401ece3a  +0x3d8 = [0x143a11970]  0x1401ece4a  +0x478 = [0x1403c12e8]
0x1401ece5a  +0x47c = [0x1403c12ec]              remembers the previous shade scalars
0x1401ece62  [0x143a1196c] = 1                   shade mode 1  <-- the "dialog over a live screen" mode
0x1401ece76  SetLink(0x143a159a8, QUIT_BLACK)    the link the render abort test reads
0x1401ece83  [0x1403c0e58] = 6.0                 (0x1403547f4)
0x1401ece93  [0x1403c0e5c] = 0.12                (0x140354690)
0x1401ece9b  [0x143a11970] = 0
0x1401eceae  [0x1403c12e8] = 0.5                 (immediate 0x3f000000)
0x1401eceb8  [0x1403c12ec] = 0.5
```

3. Creates the buttons through `Gui_CreateOverlayElement` `0x1401a68d0` — stage `0x45`, name
   `QUIT_CANCEL` / `QUIT_RESTART` / `QUIT_SAVEGAME` / `QUIT_LOADGAME` / `QUIT_TITLE` /
   `QUIT_WINDOWS` / `QUIT_CANCEL_LANDING` / `QUIT_TO_EDITOR`, parented to the cursor body
   `g_pHoveredGuiElement` (`0x1403c0d40`), i.e. they follow the pointer.
4. `Gui_ShowCursorTooltip("QUIT", "cursor_main", ...)`, `displayTextOnCreature_("QUIT")`, and
   `0x147fc6fcd = 1` at `0x1401ed3ad`.

The close path `Menu_SetupQuitScreen` `0x140243530` copies the remembered shade values back
into the six globals, `SetLink` the shade link to `QUIT_BLACK+0x498`, destroys every `QUIT*`
element and clears `0x147fc6fcd` (`0x14024375f`). So the menu is *added* on open and *removed* on
close; no map element is touched in either direction. `Gui_SetScreenShade` `0x1402566c0` is the
same write set, used by the other menu builders.

### 6.2 Where the dimming happens, and why M11 is inside it

```text
VideoTask_RenderMapScene 0x14030a6b0
  stage loop 1, stages 0x3c..0x45           0x14030d0e0..0x14030d2e2
    abort test at 0x14030d299..0x14030d2cf  -> 0x14030dab5 when the current body is the shade node
  M11 flush                                 0x14030dae4   <-- CCU draws here
  shade pass                                0x14030db31..0x14030ddcc
  stage loop 2 (resumes after the abort)    0x14030de15
```

The abort test is `[0x143a11968] != 0` **and** the shade-quad pointer **and**
`[0x143a159b0] != 0` **and** `(*((u32*)node+0x28) & 0x4000f) == 0x4000f` **and**
`node == [0x143a159b0]`. The animated amount `0x143a11968` is stepped in `UpdateZoom`
`0x14026b546`..`0x14026b57e`:

```text
mode = [0x143a1196c]
amount += 0.02 * 2.0   (0x04 per frame, 0x1403527e8 = 2.0)  when mode != 0
amount -= 0.02 * 2.0                                        when mode == 0
```

so it reaches 1.0 in about 25 frames (~0.4 s) after the menu opens; on the first frame after
`ESC` it is still 0 and loop 1 runs to the cursor.

The shade pass itself, read from the disassembly:

| mode | path | binding |
|---|---|---|
| `2` | `0x14030db40`..`0x14030dbe6` | six scalars into shader `[0x143a139d0]` params `+0x138`, `+0x140`, `+0x148`, `+0x150`, `+0x158`, `+0x160`: the animated amount, `0x1403c0e58`, `0x1403c0e5c`, `0x143a11970`, `0x1403c12e8`, `0x1403c12ec` |
| `1` | `0x14030dcb7`..`0x14030ddcc` | shader `[0x143a139c0]`: param `+0x130` (a Vec2, screen size), two further slots `+0x118`/`+0x120`, two full-screen quads through `0x1401725c0` |

Mode `1` is what the ESC menu sets; the six scalars are **not** bound in that path, so its
strength is fixed by the shader and the animated amount only matters for the abort test (which
is why the amount ramps while the visible dimming does not — `[code]`, not compared to a live
frame). Mode `2` is the screen-replacement shade: it is what `Title_BuildMainMenu`,
`BuildCampaignSlotScreen`, `Gui_BuildSkirmishSlotScreen`, `Title_BuildControlsPanel`,
`Gui_ShowVictoryBadges`, `creditsScreen?` and `radioGramBackgroundSepia` set.

Consequence: **content submitted at M11 is drawn before the shade pass, so the game's own
post-process dims it together with the panels.** Nothing else is needed for ESC — the overlay
must *not* hide.

### 6.3 Predicate

```text
quit_menu_up() =
      element_active("QUIT_BLACK")        # 10 chars, 0x1401ecb10; +0x8d8 == 0x45 confirms identity
   || *(u8*)0x147fc6fcd != 0             # set at the end of Gui_BuildQuitMenu, cleared by Menu_SetupQuitScreen
```

`0x147fc6fcd` is the cheaper form and is also set by the other `<SCREEN>_BLACK` menu builders
(load/save/save-name), which have the same "menu over the live screen" semantics; use
`QUIT_BLACK` if only the ESC menu should count.

## 7. Why CCU's gates fail

Order inside one map frame, and the two CCU gates:

| frame point | `shade_pass_active()` | `map_ready()` | CCU action |
|---|---|---|---|
| normal map, loop 1 | false | true | draws in the `Body_UpdateRenderTransform` detour, sets `DRAWN_SINCE_M11` |
| ESC, first frame (amount 0) | false | true | loop 1 runs to the cursor, detour draws |
| ESC, after ~0.4 s (amount > 0) | **true** | true | detour returns early at `map_overlay.rs:378`; loop 1 then aborts at `QUIT_BLACK` and never reaches the cursor anyway |
| ESC, M11 | not consulted | true | `map_overlay::draw()` → `draw_sprites()` draws; it sets `live = !shade_pass_active()` = false, which only disables click swallowing |

So the *drawing* gate at M11 is `map_ready()` only, and the code reading says none of its seven
inputs is ESC state:

| input | address | native meaning | ESC? |
|---|---|---|---|
| `CAMPAIGN_MAP` | `0x147fc6fd0` `IS_IN_CAMPAIGN?` | which renderer runs (`VideoTask_Dispatch` `0x140300c20`) | no, stays set |
| `MAP_DIALOGUE` | `0x147fc6fd2` `BOOL_147fc6fd2` | level-mode flag; single writer `Level_ResetGlobalState` | no |
| `IN_COMBAT` | `0x147fc6fb7` `IS_IN_ARCADE_BATTLE` | arcade battle (CCU names it `IN_COMBAT`) | no |
| `MAP_DETACH` | `0x147fc6fd6` | mission-ship selection (`Escadra_DetachShips`, `SilentStrike_UpdateMissionPanel`) | no |
| `MAP_TARGET_TOOL` | `0x147fc6fd7` | missile launcher widget armed (`Hud_DrawMissileRangeIndicator`) | no |
| `SCENE_FLAGS[2]` | `0x143a11902` | zeroed at the start of the map tick (`0x140229ac6`), read later in `renderStuffToMap?` (`0x14022a0b7`): a per-tick latch | no |
| `ACTIVE_DIALOG` | `0x143a13e08` | the element holding **input capture / drag** (`Gui_SetActiveElement` `0x14025f1f0`, `Gui_ClearActiveElement` `0x14024c660`; the only callers are `GuiElement_HandleMouseButton` `0x14012d370`, which requires `+0xca2`, and `createCompassTools?`) | not set by `Gui_BuildQuitMenu`, which never writes `0x143a13e08` |

Two conclusions:

1. `shade_pass_active()` must not be a hide condition. It is true precisely when the game has
   decided to draw the shade, and M11 sits *inside* the shaded frame; the stage path cannot
   draw there in any case (loop 1 aborts before the cursor).
2. `map_ready()` is a "nothing transient is happening" gate, not a visibility gate.
   `ACTIVE_DIALOG` in particular is not a dialog flag despite the name: it is the drag-capture
   element and stays non-zero from a press until the matching release/leave, so any pressed
   knob or slider on the map or in a menu makes `map_ready()` false for as long as the drag
   lasts.

Not proven: which input, if any, is non-zero in the frame where the button disappeared. From
the code reading, v0.3.60's M11 fallback *should* draw and be dimmed under ESC, so the observed
disappearance in v0.3.60 is unexplained by the gate alone. The measurement needed is one log
line at M11 under ESC printing the seven inputs, `DRAWN_SINCE_M11` and `COCKPIT_BUILT`.

## 8. Elements and globals that separate the two

| name / global | address | landing (pre) | ESC | note |
|---|---|---|---|---|
| `BLACK` (singleton) | `0x143a13b08` | **yes**, stage `0x44` | no | full-screen cover, created by `Gui_CreateBlackOverlay` |
| `PRELANDING_TXT` | `0x14036d198` | **yes**, `0x44` | no | the title text |
| `PRELANDING_TXT_HINT` | `0x14036d1a8` | yes, `0x44` | no | hidden while the trigger fires |
| `PRELANDING_MINIFIG` | `0x140364e00` | yes, `0x44` | no | per-ship card, `sign_landing` / `sign_indocks` |
| `PRELANDING_DESCRIPTION` | `0x14036d1f0` | yes, `0x44` | no | per-ship stat rows |
| `PRELANDING_OK` / `_CANCEL` | `0x140364e18` / `0x140364e28` | yes, `0x44` | no | |
| `LANDING_FRAME` (+ link) | `0x14036ec08`, link `0x143a13bc8` | scripted descent only, `0x41` | no | not the dock screen |
| `LANDING_RADIATION`, `LANDING_DOOR` | `0x140365bd0`, `0x14036ec68` | children of the frame | no | |
| `LANDMODE_*`, `HOUSE_SUPPLIES` | prefix `0x14036d2f0`, `0x14035a6c8` | no | no | landed **city** screen, map GUI destroyed |
| `QUIT_BLACK` | built by `0x1401ecb10` | no | **yes**, `0x45`, opacity 0.3 | black mesh + shade trigger |
| `QUIT_CANCEL`…`QUIT_WINDOWS` | `Gui_CreateOverlayElement` | no | **yes**, `0x45` | parented to the cursor |
| shade mode | `0x143a1196c` | 0 | **1** | 2 = screen-replacement menus |
| shade amount | `0x143a11968` | 0 | 0 → 1 at 0.04/frame | abort test only in mode 1 |
| shade link | `0x143a159a8` (+8 = node) | — | `QUIT_BLACK` | |
| shade scalars | `0x1403c0e58` 6.0, `0x1403c0e5c` 0.12, `0x143a11970` 0, `0x1403c12e8`/`ec` 0.5 | — | set | bound only in mode 2 |
| quit-menu flag | `0x147fc6fcd` | 0 | **1** | cleared by `Menu_SetupQuitScreen` |
| landing flag | `0x147fc6fd4` | 1 during a landing (writers §3.3) | 0 | also drives `QUIT_CANCEL_LANDING` |
| landing-visuals flag | `0x143a11961` | 1 in the scripted landing | 0 | read at `0x14030e317` |
| map mode / selector | `0x1403c11cc = 2`, `0x147fc6fc4 = 3` | set by the scripted landing | unchanged | not a pre-landing marker |

`MAPMODE_LAND`, present in every map dump, is the map's **LAND button**, not a landing screen;
do not confuse it with `LANDMODE_*`.

## 9. Recommended change to CCU

1. Drop `shade_pass_active()` as a hide condition in `on_body_transform` (v0.3.60
   `map_overlay.rs:378`); the stage path cannot run under the shade anyway. Keep it only to
   decide `OVERLAY_LIVE` (click swallowing), as today.
2. Keep the M11 draw for the shade case, and gate it on `quit_menu_up() || map_ready()` rather
   than `map_ready()` alone (or, equivalently, skip only the *transient* inputs while
   `quit_menu_up()`).
3. Add `prelanding_panel_up()` as a hard hide for both draw sites.
4. Remove `ACTIVE_DIALOG` from `map_ready()` or narrow it to "an element has input capture and
   is not a `QUIT_*` element"; it is a drag latch, not a dialog.
5. Long term, attach the counter/button to `MAPMODE_FLEET`'s sprite vector and the knobs to the
   missile panel (N3): then the stage-`0x44` cover hides them on the pre-landing screen and the
   shade dims them under ESC without any predicate.

## 10. Confirmed / uncertain

Confirmed `[code]`:

* `Landing_BuildPrelandingPanel` is the "choose ships to land in docks" screen, called from
  `creatureLogic`; it builds all `PRELANDING_*` elements and a stage-`0x44` `BLACK` cover.
* `Landing_BuildFrame` is the scripted descent HUD (stage `0x41`, link `0x143a13bc8`) and is a
  different screen.
* `Gui_BuildQuitMenu` builds `QUIT_BLACK` (stage `0x45`, opacity 0.3, black mesh, focusable) and
  the `QUIT_*` buttons, sets shade mode 1 and the five scalars, links `0x143a159a8`, and sets
  `0x147fc6fcd = 1`; `Menu_SetupQuitScreen` reverses it.
* The map renderer's abort test and the shade pass positions; M11 is between loop 1 and the
  pass.
* The map GUI is present and active in both screens (log dumps #16/#17, #22) and destroyed only
  on the landed city screen (#18).
* The landed city screen destroys the map cockpit (`Hud_CloseLandMode` prefix destroy; dump #18
  has 4 elements).

Uncertain / not read:

* which `map_ready()` input, if any, is non-zero in the ESC frame of the failing run (code says
  none);
* whether `0x147fc6fd4` is set during the pre-landing panel (writers found, frame not observed);
* the mode-1 shader's actual dimming strength (shader not disassembled);
* the driver of the `BLACK` opacity animation (`+0x3cc`/`+0x3d4`), as in note 02;
* `Gui_CreateOverlayElement`'s input-acceptance fields (`+0xca0`/`+0xca2`) for `QUIT_*`;
* whether `LANDING_FRAME`'s stage-`0x41` HUD is ever drawn together with the pre-landing cover.

## 11. Rename and improvement suggestions

Recorded only; nothing was renamed.

| address | current | suggested | reason |
|---|---|---|---|
| `0x1401dbdc0` | `Landing_BuildPrelandingPanel` | keep; plate "builds the dock-assignment screen" | it is the screen in the bug report |
| `0x1401dd500` | `Landing_BuildFrame` (was `buildLandingFrame`) | `Landing_BuildDescentHud` | it builds the radiation gauge / door HUD, not the selection screen |
| `0x143a13e08` | `ACTIVE_DIALOG` (CCU name) | `GUI_DRAG_CAPTURE_ELEMENT` | it is set/cleared by the drag-capture pair, not by dialogs |
| `0x147fc6fcd` | `DAT_147fc6fcd` | `MENU_SCREEN_OPEN` | set at the end of every `<SCREEN>_BLACK` menu builder, cleared by its setup/close |
| `0x147fc6fd4` | `DAT_147fc6fd4` | `LANDING_IN_PROGRESS` | set by the landing script, read to add `QUIT_CANCEL_LANDING` |
| `0x143a11961` | `DAT_143a11961` | `LANDING_VISUALS_ON` | set/cleared by the landing script, read in the map renderer |
| `0x14030db31` | shade pass | `VideoTask_RenderMapScene` | mode 1 = dialog shade over a live screen, mode 2 = screen-replacement shade |

## 12. Remaining questions

1. Log the seven `map_ready()` inputs plus `DRAWN_SINCE_M11` / `COCKPIT_BUILT` at M11 for one
   ESC frame; that settles §7.
2. Is the pre-landing `BLACK` cover ever *not* opaque (the fade path), e.g. if the player opens
   the ESC menu during the fade?
3. Does the game draw the stage-`0x45` `QUIT_*` buttons before or after the shade pass, i.e. are
   the buttons themselves dimmed? (Read as: they are at stage `0x45` and the loop aborts at
   `QUIT_BLACK`, so the buttons are drawn in loop 2, after the shade.)
4. Whether `Landing_BuildPrelandingPanel`'s `BLACK` is destroyed on cancel (`PRELANDING_CANCEL`)
   or reused by the next landing; `Gui_BlackoutOverlay_*` is the reuse path.
