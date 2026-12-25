# Ghidra changes, 2026-12-07 (strategic-map GUI shake, knob shadow, sprite lightness)

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`),
image base `0x140000000`.

**This pass changed nothing in the program.** No renames, no plate comments, no EOL
comments, no bookmarks, no functions created, no save. Every call was read-only
(`decompile_function`, `search_strings`, `get_xrefs_to`, `list_globals`,
`get_assembly_context`, `inspect_memory_content`). The program was already on 1.163
and was not switched.

The findings are filed in
[hf_graphics/strategic-map-gui.md](../../hf_graphics/strategic-map-gui.md). This log
records what was read, so a later pass can tell re-read evidence from new evidence.

## Read

| address | function | why |
|---|---|---|
| `0x1402641f0` | `Gui_ApplyMapModePanelShake` | The map-mode panel shake. Formula, the nine shaken identifiers and their factors, the `+0x488` / `+0x48c` base position. |
| `0x14026af80` | `UpdateZoom` | Sole caller of the shake (`0x14026c89f`). Zoom easing, `FAST_SHAKE_*` / `SLOW_SHAKE_*` decay, the `MAP_CHART` existence check. |
| `0x1401e2300` | `initializeFleetMapGui?` | The whole strategic-map GUI tree; the `radio_switch_01_sh` + `radio_switch_01` stack for `MAPMODE_FUEL_HANDLE` and `MAPMODE_MISSILE_TYPE_SELECT`; the `+0x488` priming; the `opacity` and sprite-scale writes on `MAP_CHART`, `MAPMODE_SHADOW` and `MAPMODE_FLEET`. |
| `0x1402e02c0` | `Sprite_PrepareRenderQuad` | The only place a `Body` sprite's quad colour is built. Answers the "does anything change lightness" question: alpha from `opacity`, plus the `ambient` scalar into quad `+0x16c`; no tint or gain. |
| `0x1400852b0` | `TextureSingle_CreateFromMemory` | `D3DX11CreateTextureFromMemory` with a null load-info pointer: no colour processing on `Media/Tex` atlases. |
| `0x14008cd10` | `ShaderDefault_EmitQuad` | Passes the vertex colour through unchanged. |
| `0x140170230` | `loadMediaByName_` | `GetAnimation(manager, name)`; bucket 8, vtable slot `+8` on the found record. |
| `0x140172aa0` | `Gfx_QuadRenderEx` | `(quad, x, y, rotation, hscale, vscale)`; `vscale == 0` means "use `hscale`". |
| `0x1402924e0` | `MapSky_ComputeBrightnessAtPoint` | Map-sky scatter brightness. Not related to `Mapmode2` art. |
| `0x1401b2320` | `handleLightShifts?` | Screen-space light grid accumulation. Not related to `Mapmode2` art. |
| `0x14004e220` | `Body_ComputeTintColourAndDraw` | Part-category/health tint for battle parts. Not the map GUI. |
| `0x1402566c0` | `Gui_SetScreenShade` | The shared screen-shade helper; globals `0x143a1196c`, `0x143a11968`. |
| `0x140292a90` | `Get_Profile_` | Read inside `Gui_RenderElementPass` for the `MAP_MAP` ramp. |
| `0x140244ae0` | `Game_TogglePauseForActiveProfile` | Appears in the `Gui_RenderElementPass` listing after the `MAP_CHART` compare; the association looks wrong and was not chased. |

## Read but not decompiled

| address | function | note |
|---|---|---|
| `0x14014f370` | `Gui_RenderElementPass` | Timed out twice (60 s and 600 s). The `MAP_MAP` time-of-day ramp was read from assembly at `0x140150f90`–`0x1401511fb` instead, including the four ARGB stops and the `pow(\|cos(pi * hour / 12)\|, 0.5)` blend. The rest of the function is unread. |

## Read by instruction scan, not decompilation

`Gui_RenderElementPass` `0x14014f370` did not decompile: `decompile_function` timed out at
60 s and 600 s, and `force_decompile` timed out too. A bounded read-only Java script
(`run_script_inline`, no transaction) iterated its 6,642 instructions and filtered on the
sprite-colour and body-opacity offsets. Same technique works on `!ClickFunc`, which is
8,000+ lines. Hits:

| address | instruction | meaning |
|---|---|---|
| `0x140150fceb` | `MOVSS XMM0,[R15 + 0x98c]` | body opacity read |
| `0x140151253` | `MOVUPS [RAX + 0x118],XMM0` | sprite colour write, `MAP_SKY` branch |
| `0x14015141a` | `MOVUPS [RAX + 0x118],XMM0` | sprite colour write, `MAP_SKY2` / `MAP_SKY3` branch |
| `0x1401512e7` | `CALL Get_Profile_` | start of the four-stop ramp |
| `0x14015132b` | `CALL 0x1402161e0` | `Gfx_LerpColour4ByTimeOfDay` |
| `0x1401513ac` | `MOVSS [0x1403bd690],XMM2` | the brightness scalar, its only writer |

The standing list of bodies that need this route instead of `decompile_function` — `!ClickFunc`,
`Gui_RenderElementPass`, `creatureLogic`, `mainDialogWithChoices`, `SomethingWithLevelSerias`,
with their body spans and what works — now lives in the workspace `AGENTS.md` under
"Oversized functions".

The same scan over the other targets found no colour writes in `Sprite_PrepareRenderQuad`,
one opacity read in `Sprite_UpdateAnimation` (`0x1402e22d7`, `[RCX + 0x110]`), the colour
pointer `LEA R10,[RCX + 0x118]` in `Hud_DrawSpriteAt` (`0x1402e0be3`), and the three
`Sprite_SetProperty` colour writes at `0x1402df65e` / `0x1402df6a5` / `0x1402df6ec`.

## Globals confirmed

| global | address |
|---|---|
| `ZOOM_LEVEL` | `0x1403c11c4` (a second label of the same name sits at `0x1403c11cc`) |
| `TARGET_SCREEN_X` / `_Y` | `0x148075ce8` / `0x148075cec` |
| `FAST_SHAKE_X` / `_Y` | `0x148075cf0` / `0x148075cf4` |
| `SLOW_SHAKE_X` / `_Y` | `0x148075cf8` / `+4` |
| `YANK_SHAKE_Y` | `0x148075d04` |
| cached shake vector | `0x143a2c5e8` / `0x143a2c5ec`, guard `0x143a2c5f0` |
| `TIME_OF_DAY` | `0x143a119d0` |
| `MAP_SKY` brightness scalar | `0x1403bd690`, only writer `0x1401513ac`, range 0.85..1.0 |
| `HGE` | `0x143a119e0`, written by `Init_HGE` |
| `newValidHGE` | `0x1439e8670`, written by `GfxQuad_Constructor` `0x140171de3` from `CreateHGE(0x180)` |

Constants read for the `MAP_SKY` ramp: `0x1403c1268` = 0.02, `0x140352810` = 5.0,
`0x14035b8e0` = 0.85, `0x1403524d8` = 1.0, `0x14035de14` = 22.0, `0x14035de10` = 18.0,
`0x140354814` = 12.0, `0x14035280c` = pi.

## Button states and the cursor (read-only)

Two questions answered for `hf-ccu` v0.3.9. Full write-ups:
[gui-button-states.md](../../../hf_graphics/gui-button-states.md) and the cursor section of
[strategic-map-gui.md](../../../hf_graphics/strategic-map-gui.md).

**Clicked state.** There is no "draw the clicked button" function. A GUI element stores four
media names and one resolved media object; `Gui_ResolveMediaName` (`0x14016bc70`) compares the
name with the cache at `+0xa98` and, on a mismatch, calls `Media_FindByNameAndApply`
(`0x140170270`), which resolves the record through `CopyNameIntoMedia_` (`0x140178950`, bucket
`0xb`) and tail-calls the record's vtable `+8` with the element. The state fields and their
writers:

| field | offset | written by |
|---|---|---|
| `backname` | `+0xab8` | `Gui_DeactivateElement` `0x14012ece0` (vtable `+0x320`) |
| `backnameFocus` | `+0xad8` | `Gui_OnHoverEnter` `0x14012da30` (vtable `+0x120`), `GUI::_HandleClick` `0x14012d050` |
| `backnameUse` | `+0xaf8` | `Gui_StartElementDrag` `0x14012cf20` (vtable `+0x110`) — the pressed state |
| `backnameChecked` | `+0xb18` | `Gui_ActivateElement` `0x14012d210` (vtable `+0x318`) |
| `mediaHandle` | `+0xb78` | every one of the above, through `Gui_ResolveMediaName` |

`Body_ConfigureGuiShell` (`0x14016a350`, GUI vtable `0x140360ed8` slot `+0x2c0`) writes them;
`Gui_CreateStdChild` (`0x140202e30`) passes `"gui_std"`, `"gui_std_focus"`, `"gui_std_click"`
and the font `"flash_large_shadow"` at scale 1.0. A scan of `Gui_RenderElementPass`
(`0x14014f370`, 6,642 instructions) found **no** read of `+0xad8`, `+0xaf8`, `+0xb18`, `+0xb78`
or `+0xc7d`: it reads `+0xd88` (font name), `+0xda8` (font scale), `+0xca0` and `+0xab8`.

The first pass of this note concluded from that scan that "the state art reaches the screen
through the element's shell quad". **That was wrong**, and the correction below replaces it: the
render pass does not draw the state art at all, because the state art is not a sprite.

**Clicked state — corrected.** There is no clicked *texture* anywhere in `Media/Tex`. The state
art is a `Distortion` resource in `Media/Dst/distortion.res`: `gui_std` (rect `1,1,32,32`),
`gui_std_click` (`34,1,32,32`) and `gui_std_focus` (`67,1,32,32`), all `mesh=4,4`, from the
256x256 `Media\Dst\distortion.png`. The `gui_std_click` cell is the same rounded frame with a
light grey interior — that fill is the pressed look. The `.res` keyword table at `0x1403be8f0`
maps `Distortion` to id `0x16`.

The chain, all read-only:

| step | function |
|---|---|
| parse the block into a 0x158-byte descriptor, vtable `0x140366d00`, `rect` at `+0x120..+0x13c`, `mesh` at `+0x140`/`+0x144` | `TextGrid_ParseResourceBlock` `0x1401794b0` |
| find the descriptor by name | `CopyNameIntoMedia_` `0x140178950` |
| descriptor vtable `+8` = create and cache the live object at descriptor `+0x90` | `TextGrid_CreateObject` `0x140178ed0` |
| store the object at `element->mediaHandle` `+0xb78` | `Gui_ResolveMediaName` `0x14016bc70` |
| **draw it every frame** | vtable slot `+0x2c8`: `TextGrid_LayoutProjected` `0x140168410` (GUI vtable `0x140360ed8`) or `Body_DrawTextGrids` `0x140168c00` (Body vtable `0x1403615c8`) |
| position one cell | `TextGrid_SetCellPosition` `0x14016de30` |
| colour one cell | `TextGrid_SetCellColour` `0x14016de00` |
| submit the cell quads | `TextGrid_DrawCells` `0x14016da50` → `(*DAT_1439e8228->vtable[+0x2e0])(DAT_1439e8228, quad)` |

`TextGrid_InitCellGrid` `0x14016d5b0` allocates `cols * rows` cells of 0x58 bytes, keeps the
column count at `+0x8` and the row count at `+0xc`, and sets the global
`DAT_1439e8228 = CreateHGE(0x180)` — a third HGE instance, alongside `HGE` `0x143a119e0` and
`newValidHGE` `0x1439e8670`. `TextGrid_LayoutProjected` tints the mesh with the element colour
`+0xb80` / `+0xb84` / `+0xb88` and the opacity `+0x98c`; `Body_DrawTextGrids` uses white with the
same opacity.

Which state is loaded is decided by the four name fields, as recorded in the earlier section:
`Gui_StartElementDrag` `0x14012cf20` resolves `backnameUse` `+0xaf8` on press,
`Gui_OnHoverEnter` `0x14012da30` resolves `backnameFocus` `+0xad8`, and
`Gui_ActivateElement` / `Gui_DeactivateElement` resolve `backnameChecked` `+0xb18` /
`backname` `+0xab8`.

**Cursor.** `Gui_ShowCursor` (old name `Gui_ShowCursorTooltip`) (`0x1401c5b40`) creates the cursor body with
`stage = 0x45`, name `"cursor"`, `gui = 1`, `scalable = 0`, and points the global link
`0x1403c0d38` at it (`SetLink` `0x140194de0` keeps the node at `+0x8`). The map scene's stage
loop runs `0x3c..0x45` and calls `Body_UpdateRenderTransform` (`0x14004dd50`) per body just
before drawing it, so the cursor is the last body before the M11 seam `0x14030dae4` — which is
why a seam sprite covers it. The tooltip text is drawn at stage `0x3e`
(`0x14030d74e`..`0x14030d92c`).

**Native input for a mod-drawn overlay** (v0.3.13). Full write-up in
[strategic-map-gui.md](../../../hf_graphics/strategic-map-gui.md), "Native input sources for a map
overlay".

* The mouse is the first 0xf0-byte input-device record, but `0x1439e9388` is the vector's **begin
  pointer** (`0x1439e9390` is the end), so the record must be dereferenced before its fields are
  read: delta `+0x80`/`+0x84`, wheel `+0x90` (float, zeroed at the start of `SomethingInputTask`
  `0x14018dbf0`, so valid all frame), left-button latch `+0xa8`, other button `+0xa9`.
  `InputTask_Constructor` `0x140184fb0` labels index 0 `KEYBOARD` and appends one `Input_Joystick`
  per SDL joystick, but all mouse events (cases 3 to 6) go to index 0.
* `HGE_Impl::Input_PushEvent` `0x140173910` is the single entry point for every input event
  (`(hge, eventType, key, flags, modifiers, x, y)`; record `type +0x0`, `key +0x4`, `modifiers +0x8`,
  wheel `+0x10`, x `+0x14`, y `+0x18`; queue head `hge+0xb08`). `Input_GetEvent` `0x1401737e0` (HGE
  vtable slot `+0x2c0`, qword at `0x1403675b0`) pops it and `SomethingInputTask` `0x14018dbf0` is
  the only drain. The raw-input handler (`0x14017e6b0` onwards) maps `usButtonFlags` to type 3 / 4
  with `key` 1 = left, 2 = right, 4 = middle, 5 / 6 = the extra buttons, and type 6 with the notch
  delta for the wheel; the window procedure pushes types 1, 2 and 5. `SomethingInputTask` switches
  on 1 to 6 only, so rewriting an event's type to 0 swallows it without touching the engine's key
  state or its `SetCapture` / `ReleaseCapture`.
* `setMissionBackground?` `0x1402743b0` builds the mission panel's ship cards. `Body_ConfigureGuiShell`
  (GUI vtable `+0x2c0`) is `(body, name, x, y, width, height, id, backname, backnameFocus,
  backnameUse, font, fontScale)`; `MAPMODE_MISSION_SHIP_CANVAS` is created at `0x1402747c2` with
  `gui_std` / `gui_std_focus` / `gui_std_click` and a **75 x 50** rect (`0x140354850` = 75.0,
  `0x140352824` = 50.0), smaller than its 96x85 `detachment_button` plate. Its second sprite is
  `button_03_on` (Static2 3,4038,80x54), part of the base art, only re-applied on a click by
  `handleRadioPanelSounds_` `0x140159095` and `Gui_ApplyMissionShipMapMode` `0x1401bc500`.
  `SetBackground_` `0x14001be50` is `(gui, markerId, name, scale, isFile, insertIndex)` and stores
  `markerId` in the sprite's `+0x114`, which is a sort key / HUD-marker id, not a draw gate.
* `TextGrid_LayoutProjected` `0x140168410` reads only `+0x218`/`+0x21c` (size), `+0x91c`/`+0x91d`/
  `+0x91e` (`gui`/`scalable`/`shakeEnabled`), `+0x95c`/`+0x960` (projected position), `+0x98c`
  (opacity), `+0xb78` (grid) and `+0xb80`/`+0xb84`/`+0xb88` (colour); it lays the 4x4 mesh out as a
  nine-slice (outer cells 11.66 px, index 2 at `size - 10.666667`, index 3 at `size`) and submits
  through `TextGrid_DrawCells` `0x14016da50`. `Media_FindByNameAndApply` `0x140170270` returns the
  live object, so a `Distortion` name yields its `TextGrid`.
* Knob turns play `playSFXSound_(0xb, "switch_on", Level_m_world, 15.0, pitch)` from
  `variousRadioIRSTPanels?` `0x140159440`: pitch 1.0 for the radio signal knob, 0.7 for the map-mode
  knobs (`0x14015a5b5`) and 1.2 for the band knob. `switch_metal` is the map-instrument sound from
  `Sound_UpdateMapInstruments` `0x14013f4f0`, played at volume 10.0.
* `Gui_BuildQuitMenu` `0x1401ecb10` is the ESC menu: a `QUIT_BLACK` shade at stage `0x45` with
  `opacity = 0.3` plus the `QUIT_*` buttons. Anything drawn after the stage loop sits above that
  shade.
* `HIDS_SetActive` `0x14018d760` sets the latch on button-down and clears it on button-up, calling
  `Map_HandleMouseInput` `0x140186ad0` **on release**. A button-down while a GUI element is active
  goes to that element's vtable `+0x308` and never reaches the latch.
* `Radio_HandlePanelClick` `0x14012ee40` (GUI vtable `+0x2b0`) → `variousRadioIRSTPanels_`
  `0x140159440` turns a knob by adding `delta * mouseWheel / divisor` to the rotation field
  **`+0x60`** of every sprite in the element's vector (`+0x8c0`/`+0x8c8`) and wrapping to
  `[-pi, pi]`. Divisors: `MAPMODE_FUEL_HANDLE` 10, `MAPMODE_RADAR_BEARING` 15,
  `RADIO_BEARING_SWITCH` 20, `MAPMODE_IRST_BEARING` 30. `mouseWheel` = `0x1403c0e0c`, 1.0.
* `playSFXSound_` `0x1402e30e0` is `(channel, name, owner, volume, pitch, fade, pitchScale, flag,
  falloff, flag, persistent, pan, flag) -> float`; the vanilla button press is
  `playSFXSound_(0xb, "switch_press", Level_m_world 0x147fc6f88, 80.0, 1.0, 0, 0, 0, 0, 0, 0, 0.0, 0)`
  (`handleRadioPanelSounds_` `0x140158ec0`, `playGUISFX_` `0x140252660`, `!ClickFunc`).
  `Sound_UpdateMapInstruments` `0x14013f4f0` plays `"switch_metal"`. An unknown name only logs
  `ERR: SX::play failed to get effect = %s`.
* The screen half extents are `graphicsFrameWidth * 0.5` / `graphicsFrameHeight * 0.5`
  (`0x1403527a4` = 0.5), written by `CInit_DAT_14801fd10` `0x1400049e0` and `setupVideoTask?`
  `0x1402e7abc`; the cursor body position `+0x128`/`+0x12c` is centre-origin.

## Applied to the program (2026-12-07, with the user's approval)

The work above was read-only until this section. Applied through the MCP bridge
(`rename_label`, `set_comment` type plate, `set_plate_comment`); the program was **not** saved,
and the 1.163 program lock was never broken.

| address | old name | new name | plate |
|---|---|---|---|
| `0x1403bd690` | `DAT_1403bd690` | `MAP_SKY_BRIGHTNESS` | steps of 0.004, clamped 0.85..1.0, only writer `0x1401513ac` |
| `0x143a2c5e8` | `DAT_143a2c5e8` | `PANEL_SHAKE_CACHED_X` | cached map-mode panel shake X, only `Gui_ApplyMapModePanelShake` |
| `0x143a2c5ec` | `DAT_143a2c5ec` | `PANEL_SHAKE_CACHED_Y` | same, Y |
| `0x143a2c5f0` | `DAT_143a2c5f0` | `PANEL_SHAKE_INIT_GUARD` | passed to `_Init_thread_header` `0x140334754`; it is a thread-safe-static init guard, not a frame stamp |
| `0x143a119d0` | `DAT_143a119d0` | `TIME_OF_DAY?` | hour of day, name inferred from its uses (the `?` follows the `TARGET_SCREEN_X?` convention) |
| `0x147fc6fcb` | `DAT_147fc6fcb` (kept) | — | plate only: "NOT a usable title-screen gate", with the four inconsistent writers |
| `0x14014f370` | `Gui_RenderElementPass` (kept) | — | existing plate kept, plus a paragraph: does not decompile, and its only sprite-colour writes are `0x140151253` / `0x14015141a` |

Two notes on how this went:

* `set_global` and `rename_or_label` refuse the project's own global style — they demand a
  `g_` prefix and Hungarian type prefixes (`missing_g_prefix`). `rename_label` accepts it with a
  snake_case warning, which is how `ZOOM_LEVEL`, `FAST_SHAKE_X` and `TARGET_SCREEN_X?` are in
  the program already. Do not fight the validator with a script for this.
* The data types were left as `undefined4`; only names and plates were changed. Four of the
  five are read with `MOVSS`, so they are floats, but retyping was not part of what was approved.

## Strings confirmed

| address | value | note |
|---|---|---|
| `0x14036ccc8` | `radio_switch_01` | 7 xrefs |
| `0x14036cce8` | `radio_switch_01_sh` | 5 xrefs |
| `0x14036da48` | `paper_01` | 1 xref, `initializeFleetMapGui?` |
| `0x14036da58` / `0x14036da68` / `0x14036da78` / `0x14036da88` | `paper_corner_01` / `paper_left_01` / `paper_up_01` / `paper_down_01` | |
| `0x14036db30` | `fleet_panel_01` | 1 xref, `initializeFleetMapGui?` |
| `0x140364dd8` | `MAP_CHART` | `!ClickFunc`, `UpdateZoom`, `initializeFleetMapGui?`, `Gui_RenderElementPass` |
| `0x140364b98` | `MAP_MAP` | 10 xrefs, all map-world readers |
| `0x1403661f8` / `0x140366200` / `0x140366210` | `MAP_SKY` / `MAP_SKY2` / `MAP_SKY3` | the only elements whose sprite colour `Gui_RenderElementPass` writes |
| `0x140363c40` / `0x140363c60` / `0x140363c70` | `MAPMARK_MARK` / `MAPMARK_RULER1` / `MAPMARK_DEVIDER1` | |

`Mapmode2`, `Mapmode1`, `Mapmode3` and `map_01` do **not** appear as strings in the
executable; the atlases are reached only through the runtime `.res` registry.

## Not done

- No name, comment or bookmark was written. `Gui_ApplyMapModePanelShake`,
  `UpdateZoom`, `Sprite_PrepareRenderQuad`, `Gui_RenderElementPass`,
  `MapSky_ComputeBrightnessAtPoint` and `initializeFleetMapGui?` already carry usable
  Ghidra names, so no rename was needed.
- `Gui_RenderElementPass` remains only partially read.
- Nothing here is in-game verified. The shake formula and the `Mapmode2` lightness
  conclusion are **[code]** only.
