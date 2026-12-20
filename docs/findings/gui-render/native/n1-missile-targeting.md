# Missile target selection: native state and the overlay gate (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date 2026-12-09.
Read-only.

Scope: what the game actually changes when the player starts missile target selection, which
native element/global owns it, and which predicate means "targeting, but the map panels are
still visible". CCU's `map_ready()` currently hides the overlay on `MAP_TARGET_TOOL`
(`0x147fc6fd7`); the panels stay on screen.

Status: **complete** for the questions asked. Everything below is `[code]` unless tagged
`[game]`, and every function entry was re-resolved with `get_function_by_address` on
2026-12-09. Nothing in the program was modified.

## What was read

| address | function / data | method | result |
|---|---|---|---|
| `0x14027c170` | `Hud_DrawMissileRangeIndicator` (0x1228 B) | decompile + call/xref scan | the only sustained writer of `MAP_TARGET_TOOL`; draws ring, guides, reticle |
| `0x140228e60` | `Hud_DrawPauseOverlay` (0xc1b B) | decompile | calls the above at `0x14022961a` |
| `0x140315580` | `Hud_DrawZoomViewOverlay` (0x5bc B) | decompile | calls `Hud_DrawPauseOverlay` at `0x140315add` |
| `0x140244ae0` | `Game_TogglePauseForActiveProfile` (0x16 B) | disassembly | tail-calls `Hud_DrawPauseOverlay` at `0x140244af2` |
| `0x14030a6b0` | `VideoTask_RenderMapScene` | xref scan + windows | caller of the overlay at `0x14030cd58`; no read of the flag |
| `0x14014f370` | `Gui_RenderElementPass` (0x8134 B) | windows only | second `Hud_DrawPauseOverlay` call site, `0x140150f6e`, on `"MAP_CHART"` |
| `0x1402429f0` | `changeMissileType` (0x21e B) | decompile | leave targeting: destroys markers, clears the flag |
| `0x140273640` | `selectMissileType` (0xd6b B) | decompile | builds the four `MAPMODE_MISSILE_SW` children of `MAPMODE_FLEET` |
| `0x1401c4ee0` | `Map_BuildMissileMarkers` (0xc58 B) | decompile | rebuilds missile markers; sets the flag |
| `0x1401bc600` | `Gui_ResetButtonDefaults` (0xac B) | decompile | clears the flag (cancel path) |
| `0x1402cbd80` | `Level_ResetGlobalState` (0x4d1 B) | decompile | clears the flag on level reset |
| `0x14029a7d0` | `combatEvents` (0x523 B) | decompile | only non-click reader: keeps combat markers on while aiming |
| `0x14012f120` | `GUI_ClickFunc` | bounded windows only | six target-click blocks and the switch toggle |
| `0x1402017a0` | `Escadra_DetachShips` (0x865 B) | decompile | sets/clears `MAP_DETACH`, then refreshes the panels |
| `0x14025f1f0` | `Gui_SetActiveElement` | decompile + xrefs | proves `ACTIVE_DIALOG` is the drag element, not a dialog |
| `0x14025afd0` | `Scene_RequestLevelLoad` (0x2c7 B) | decompile + window | sets `SCENE_FLAGS[2] = 1` |
| `0x140229a80` | `renderStuffToMap?` (0xbe0 B) | window | clears `SCENE_FLAGS[2] = 0` |
| `0x143a15a70` | missile-switch `Link[4]` table (0x60 B) | xrefs + `selectMissileType` | four 0x18-byte slots, node at `+8` |
| `0x143a13e60` / `0x143a13e90` | `Link` to `MAPMODE_MISSILE_FIRE` / `MAPMODE_FLEET` | windows at `0x1401e447b`, `0x1401e332b` | node `+8` = `0x143a13e68` / `0x143a13e98` |
| `0x143a1c3e0` | target point `Vec2` (two f32) | xrefs | written by `GUI_ClickFunc`, read by the range draw |
| `0x143a118f0` | max launched range f32 | windows | recomputed every frame |
| `0x1403bd0a0` | renderer gate byte | `read_memory` | static `0x01`, no writer found |

## 1. The short answer

