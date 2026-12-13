# Ghidra changes, 2026-12-13: strategic-map GUI name state and `GUI_WheelFunc`

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`),
image base `0x140000000`.

**This pass changed nothing in the program.** No renames, no plates, no comments, no
save. Every call was read-only (`get_function_by_address`, `get_plate_comment`,
`decompile_function` with `force_decompile` for `GUI_WheelFunc` and `GUI_HandleWheel`).
The names below were already in the program; the notes are what lagged behind.

Related: [GUI render study](../../findings/gui-render/README.md),
[strategic-map GUI guide](../../../hf_graphics/strategic-map-gui.md),
[GUI change log 2026-12-07](../2026-12-07/ghidra-changes-2026-12-07.md).

## What the CCU work renamed in this area

The 2026-12-09 GUI annotation pass named `GUI_ClickFunc`, `GUI_HandleClick`, `GUI_Load`,
`GUI_CopyConstructor`, `GUI_DefaultConstructor` and the GUI vtable slots (its own record is
[annotation-functions.md](../../findings/gui-render/native/annotation-functions.md)). The
strategic-map/CCU work then renamed the knob and map-panel functions below. The current
program is the authority:

| current name | entry | name used by older notes | basis |
|---|---|---|---|
| `GUI_HandleWheel` | `0x14012ee40` | `Radio_HandlePanelClick` | wheel dispatcher; comment starts `Was Radio_HandlePanelClick` |
| `GUI_WheelFunc` | `0x140159440` | `variousRadioIRSTPanels?` | force-decompiled 2026-12-13 (below) |
| `GUI_initializeFleetMapGui` | `0x1401e2300` | `initializeFleetMapGui?` / `initializeFleetMapGui_` | `get_function_by_address` |
| `GUI_InitializeElintPanel` | `0x1401d9bf0` | `displayElintPanels?` | `get_function_by_address` |
| `Gui_CreateRadarBackground` | `0x1401ed460` | `createRadarBackground?` | `get_function_by_address` |
| `Map_RenderSky` | `0x1401e1750` | `renderMapSky?` | plate starts `(was renderMapSky?)` |
| `Map_RenderSkyLayers` | `0x1402fbdb0` | `renderMapSkyLayers?` | `get_function_by_address` |
| `Map_HandleMouseInput` | `0x140186ad0` | `handleMouseInput?` | `get_function_by_address` |
| `MapUi_SelectFleet` | `0x140251fd0` | `selectFleet?` | `get_function_by_address` |
| `Map_SetSelectedObject` | `0x1402521c0` | `setSelectedObject?` | `get_function_by_address` |
| `MapObject_UpdateVisibilityAndZoom` | `0x140054380` | `updateVisibilityAndZoom?` | `get_function_by_address` |
| `Gui_Draw` | `0x140166420` | `Gui_DrawAmmoPanel`, `GUI::Draw` | 2026-12-09 review; entry is the function, `0x140361110` is vtable `+0x238` |
| `Body_Draw` | `0x14004bed0` | `handleAmmoInBattle?` | plate starts `(was handleAmmoInBattle?)` |
| `Body_AddSprite` | `0x14001be50` | `SetBackground?` / `SetBackground_` | current prototype `Sprite*(Body*, int, char*, float, bool, int)` |
| `Panel_Draw` | `0x140167310` | old notes quoted `0x1401675ce` (inside it) | `get_function_by_address` |
| `playSFXSound` | `0x1402e30e0` | `playSFXSound_` / `playSFXSound?` | `get_function_by_address` |
| `playGUISFX?` | `0x140252660` | `playGUISFX_` | `get_function_by_address` |
| `handleIRST?` | `0x1401db7c0` | `handleIRST_` | `get_function_by_address` |
| `setMissionBackground?` | `0x1402743b0` | `setMissionBackground_` | `get_function_by_address` |
| `Escadra_UpdateMapMarkers` | `0x14011a320` | `Escadra_[UpdateMapMarkers]` | `get_function_by_address` |
| `Sound_UpdateMapInstruments` | `0x14013f4f0` | `Sound_[UpdateMapInstruments]` | `get_function_by_address` |
| `Screen_UpdateLevelSeria` | `0x1402ac970` | `SomethingWithLevelSerias` | name-only check; body is the 11,166-line decompile in [seria/](seria/README.md), not re-read here |

`Gui_SetupPropsSecondaryMapModes` (`0x14012db80`, the 16-byte thunk) and
`setupPropsSecondaryMapModes` (`0x140146840`, the per-frame body) are both current names.
The rename to `Gui_RefreshElementProperties` remains a **suggestion**, not a program change.

## `GUI_HandleWheel` and `GUI_WheelFunc` (force-decompiled)

`GUI_HandleWheel` is the small dispatcher:

```c
bool GUI_HandleWheel(GUI *element, float delta, undefined8 ctx)
{
  if (virtual_is_active(element) && element->wheelable /* +0xa3b */) {
    Frame_ResetCounter();
    GUI_WheelFunc(ctx, element, delta);
    return true;
  }
  return false;
}
```

`GUI_WheelFunc` is a **guid-dispatched wheel handler**, not a radio panel builder. The old
plate ("builds and updates the radio/IRST instrument panels and their contact messages")
describes the pre-rename guess and is wrong. It switches on the element identifier and:

| identifier | wheel effect |
|---|---|
| `RADIO_SCAN` | rotates every sprite by `delta/15`; updates `RADIO_1439220f8` by `sign * powf(abs(delta), mouseWheel*4)/100`, clamped to `[DAT_1403c0dd4, DAT_1403c0dd8]`; tutorial triggers `TUTORIAL_RADIO` / `TUTORIAL_RADIO_BAND`; `switch_on` pitch 1.2 |
| `RADIO_BEARING_SWITCH` | rotates every sprite by `delta/20`; updates `RadioBearing_` wrapped to ±π |
| `RADIO_ENIGMA` | advances `guiI1` by `delta`, stores `Profile.enigmaSet[guiI2]`, rebuilds the `NOTE_MINI_PNL` contact message; `switch_on` pitch 1.0 |
| `MAPMODE_RADAR_BEARING` | rotates every sprite by `(delta * mouseWheel)/15`; writes `PLAYER_ESCADRA_->radarSector` |
| `MAPMODE_IRST_BEARING` | rotates every sprite by `(delta * mouseWheel)/30`; writes `PLAYER_ESCADRA_->irstSector` |
| `MAPMODE_FUEL_HANDLE` | reads `MAPMODE_MISSION_FUEL`, adds `delta * mouseWheel * 5`, clamps 0..100, writes it back, rotates every sprite by `(delta * mouseWheel)/10`, repads the text, calls `addShipsToSilentStrikeGRP?` |
| `MAPMODE_MISSILE_TYPE_SELECT` | two GUI vtable `+0xb` calls, rotates every sprite by `(delta * mouseWheel)/5`, then `selectMissileType()` |

Every branch except `RADIO_SCAN` (pitch 1.2) and `RADIO_ENIGMA` (pitch 1.0) ends at the same
`switch_on` call with volume 15.0 and pitch 0.7 — including `RADIO_BEARING_SWITCH`. `mouseWheel`
is the global at `0x1403c0e0c`.

This matches the CCU v0.3.72 wheel hook: the mod intercepts `GUI_WheelFunc`, matches its
two knobs, turns the angle by `wheelDelta * mouseWheel / 10`, and returns early.

## Plate/name mismatches left in the program

These are recorded, not fixed:

* `GUI_WheelFunc` (`0x140159440`) still carries the `variousRadioIRSTPanels` plate
  (contact message, frequency formatting, `TUTORIAL_RADIO_IN_4`). The decompiled body is
  the wheel dispatcher above; the radio/IRST panel work is reached from the contacts, not
  this entry.
* `GUI_HandleWheel` (`0x14012ee40`) says `Was Radio_HandlePanelClick` but its plate still
  describes a click handler (`element`, `button`, `ctx`, "returns 1 when handled"). The
  body is `(GUI*, float delta, undefined8 ctx)` and returns `bool`.
* The `/EH` funclet labels in the `0x140340e50`–`0x140340f10` range still carry the old
  `variousRadioIRSTPanels_EhCleanup_*` base name. They are funclets of `GUI_WheelFunc`;
  the base label was not rewritten when the function was renamed.

A later write pass should replace those three plates and the funclet base names. No
rename is needed: the function names themselves are correct.

## Notes updated in the same pass

* [02-map-gui-lifecycle.md](../../findings/gui-render/02-map-gui-lifecycle.md),
  [03-signatures-and-call-sites.md](../../findings/gui-render/03-signatures-and-call-sites.md)
  and the `native/` notes now use the current names.
* [strategic-map-gui.md](../../../hf_graphics/strategic-map-gui.md) §"How a native knob
  turns" now names `GUI_HandleWheel` → `GUI_WheelFunc` and lists the per-identifier state
  each branch writes.
* [custom-gui-implementation.md](../../../hf_graphics/custom-gui-implementation.md) now
  points `Gui_Draw` at `0x140166420` (vtable `+0x238` slot `0x140361110`) and `Panel_Draw`
  at `0x140167310`.
* The `SomethingWithLevelSerias` → `Screen_UpdateLevelSeria` rename was applied to current
  notes only; the dated 2026-12-13 seria decompile keeps its original output filename and
  now says the name was checked without re-reading the body.
