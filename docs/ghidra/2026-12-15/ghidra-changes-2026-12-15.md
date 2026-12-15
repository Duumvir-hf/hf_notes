# Ghidra changes, 2026-12-15 (map marker projection, parallax and helper names)

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`),
image base `0x140000000`. The program was saved after these edits.

The findings are recorded in
[`n7-map-marker-projection.md`](../../findings/gui-render/native/n7-map-marker-projection.md)
and the corrected strategic-map notes in
[`strategic-map-gui.md`](../../../hf_graphics/strategic-map-gui.md).

## Renames

Old names are preserved in the plate comments.

| address | old name | current name | evidence |
|---|---|---|---|
| `0x1400fe400` | `MapShipBody_BuildChildMarkers` | `Escadra_BuildMapShips` | Called with an `Escadra` from `UpdateStrategicFleet`; clears/rebuilds the escadra map-ship list at `+0x288/+0x290`, creating `MapShip` wrappers (`0xa0`) and per-ship `MapShipBody` sprites (`0xa60`, `sign_map_frigat`). |
| `0x1400f0f00` | `MapShipBody_ClearOwnerList` | `Escadra_ClearMapShips` | Operates on the `Escadra` map-ship list (`+0x288/+0x290`), virtual-deleting each `MapShip` member and freeing its node. |
| `0x1401186a0` | `MapShipBody_FollowRoute` | `MapShip_FollowRoute` | Parameter is a `MapShip` wrapper: `MapShip+0x50` gives the `MapShipBody`, `MapShip+0x68` the escadra, `MapShip+0x90/+0x94` the cell index/wing. |
| `0x1400f5200` | `MapShipBody_GetAdjustedField90C` | `MapShipBody_GetAdjustedDepth` | `MapShipBody` vtable slot 58 (`+0x1d0`): returns `Body.z (+0x90c)` minus `(linked escadra altitude +0x168 / 9000.0) * 0.3`; used as `cameraDistance` for `Gfx_WorldToScreenShaken`. |
| `0x140083b50` | `checkD3DEngineStatus?` | `D3DEngine_FlushAndRestoreDefaultShader` | Finalises a D3D render batch and restores the default shader; called at the map/M11 flush sites (`0x14030d935`, `0x14030dae4`, `0x14030da75`, ...). |

## Struct field

`MapShipBody` offset `+0xa40` (2624, 8 bytes) is now typed `Vec2` and named
`marker_screen_pos`. `Hud_MarkerRenderLayerTimeFade` (`0x1402fc890`) writes the final
high-zoom shifted marker screen point there at `0x1402fcbd6`/`0x1402fcbde` for
`MapShipBody` logic `0x5208`; `Player_GetAimPoint` (`0x1400f4fd0`) reads it in the
`MAP_ZOOM_MODE == 1` branch.

## Plate comments updated

| address | function | change |
|---|---|---|
| `0x1400fe400` | `Escadra_BuildMapShips` | Corrected receiver/behaviour; notes former name. |
| `0x1400f0f00` | `Escadra_ClearMapShips` | Corrected owner class; notes former name. |
| `0x1401186a0` | `MapShip_FollowRoute` | Corrected parameter type (`MapShip`) and field offsets; notes former name. |
| `0x1400f5200` | `MapShipBody_GetAdjustedDepth` | Replaced placeholder description with `Body.z`/escadra-altitude formula and `Gfx_WorldToScreenShaken` use. |
| `0x140083b50` | `D3DEngine_FlushAndRestoreDefaultShader` | Kept flush description and recorded former `checkD3DEngineStatus?` name. |
| `0x1400f4fd0` | `Player_GetAimPoint` | Corrected: takes an `Escadra*`; normal zoom projects `fleet+0x150`; high zoom returns the lead `(0,0)` map body's cached `marker_screen_pos (+0xa40)` (per-ship marker screen point, not a sensor contact). |
| `0x140216bb0` | `Gfx_WorldToScreenShaken` | Documented that it returns a parallax offset for an already-projected screen point and recorded the exact formula and constants. |
| `0x1402fc890` | `Hud_MarkerRenderLayerTimeFade` | Noted the high-zoom `Gfx_WorldToScreenShaken` offset and `MapShipBody.marker_screen_pos` cache write for logic `0x5208`. |
| `0x140104df0` | `Map_DrawMarkerAndLabels` | Noted the high-zoom parallax offset added to the marker screen point. |

## Notes updated

* Added [`n7-map-marker-projection.md`](../../findings/gui-render/native/n7-map-marker-projection.md)
  and linked it in the native findings index.
* Corrected [`hf_graphics/strategic-map-gui.md`](../../../hf_graphics/strategic-map-gui.md):
  `Player_GetAimPoint` semantics, per-ship marker parallax/cache, `displayLables` range-circle
  centre/radius, and the draw-site notes for `ps_fisheye` (`0x14030d620`/`0x14030d68d`) and
  `ps_main` (`0x14030d935`/`0x14030d9b0`).
* Updated current references to the renamed flush helper in
  [`01-sprite-lighting.md`](../../findings/gui-render/01-sprite-lighting.md),
  [`00-element-render-pass.md`](../../findings/gui-render/00-element-render-pass.md),
  [`source-file-names.md`](../../findings/engine/source-file-names.md),
  [`hooks.md`](../../../hooks.md), [`frame-overview.md`](../../../hf_graphics/frame-overview.md)
  and [`render-pipeline.md`](../../../hf_graphics/render-pipeline.md).
* Added a correction to the frame-order table in
  [`04-draw-order-and-symptoms.md`](../../findings/gui-render/04-draw-order-and-symptoms.md).
* Historical dated sweep logs keep the names from their run date.