`MAP_TARGET_TOOL` is **not** a dialogue, menu or "map not ready" flag. It is the
missile-aiming latch: it is 1 exactly while at least one `MAPMODE_MISSILE_SW` warhead switch
on the right-hand `MAPMODE_FLEET` panel is engaged. Nothing is hidden, deactivated, faded or
rebuilt when it goes 1 — the only visible change is that the missile widgets turn green,
`MAPMODE_MISSILE_FIRE` is enabled and coloured, and a range ring / guide lines / reticle appear
over the map. It is the same *class* of flag as `MAP_DETACH`: a click-routing tool mode over a
fully visible cockpit.

So the maintainer's expectation is correct, and the in-game evidence is exact: in the
2026-12-09 12:19 run, GUI dump #13 (12:20:46) is the targeting state — one
`MAPMODE_MISSILE_SW` at `c00=1` — and in that same dump `MAPMODE_FLEET` (`act=2`),
`MAPMODE_IRST` (`act=2`), `MAP_CHART` (`act=2`) and `MAPMODE_LAND` (`act=2`) are all present,
while `ALLY_SHELLING` is the one overlay element missing (dump #12 at 12:20:22 and dump #14
at 12:20:50 both contain it at `act=2`). `[game]`

Recommended: **delete the `MAP_TARGET_TOOL` term from `map_ready()`**. It changes nothing for
genuine dialogues, which are covered by `MAP_DIALOGUE`; §8 gives the exact predicate.

## 2. The native targeting state machine

### 2.1 Entering

| step | native action | evidence |
|---|---|---|
| arm a warhead type | click a `MAPMODE_MISSILE_SW` child of `MAPMODE_FLEET`; `Gui::gui_i1` (`+0xc00`) toggles 0/1, `alarm` (`+0xe08`) becomes 1, `alarmColor` (`+0xe50`) becomes `0xff00ff00`, art `switch_01` -> `switch_01_on` | `GUI_ClickFunc` `0x140134b60`-`0x140134bec`; `Gui_SetSpriteAnimation` `0x140052a10` |
| or pick a loadout row | click a `LOADOUT_LIST` row -> `Map_BuildMissileMarkers` (`0x14012fc8e`), which builds `MISSILE_MARK` / `MISSILE_TARGET` and shows the cursor tooltip | `GUI_ClickFunc` `0x14012fc8e`, `0x1401c4ee0` |
| the latch | `Map_BuildMissileMarkers` writes `MAP_TARGET_TOOL = 1` at `0x1401c5aa7` | decompile |
| the sustaining writer | next map frame, `Hud_DrawMissileRangeIndicator` recomputes the whole state from the four `Link` slots and writes 1/0 | `0x14027c476` / `0x14027c5b7` |

The four slots are `0x143a15a70 + n*0x18`, `n = 0..3`; each is a `Link` whose node at `+8` is
the `MAPMODE_MISSILE_SW` element. The element stores the linked missile entry at
`Gui::gui_l1.target` (`+0xbc0`) and its engaged state at `Gui::gui_i1` (`+0xc00`).

### 2.2 While armed

`Hud_DrawMissileRangeIndicator` (`0x14027c170`) is the state machine and the renderer at once:

1. tutorial suppression: if `0x147fc6fca != 0` and the profile's `TUTORIAL` trigger is zero,
   return early (no targeting state is evaluated in that tutorial phase);
2. walk the four slots; `armed = any(slot.node != 0 && node->gui_i1 != 0 && node->gui_l1.target != 0)`
   (`0x14027c320`-`0x14027c40c`); also compute `max launched_range` into `0x143a118f0`
   from `Stats +0x160`, and the missile radar range/cone from `Stats +0x17c` / `+0x178`;
3. if `MAPMODE_MISSILE_FIRE` (`*(0x143a13e68)`) exists: arm it (`+0xe08 = 1`), colour it
   red `0xffff0000` while no target point is set (`0x14027c45b`) or orange `0xffff9900` when
   one is (`0x14027c51f`);
