# Strategic-map watch red alarm ring (Steam 1.163)

Program: `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`.
Study date: 2026-12-18. Read-only static analysis; no Ghidra names/comments/saves were changed.

Scope: the strategic-map **watch** in the radio panel (`RADIO_PANEL`, face sprite
`"clock"`, hand gauge `MAPMODE_CLOCK_HR`) and the red alarm overlay shown after a raised
alarm / failed silent strike. This extends the `MAPMODE_CLOCK_HR` row in
[`element-pass-semantics-a.md`](element-pass-semantics-a.md) and
[`05-gui-render-element-pass.md`](05-gui-render-element-pass.md) with the watch creation,
state writer, decay, and silent-strike/alarm source path.

## Short answer

- The watch is **not tinted or recoloured**. `Gui_RenderElementPass` `0x14014f370`
  draws a separate pulsing **red annular sector** over `MAPMODE_CLOCK_HR`, then three
  white hint strings (`ALERT_HINT1/2/3`: `ALARM RAISED` / `SILENT STRIKE` /
  `IS IMPOSSIBLE`).
- Red sector colour is hard-coded **`0xffdd2727`** (`R=221,G=39,B=39`) at
  `0x14014f6c3`, passed to `Gfx_DrawArcRing` `0x14024af20` at `0x14014f6ea`.
- Gate: `Profile.alert` (`Profile + 0x2f8`, registered property `m_alert`) `!= 0` **and**
  trigger `"TUTORIAL"` value `== 0` (non-zero suppresses the hints/ring).
- `Profile.alert` is alarm duration in **game hours**: raised by
  `Tutorial_UpdateHuntedAlarm` `0x140253300` to `max(alert, 12.0)`; decays by
  `elapsed_seconds / 3600.0` in `renderStuffToMap_` `0x140229a80` (`0x14022a420`).

## 1. Watch UI path

| Item | Address / evidence |
|---|---|
| Radio panel + watch creation | `Gui_CreateRadioPanel` `0x1401f0b20`; face sprite `"clock"` at panel-relative `(-215, 417)` (`0x1401f0e3b`–`0x1401f0e56`); gauges `MAPMODE_CLOCK_HR` (`0x1401f143d`+) and `MAPMODE_CLOCK_MIN` (`0x1401f1550`+). HR uses two `clock_arrow_01` sprites; MIN two `clock_arrow_02`. |
| Fleet-map GUI copy | `GUI_initializeFleetMapGui` `0x1401e2300` also creates `MAPMODE_CLOCK_HR` (`0x1401e3b43`, `avion_arrow_clock_02`/`_01`) and `MAPMODE_CLOCK_MIN` (`0x1401e3c49`). Same identifier dispatch reaches the same render branch. |
| Per-frame hand value | `setupPropsSecondaryMapModes` `0x140146840`: `MAPMODE_CLOCK_HR` at `0x14014745d`–`0x14014749a` folds `TIME_OF_DAY` (`0x143a119d0`, float hours) into a 12-hour turn and sets gauge value via vtable `+0x2f0`; `Gauge_Draw` `0x140166260` rotates the hand. This pass does not touch colour or alert. |
| Red branch | `Gui_RenderElementPass` `0x14014f370`; name compare `"MAPMODE_CLOCK_HR"` at `0x14014f462`, body `0x14014f476`–`0x14014f95b`. |
| Gate 1 | `Get_Profile_` `0x140292a90`, `MOVSS XMM0,[RAX+0x2f8]` at `0x14014f47b`; zero skips to `0x14014f4fb`. |
| Gate 2 | `CreateTriggerVal(profile+0x3f0, "TUTORIAL")` at `0x14014f4e0`; reads `[node+0x30]` at `0x14014f4e8`; nonzero/NaN skips. |
| Sector angles | Start: `TIME_OF_DAY` folded into a 12-hour turn, mapped over `[-π,π]` (`*2π/12 + π`) at `0x14014f565`–`0x14014f5d6`. End: `fmod(TIME_OF_DAY + profile->alert, 24.0)` at `0x14014f5d6`–`0x14014f635`. If `profile->alert >= 12.0`, start `0` / sweep `2π` (`0x14014f686`–`0x14014f697`). |
| Pulse / render state | `Math_OscillateSin(10.0, 0.2, 1.0, 0.0)` at `0x14014f65a` (wall-clock phase); `Property_SetFloat(*(0x143a13a20)+0x1c0, 0.0)` around the ring (`0x14014f66e`–`0x14014f67c`) restored to `1.0` at `0x14014f948`–`0x14014f956`. |
| Ring call / colour | `Gfx_DrawArcRing` `0x14024af20` at `0x14014f6ea`; centre `&element+0x964`, radii `60.0` and `17.0`, step `0.1`, endpoint alphas = pulse, `screenSpace = 1`. Colour **`0xffdd2727`** from `MOV R13D,0xffdd2727` at `0x14014f6c3` (stored `[rsp+0x28]` at `0x14014f6c9`). |
| Hint text | `Font_SetupByName("flash_large")` at `0x14014f725`; keys `ALERT_HINT1/2/3` (`#ALARM RAISED`, `#SILENT STRIKE`, `#IS IMPOSSIBLE`) at `0x14014f734`/`0x14014f7e3`/`0x14014f88e`; drawn white via `Text_DrawSingleLineFormat` `0x14016f290`. |