4. if `armed`, write `MAP_TARGET_TOOL = 1` (`0x14027c476`) and draw;
5. if not armed, clear every switch (`+0xc00 = 0`, colour `0xffff9900`, art `switch_01`,
   `0x14027c546`-`0x14027c590`), zero the target point (`0x14027c59e`), unlink the click
   target (`SetLink(0x143a13c60, 0)` at `0x14027c5b2`) and write `MAP_TARGET_TOOL = 0`
   (`0x14027c5b7`).

### 2.3 Target picking

`GUI_ClickFunc` contains six blocks of the form

```text
if (MAP_DETACH) { ...detach tool... }
else if (MAP_TARGET_TOOL) {
    if (left button) { set or clear 0x143a1c3e0 }
    else             { Gui_ResetButtonDefaults(); playSFX("button_02"); }  // cancel
}
```

Read sites: `0x140132399`, `0x140132a42`, `0x140132ea5`, `0x1401332c4`, `0x1401335fa`,
`0x140133916`. Five of them follow a hovered-element compare against `MAP_MAP` (`0x14013230f`,
string `0x140364b98`), `MAP_ESCADRA` (`0x14035f0e0`), `MAP_MISSILE` (`0x14035f048`),
`MAP_CRAFT` (`0x14035f080`), `MAP_RADIOGRAMM` (`0x14035f0c0`); the sixth block's ancestor
compare was not read. This is exactly the set the range draw accepts as a target
(`MAP_MAP`, `MAP_ESCADRA`, `MAP_LOCATION`, `MAP_MISSILE`, `MAP_CRAFT`, `MAP_RADIOGRAMM`).

The first block shows the mechanics: with a point already set it is zeroed
(`0x140132427`); with none set, `get_screen_pos` (`0x140048930`) converts the hovered map
element to a world point, stored at `0x143a1c3e0`/`0x143a1c3e4` (`0x1401323ff`,
`0x14013240c`), then the click `Link` `0x143a13c60` is cleared. A non-left button calls
`Gui_ResetButtonDefaults` (`0x1401bc600`) at `0x140132446`, which clears all switch states,
the point, the link and the flag — the native "right-click cancels targeting".

`Map_HandleMouseInput` (`0x140186ad0`) has the other cancel path: with the mouse event code
`ESI == 2` over the hovered `LOADOUT_LIST` it calls `changeMissileType` (`0x140186e38`).
(The code value 2 is the cancel button in this input task; the mapping is inferred from the
call site, not read from the switch table.)

### 2.4 Leaving

`changeMissileType` (`0x1402429f0`) is the real "leave targeting" routine despite its name:
`Gui_DestroyElementsByName("MISSILE_MARK")`, `MISSILE_TARGET->gui_i1 = 0`, click sound,
`Gui_ShowCursorTooltip("cursor_main", ...)`, `MAP_TARGET_TOOL = 0` (`0x140242be7`).
`Level_ResetGlobalState` (`0x1402cbf32`) and `Gui_ResetButtonDefaults` (`0x1401bc69b`) also
write 0.

Firing: `GUI_ClickFunc` `0x140133c70` matches `MAPMODE_MISSILE_FIRE`, plays the button sound and
calls `0x140214c40` (missile launch / nuclear-escalation check).

## 3. Writers and readers of `MAP_TARGET_TOOL` (`0x147fc6fd7`, byte)

Complete xref list, re-verified with `get_xrefs_to`:

| address | function | R/W | what it does |
|---|---|---|---|
| `0x14027c476` | `Hud_DrawMissileRangeIndicator` | W=1 | at least one switch armed: enter/maintain targeting |
| `0x14027c5b7` | `Hud_DrawMissileRangeIndicator` | W=0 | no switch armed: clear switches, point, link |
| `0x1401c5aa7` | `Map_BuildMissileMarkers` | W=1 | after rebuilding `MISSILE_MARK`/`MISSILE_TARGET` and the tooltip |
| `0x140242be7` | `changeMissileType` | W=0 | leave targeting, destroy markers, restore cursor tooltip |
| `0x1401bc69b` | `Gui_ResetButtonDefaults` | W=0 | cancel path (right-click, `GUI_ClickFunc` `0x140132446`) |
| `0x1402cbf32` | `Level_ResetGlobalState` | W=0 | level/session reset |
| `0x14029a896` | `combatEvents` | R | while set, `BattleHud_DrawCombatMarkers` is not skipped |
| `0x140132399` | `GUI_ClickFunc` | R | `MAP_MAP` target click / cancel |
| `0x140132a42` | `GUI_ClickFunc` | R | second map-element target click |
| `0x140132ea5` | `GUI_ClickFunc` | R | `MAP_ESCADRA` target click |
| `0x1401332c4` | `GUI_ClickFunc` | R | `MAP_MISSILE` target click |
| `0x1401335fa` | `GUI_ClickFunc` | R | `MAP_CRAFT` target click |
| `0x140133916` | `GUI_ClickFunc` | R | `MAP_RADIOGRAMM` target click |

That is the whole native use of the flag: one HUD draw writes it, one HUD draw reads it, and
clicks route on it. No element visibility, no stage, no opacity, no map-renderer gate.

## 4. Frame timing: when the flag is refreshed

The blackboard claim is confirmed: `Hud_DrawMissileRangeIndicator` is called from
`Hud_DrawPauseOverlay` (`0x140228e60`) at `0x14022961a`. `Hud_DrawPauseOverlay` itself has three
entries, two of them per-frame:

| path | chain | moment |
|---|---|---|
| map scene | `VideoTask_RenderMapScene` `0x14030cd58` -> `Hud_DrawZoomViewOverlay` `0x140315add` -> `Hud_DrawPauseOverlay` `0x14022961a` | after the P1 body/sprite loop (`0x14030b9c0`), **before** stage loop 1 (`0x14030d0e0`), the map post (`0x14030d9b0`), the `MAPMODE_FLEET` re-draw (`0x14030d9b5`), M11 (`0x14030dae4`) and the shade (`0x14030db31`) |
| element pass | `Gui_RenderElementPass` `0x140150f6e` -> `Game_TogglePauseForActiveProfile` `0x140244af2` -> `Hud_DrawPauseOverlay` | while the element named `MAP_CHART` is drawn (length 9, `memcmp` at `0x140150f65`) |
| pause button | `Game_TogglePauseForActiveProfile` from `Gui_RenderElementPass` / input | user action |

Two consequences:

1. In the frame targeting begins, the switch was already armed by the click; the next map
   render sets the flag at `0x14030cd58`, which is *before* CCU's stage-loop transform detour
   (`0x14030d2e7`). Both CCU seams therefore see the same (1) value in that frame — v0.3.59's
   M11 draw and the stage draw were both gated off, which is what the 12:19 run showed.
2. The flag is a *derived latch*, refreshed only while the map scene draws. In a scene that
   stops calling `Hud_DrawZoomViewOverlay` it keeps its last value until a writer clears it.
   That makes it a poor general-purpose hide predicate on top of being the wrong state.

The map renderer itself never reads the flag: `VideoTask_RenderMapScene` references
`CAMPAIGN_MAP` (`0x14030cee9`) and `MAP_DIALOGUE` (`0x14030cef2`) but not
`0x147fc6fd7`, so the stage loops, the post-process, the `MAPMODE_FLEET` re-draw, M11 and the
cursor transform all run unchanged during targeting.

One gate above the call is worth recording: `0x14030ccf1` tests the byte at `0x1403bd0a0`
and skips the overlay call when it is 0. That byte is `0x01` in the static image, has no
writer in the analysed code, and is read only by the three scene renderers
(`0x140304000`, `0x14030818e`, `0x14030ccf1`); it is not `SCENE_FLAGS`, whose CCU definition
is `[0x147fc6fd0, 0x147fc6fda, 0x143a11902]`.

## 5. What the game does to the map GUI

### 5.1 The elements involved