No sprite tint, texture swap, animation/frame change, or element-field write occurs in this
branch. Other alarm mechanisms are unrelated: additive `Gui_DrawFlashOverlay` `0x1401680f0`
on `GUI.alarm +0xe08` (used by CCU's `radar_dot` lamp) and per-object `Mark.alert +0x190`
(strategic AI state, not read by the watch renderer).

## 2. State side: alert fields, writers, decay

`Profile` size `0x5e8`.

| Offset | Field | Evidence |
|---|---|---|
| `Profile + 0x2f8` | `float alert` (`m_alert`) | `Profile_RegisterProperties` `0x140297a60`, `LEA RBX,[RSI+0x2f8]` `0x140298d2c`, name copy length 7 `0x140298d50`. |
| `Profile + 0x2fc` | `float alertHr` (`m_alert_hr`) | Registered `0x140298d94`–`0x140298dd5`; set to `TIME_OF_DAY` on first raise. |
| `Profile + 0x300` | unnamed aux float | Reset by `Profile_ResetForNewGame` `0x1402a3aef`; written `0.1f` by `Tutorial_UpdateHuntedAlarm`; decayed alongside `alert`. No reader found in static scan. |
| `Profile + 0x304` | `float radioDuration` (`m_radio_duration`) | Confirms `+0x300` is unregistered. |

### Raise: `Tutorial_UpdateHuntedAlarm` `0x140253300`

- Input `XMM0` = minimum alert hours; both callers pass `12.0f` (`0x140354814`).
- On first raise (`alert == 0` at `0x14025333e`–`0x140253352`): localized header/voice
  `"Dronish_descent"`, `alertHr = TIME_OF_DAY`, aux `+0x300 = 0.1`, forces trigger
  `"TUTORIAL_HUNTED"`, optionally formats `"TUTORIAL_ALARM_1"` (English text says the enemy
  sent a warning message and garrisons will sound the alarm, with
  `<HANDSHOW_GUI=MAPMODE_CLOCK_HR>` pointing at the watch).
- Always ends with `profile->alert = max(profile->alert, 12.0)` at `0x140253738`–`0x14025374e`.

Two direct callers:

1. `Mark_UpdateIntel` `0x140119140` (`0x140119446`–`0x14011944a`, `12.0f`) — **failed
   silent strike / enemy warning path**. Requires an enemy-side Escadra/MapCraft mark with
   fleet intel contact (`intel+0x50` fleet) within the time-of-day visibility threshold
   ~75–100 km (`0x140119344`–`0x140119406`); only then plays morse and raises the alarm.
   Called from `UpdateStrategicFleet`, `UpdateMapAircraftGroup`, `PlayerDiscoveredInCity`,
   `Missile_UpdateFlight`.
2. `MapCraft_ReturnChildrenToParent` `0x1402cb6a0` (`0x1402cbc36`–`0x1402cbc39`, `12.0f`)
   when a player-side MapCraft returns from a craft-group scene; also sets every enemy
   Escadra's `Mark.alert +0x190` to at least `12.0h`.

Silent-strike UI itself (`addShipsToSilentStrikeGRP_` `0x14027b460` chance readout;
`Dialog_ExecuteChoiceActions` `0x1400b1440` `SEND_STRIKE` → `Escadra_DetachShips`
`0x1402017a0`) does not write `Profile.alert`; the alarm comes later from the intel/detection
path or craft return.

### Decay: `renderStuffToMap_` `0x140229a80`

- `elapsed_seconds / 3600.0` (constant `0x1403605f8 = 3600.0`) subtracted from
  `profile->alert` at `0x14022a404`–`0x14022a420`, clamped `>= 0`; aux `+0x300` decays in
  parallel (`0x14022a428`–`0x14022a444`).
- Reset by `Profile_ResetForNewGame` `0x1402a37c0` (`0x1402a3ae8` clears `alert`+`alertHr`).

Exact watch ring condition:

```text
red ring + hints  <=>  Profile.alert != 0 AND trigger("TUTORIAL").value == 0
```

## 3. Hook / observation candidates

- Read-only observation (no hook): `Get_Profile_` `0x140292a90`, read `f32` at
  `Profile + 0x2f8`; time source `TIME_OF_DAY` `0x143a119d0`.
- Change/suppress alarm state: `Tutorial_UpdateHuntedAlarm` `0x140253300` (small function,
  two callers) or clamp `Profile.alert` after the call. Note it owns first-raise radio/tutorial
  side effects.
- Adjust countdown only: `renderStuffToMap_` `0x140229a80` / decay site
  `0x14022a404`–`0x14022a444`.
- Recolour ring without touching state: colour immediate `MOV R13D,0xffdd2727` at
  `0x14014f6c3`, or wrap the `Gfx_DrawArcRing` call at `0x14014f6ea` (filter by caller return
  address `0x14014f6ef` if wrapping globally). Do not decompile/analyse the oversized
  `Gui_RenderElementPass` wholesale.

## Confirmed / uncertain

Confirmed by code: watch creation, hand value path, red branch/colour/gates, `Profile.alert`
writer/decay/reset, both `Tutorial_UpdateHuntedAlarm` callers, and silent-strike UI not writing
the alert.

Not exhaustively traced: exact sensor→intel path for a failed silent-strike fleet
specifically; which craft-scene end variants invoke `MapCraft_ReturnChildrenToParent`; the
semantic/consumer of `Profile + 0x300`; whether save deserialization/event property setters can
write `m_alert` through the registered property object.