| element | owner / link | role |
|---|---|---|
| `MAPMODE_FLEET` | `Link` `0x143a13e90`, node `0x143a13e98` (set in `GUI_initializeFleetMapGui` `0x1401e332b` after constructing the panel at `0x1401e2f73`) | right-hand panel, 829x1080 at centre-origin x 546; parent of the missile widgets and the CCU overlay's surface |
| `MAPMODE_MISSILE_SW` x4 | children of `MAPMODE_FLEET` (`Link[4]` `0x143a15a70`), built by `selectMissileType` | warhead switches, 30x50 at (180/213/246/279, -420), `stage = 2`, art `switch_01` / `switch_01_on` |
| `MAPMODE_MISSILE_TYPE_SELECT` | built in `GUI_initializeFleetMapGui` `0x1401e483a`; sprites `radio_switch_01` and `radio_switch_01_sh` (`Body_AddSprite` `0x14001be50` at `0x1401e4867` / `0x1401e48a6`) | the knob between the switches and the type label |
| `MAPMODE_MISSILE_TYPE` | same builder, `0x1401e4965` | text label of the selected warhead |
| `MAPMODE_MISSILE_FIRE` | `Link` `0x143a13e60`, node `0x143a13e68` | the fire button; enabled and coloured by the range draw |
| `MAP_CHART` | 10000x25000 map sheet | its element draw is the hook that calls `Hud_DrawPauseOverlay` |
| `MAPMODE_IRST`, `MAPMODE_INSTRUMENTS` | left/second panels | untouched by the targeting code |

### 5.2 Fields that change, and who writes them

| element | field | writer | values during targeting |
|---|---|---|---|
| `MAPMODE_MISSILE_SW` | `Gui::gui_i1` `+0xc00` | `GUI_ClickFunc` `0x140134b84`; `Hud_DrawMissileRangeIndicator` `0x14027c54f` (clear) | 1 armed, 0 idle |
| | `alarm` `+0xe08` | `0x140134ba1`, `0x14027c574` | 1 when the slot has a missile link |
| | `alarmColor` `+0xe50` | `0x140134bba` | `0xff00ff00` armed, `0xffff9900` idle |
| | sprite animation | `0x140134bec` (`Gui_SetSpriteAnimation` `0x140052a10`) | `switch_01_on` armed, `switch_01` idle |
| `MAPMODE_MISSILE_FIRE` | `+0xe08` / `+0xe50` / `+0xe40` | `Hud_DrawMissileRangeIndicator` `0x14027c45b`, `0x14027c51f`, `0x14027c516` | enabled, red `0xffff0000` (no point) or orange `0xffff9900` (point set), `+0xe40` 0 or 2.0 |
| `MISSILE_TARGET` / `MISSILE_MARK*` | exists / `gui_i1` | `Map_BuildMissileMarkers` `0x1401c50c5` (set 1); `changeMissileType` `0x140242ad5` (set 0), `Gui_DestroyElementsByName("MISSILE_MARK")` at entry | created on picking, destroyed on leave |
| global | `0x143a1c3e0`/`4` target point | `GUI_ClickFunc` `0x1401323ff`/`0x14013240c`, `0x140132427` | world point or (0,0) |
| global | `0x143a118f0` max range | `0x14027c2ed`, `0x14027c396` | `max Stats+0x160` over armed slots |

**Nothing writes `+0x48` (active), `+0x8f8` (opacity), `+0x8d8` (stage) or `+0x488/+0x48c`
(base position) on any panel in this chain.** The only rebuild is `selectMissileType`
itself, which unlinks and recreates the four switches when the fleet's missile inventory
changes (and from `Escadra_DetachShips` `0x1402017a0` after a detachment, which calls
`selectMissileType` at its tail); it does not touch
`MAPMODE_FLEET`, `MAPMODE_IRST`, `MAPMODE_INSTRUMENTS` or `MAP_CHART`.

### 5.3 In-game confirmation

`Highfleet_2026-12-09_12-19-31.log`, dump #13 (`[click ]`, 12:20:46, 230 elements) — the only
dump in the run with an armed switch:

| element | dump state |
|---|---|
| `MAPMODE_FLEET[Panel]` | `act=2 pos=(546,0) size=829x1080` |
| `MAPMODE_IRST[Panel]` | `act=2 pos=(-775,270) size=370x541` |
| `MAP_CHART[Gui]` | `act=2 pos=(0,0) size=10000x25000` |
| `MAPMODE_LAND[Gui]` | `act=2 pos=(-42,368) size=220x70` |
| 4 x `MAPMODE_MISSILE_SW` | `pos=(180,-420)` `c00=1 link=0x21bb3a20`; `(213,-420)` `c00=0 link=0x21bb44a0`; `(246,-420)` and `(279,-420)` `c00=0 link=0x0` |
| `ALLY_SHELLING` | absent (dump lists only `active != 0` elements) |

Dumps #12 (12:20:22) and #14 (12:20:50) contain `ALLY_SHELLING[Gui] act=2
pos=(328,307) size=158x42`. The four switch rows print an empty name because
`MAPMODE_MISSILE_SW` is 18 characters, over the 15-byte inline string, so the dumper's
`cstr` cannot read them; their position/size/link identify them. `[game]`

## 6. Which function draws the targeting UI

`Hud_DrawMissileRangeIndicator` (`0x14027c170`) draws all of it, in world/screen space, not
through a GUI element:

| output | call |
|---|---|
| range ring | `Gfx_DrawCircleClipped` `0x140244b00` (call at `0x14027c69e`), radius `0x143a118f0`, colour `0xffffffff` in range / `0xffdd2727` out of range |
| two guide lines and the reticle edges | HGE line draw, vtable `+0x2c8` (`0x14027c9f9`, `0x14027cacc`, `0x14027cb0f`, `0x14027cf3f`, `0x14027d089`, `0x14027d0cb`) |
| reticle triangle | `Gfx_DrawTriangleBatch` `0x14024a4d0` (`0x14027cda2`, `0x14027d34c`) |
| aim point | `Player_GetAimPoint` `0x1400f4fd0` (`0x14027c63d`) |
| target point from the cursor | `get_screen_pos` `0x140048930` (`0x14027c4ec`, `0x14027c8de`) |

The missile markers (`MISSILE_MARK`, `MISSILE_TARGET`, `cursor_craft` tooltip) are real GUI
elements created by `Map_BuildMissileMarkers` (`0x1401c4ee0`) and destroyed by
`changeMissileType` (`0x1402429f0`).

Because none of this touches the map renderer's gates, the stage loop, the map post, the
`MAPMODE_FLEET` re-draw, M11 and the cursor body transform all still run. That is why the
CCU seam still fires during targeting — it draws a hidden overlay, not a missing one.

## 7. The flags in this state

| symbol | CCU address | meaning (evidence) | value during targeting |
|---|---|---|---|
| `CAMPAIGN_MAP` | `0x147fc6fd0` | campaign map scene live; read by `VideoTask_RenderMapScene` `0x14030cee9` and ~80 other sites | 1 |
| `MAP_DIALOGUE` | `0x147fc6fd2` | a native dialogue scene is running over the map; set at `0x1402b3b42` and cleared at `0x1402b3fab` inside `Screen_UpdateLevelSeria` (oversized, windows only); it also lets `Hud_DrawZoomViewOverlay` keep drawing the map HUD under the dialogue | 0 |
| `MAP_DETACH` | `0x147fc6fd6` | the detach-ships tool mode; written at `0x14027bf2e` and cleared by `Escadra_DetachShips` `0x140201d61`; read by `Hud_DrawPauseOverlay` `0x14022960c` (draws the target-distance label) and by the same six `GUI_ClickFunc` blocks, ahead of targeting | 0 |
| `MAP_TARGET_TOOL` | `0x147fc6fd7` | missile-aiming latch; a switch is armed | **1** |
| `ACTIVE_DIALOG` | `0x143a13e08` | the element **being dragged**: set by `Gui_SetActiveElement` from `GuiElement_HandleMouseButton` (`0x14012d3b7`) only for elements with `+0xca2` set, cleared on release by `Gui_ClearActiveElement` `0x14024c660`. It is not written by any dialogue builder. | 0 (no drag) |
| `SCENE_FLAGS[0]` | `0x147fc6fd0` | = `CAMPAIGN_MAP` | 1 |
| `SCENE_FLAGS[1]` | `0x147fc6fda` | not read in this study | not read |
| `SCENE_FLAGS[2]` | `0x143a11902` | level transition in progress: set to 1 by `Scene_RequestLevelLoad` `0x14025b20f` and `Scene_ExitToHall` `0x14024cb65`, cleared by `renderStuffToMap?` `0x140229ac6` | 0 |

So in the missile-targeting state the map is a normal campaign map: `CAMPAIGN_MAP = 1`,
`MAP_DIALOGUE = 0`, `MAP_DETACH = 0`, `SCENE_FLAGS[2] = 0`, no drag element, and
`MAP_TARGET_TOOL = 1`. The only flag that differs from a quiet map frame is the one CCU
treats as "hide".

## 8. Recommended native predicate

### 8.1 The change

`highfleet-allies/ccu/src/shelling.rs`, `map_ready()`:

```rust
pub(crate) unsafe fn map_ready() -> bool {
    // SAFETY: fixed image globals for Steam 1.163. The game-thread caller serializes UI access.
    read::<u8>(CAMPAIGN_MAP) != 0
        && read::<u8>(MAP_DIALOGUE) == 0
        && read::<u8>(IN_COMBAT) == 0
        && read::<u8>(MAP_DETACH) == 0
        // MAP_TARGET_TOOL removed: missile aiming is a tool mode, not a dialogue.
        && read::<u8>(SCENE_FLAGS[2]) == 0
        && read::<usize>(ACTIVE_DIALOG) == 0
}
```

`MAP_TARGET_TOOL` (`0x147fc6fd7`) may stay declared for diagnostics or for a future
"targeting" query, but it must not gate drawing or click swallowing.

### 8.2 Why this is the native answer, not a seam workaround

* The native panels are the authority for "the cockpit is on screen", and CCU already has
  that check: `COCKPIT_BUILT` from a scan for `MAPMODE_FLEET` / `MAPMODE_INSTRUMENTS` being
  active. `MAP_TARGET_TOOL` adds no information about their visibility; it only says a
  warhead is armed.
* The genuine "something is over the map" states are `MAP_DIALOGUE` (a dialogue scene,
  `0x147fc6fd2`) and `SCENE_FLAGS[2]` (a level transition, `0x143a11902`). Both are already in
  the predicate. `CAMPAIGN_MAP` covers the map scene itself and `IN_COMBAT` the battle.
* `ACTIVE_DIALOG` is a drag latch, not a dialog pointer (§7). Keeping it in the visibility
  gate hides the overlay whenever the player drags a vanilla knob or pans the map; if the
  intent was to avoid swallowing clicks during a drag, it belongs in
  `map_overlay::on_push_event`, not here. This is a separate decision from the missile case —
  it is N2's evidence to weigh for the ESC symptom — but the field's semantics are proven.

### 8.3 If an explicit targeting predicate is ever needed

The native state can be read directly, without `MAP_TARGET_TOOL`:

```text
armed = exists n in 0..4:
          node = *(u64*)(0x143a15a70 + n*0x18 + 8) != 0
       && *(i32*)(node + 0xc00) != 0      // Gui::gui_i1
       && *(u64*)(node + 0xbc0) != 0      // Gui::gui_l1.target
```

That is exactly what `Hud_DrawMissileRangeIndicator` computes at `0x14027c320`-`0x14027c40c`.
`MAP_TARGET_TOOL` is a faithful cached copy of it and is fine to *read* — only not as a
hide gate.

### 8.4 Two consequences to handle in CCU logic

1. **Input over the overlay's own rectangle.** With the gate fixed, the overlay stays live
   during targeting and `on_push_event` keeps swallowing left presses inside the knobs
   (`1355,253`) / (`1417,253`), the counter and the artillery button (`1292.5,280.5`). That
   matches what is drawn; a native missile-target click on the map elsewhere is unaffected.
2. **Two targeting modes at once.** The artillery button opens the shelling city-pick mode,
   which also consumes map clicks. If the player presses it while a warhead is armed, both
   modes would compete for the same click. Refuse `open_menu()` while
   `MAP_TARGET_TOOL != 0` (or cancel missile targeting first) instead of hiding the button.

`MAP_DETACH` is the same class of flag: `Escadra_DetachShips` (`0x1402017a0`) ends by calling
`selectMissileType`, `setMissionBackground?` and `PlayerFleet_UpdatePartStock`, i.e. it
refreshes the panels it leaves visible. If the maintainer's rule is "the overlay follows the
panels", `MAP_DETACH` should go the same way; that is a separate, one-line decision with the
same evidence.

## 9. Confirmed / uncertain

Confirmed:

* `MAP_TARGET_TOOL` is written only by the six sites in §3, and read only by `GUI_ClickFunc`
  (six target-click blocks) and `combatEvents`.
* The sustaining writer is `Hud_DrawMissileRangeIndicator` (`0x14027c476` / `0x14027c5b7`),
  reached from `Hud_DrawPauseOverlay` (`0x14022961a`) via `Hud_DrawZoomViewOverlay`
  (`0x140315add`), itself called at `0x14030cd58` before the stage loops and M11; and again
  from `Gui_RenderElementPass` (`0x140150f6e`) while `MAP_CHART` is drawn.
* The state it represents is "one or more `MAPMODE_MISSILE_SW` (children of `MAPMODE_FLEET`)
  have `gui_i1 != 0` and a missile link"; it is the missile-aiming mode.
* No panel element is hidden, deactivated, faded or rebuilt when the flag goes 1. The only
  per-element changes are the switch/fire-button `gui_i1`, `alarm`, `alarmColor` and sprite
  animation.
* The range ring, guides and reticle are immediate geometry from
  `Hud_DrawMissileRangeIndicator`, not GUI elements; the map stage loops and the cursor
  transform are unaffected.
* In game, the targeting dump (#13) has every panel active and only the CCU overlay hidden.

Uncertain / not read:

* The exact ancestor name compare of the second `GUI_ClickFunc` target block
  (`0x140132a42`); the other five are `MAP_MAP`, `MAP_ESCADRA`, `MAP_MISSILE`, `MAP_CRAFT`,
  `MAP_RADIOGRAMM`.
* The semantic names of `+0xe08`, `+0xe40`, `+0xe50` beyond the decompiler's
  `alarm`/`alarmColor`/alarm timing; no struct definition was verified field by field.
* Whether both `Hud_DrawPauseOverlay` call sites run on every frame (the `MAP_CHART` one is
  inside the oversized `Gui_RenderElementPass`; only its call window was read).
* The full body of `VideoTask_RenderMapScene`, `GUI_initializeFleetMapGui`, `Gui_RenderElementPass`
  and `Screen_UpdateLevelSeria` was not decompiled; every claim above comes from call/xref
  evidence and bounded windows.
* `SCENE_FLAGS[1]` (`0x147fc6fda`) was not identified.

## 10. Rename and improvement suggestions

| address | current | suggested | evidence |
|---|---|---|---|
| `0x140228e60` | `Hud_DrawPauseOverlay` | `Map_DrawOverlayAndPauseText` | it is called every map frame and draws markers, labels, radar arcs and the missile ring; pause text is one branch of it |
| `0x1402429f0` | `changeMissileType` | `MissileTargeting_Cancel` | destroys `MISSILE_MARK*`, zeroes `MISSILE_TARGET`, restores the cursor tooltip and clears the flag |
| `0x147fc6fd7` | `DAT_...` / CCU `MAP_TARGET_TOOL` | `MAP_MISSILE_AIMING` | it is "a warhead is armed", not a generic target tool |
| `0x143a13e08` | `ACTIVE_DIALOG` in CCU | `DRAGGED_ELEMENT` | set only by `Gui_SetActiveElement` from the drag handler, cleared on release |
| `0x140187260` etc. | — | — | no further renames proposed |

None of these were applied.

## 11. Remaining questions

* Does the `MAP_CHART` `Hud_DrawPauseOverlay` call double-draw the ring in the same frame as the
  `Hud_DrawZoomViewOverlay` call? Both run before M11, so it does not affect CCU's gate, but
  the z-order of the two draws is unread.
* Is `MAP_DETACH` visually different from targeting in the mission panel (i.e. does the game
  dim anything during detach)? `Escadra_DetachShips` only refreshes panels.
* Which writer sets `0x1403bd0a0` at runtime, if any; the image byte is 1 and no writer was
  found, so the skip branch appears dead in the shipped build.
