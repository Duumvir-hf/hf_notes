# Strategic-map marker projection, parallax and range circles (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date
2026-12-15. Code-derived (`[code]`); the maintainer runs in-game checks.

This note records how the strategic map positions the player's white fleet marker, the
per-ship `MapShipBody` markers, the native `displayLables` range circles, the native
missile range ring and the `MISSILE_MARK` arrow. It corrects the older claim that
`Player_GetAimPoint` returns a tracked sensor contact in high zoom.

## Projection primitives

| global / constant | address | meaning |
|---|---:|---|
| `TARGET_SCREEN_X` / `_Y` | `0x148075ce8` / `0x148075cec` | camera pan target |
| `FAST_SHAKE_X` / `_Y` | `0x148075cf0` / `0x148075cf4` | fast shake |
| `SLOW_SHAKE_X` / `_Y` | `0x148075cf8` / `0x148075cfc` | slow shake |
| view centre X / Y | `0x14801fd10` / `0x14801fd14` | screen half-extents |
| `ZOOM_LEVEL` float | `0x1403c11c4` | smooth world scale used by projection and circle radius |
| zoom-step int (`MAP_ZOOM_MODE`) | `0x1403c11cc` | high-zoom test (`== 1`); clamped in `UpdateZoom` |
| `PLAYER_ESCADRA_` | `0x143a13eb0` | player fleet |
| high-zoom divisor | `0x1403690d0` | `1.3` |
| unit / default | `0x1403524d8` | `1.0` |
| parallax factor | `0x1403546b0`, `0x1403690d4` | `0.3` |
| max altitude | `0x140360604` | `9000.0` |
| near-fade cap | `0x1403c1274` | `1.0` |

`Vec2_WorldToScreen` (`0x1401adfc0`):

```text
if !skipWorldToView:
    x = world.x - TARGET_SCREEN_X - FAST_SHAKE_X - SLOW_SHAKE_X
    y = world.y - TARGET_SCREEN_Y - FAST_SHAKE_Y - SLOW_SHAKE_Y
    x = x * ZOOM_LEVEL_FLOAT / zoom_divisor
    y = y * ZOOM_LEVEL_FLOAT / zoom_divisor
x += VIEW_CENTER_X
y += VIEW_CENTER_Y
```

`zoom_divisor` is `1.3` when `MAP_ZOOM_MODE == 1`, otherwise `1.0`.

`Gfx_WorldToScreenShaken` (`0x140216bb0`) returns an **offset** for a point that callers
have already projected (the parameter is named `worldPoint` in the current signature, but
marker callers pass a screen point):

```text
s = sqrt(max(0.0, 1.0 - cameraDistance))
d = cameraDistance + (PLAYER_ESCADRA_ ? altitude(+0x168) / 9000.0 * 0.3 : 0)
center = VIEW_CENTER - (FAST_SHAKE + SLOW_SHAKE) * ZOOM_LEVEL_FLOAT
out = (screenPoint - center) * 0.3 * s / d
```

The target-screen globals cancel in the binary. Callers add `out` to the projected point.
At full altitude (`+0x168 = 9000`) and `cameraDistance` from
`MapShipBody_GetAdjustedDepth` (`0x1400f5200`, vtable `+0x1d0`):

```text
cameraDistance = Body.z (+0x90c) - altitude / 9000 * 0.3
d = 1.0
offset factor = 0.3 * sqrt(altitude / 30000)
```

For the player that is about `0.164` relative to the shaken view centre, so the offset
changes with camera panning.

## White fleet marker positions

### Self-intel / `MAP_ESCADRA` GUI marker

`Map_DrawMarkerAndLabels` (`0x140104df0`) selects the marker anchor as `Intel+0xb0`
(`position`) when `Intel.type (+0x88) > 4`, else `Intel+0xb8` (`mypos`). Self-intel is
created by `Escadra_RecordSelfIntelEntry` (`0x1400f3270`) through
`Escadra_GetOrCreateIntelEntry` (`0x1400eab10`) with `type = 8`, so its raw anchor is
`PLAYER_ESCADRA_ + 0x150/+0x154`, the logical fleet map position.

The visible contact marker body is built by `renderMissilesOnMap` (`0x1400e99d0`) as a
stage-`0x3c` GUI element named `MAP_ESCADRA`, positioned from the same intel anchor
(`Escadra_UpdateMapMarkers` `0x14011a320` adds a horizontal contact-stacking offset). At
`MAP_ZOOM_MODE == 1`, `VideoTask_RenderMapScene` (`0x14030d364`–`0x14030d403`) sets the
body `z` to `1.3`, reprojects it with `Body_ProjectPointToScreen`, adds
`Gfx_WorldToScreenShaken` using `Object_GetLinkedFactorOrDefault(escadra)` (`0x1400f51c0`,
which calls the first map body's vtable `+0x1d0` or returns `1.0`), and stores the shifted
screen point at `body+0x95c/+0x960`. `Map_DrawMarkerAndLabels` adds the same offset to its
projected marker screen point `local_res10` before drawing labels and the marker tether.

### Per-ship `MapShipBody` markers

`Escadra_BuildMapShips` (`0x1400fe400`, formerly `MapShipBody_BuildChildMarkers`) operates
on the `Escadra`, sorts its ship children and builds a `MapShip` wrapper (`0xa0`) plus a
`MapShipBody` (`0xa60`) per ship. The list lives at `Escadra+0x288` / count `+0x290`.
`MapShip+0x50` is the linked `MapShipBody`, `MapShip+0x90/+0x94` are the cell index/wing,
and the `MapShipBody` world position is at `Body+0x128/+0x12c`.

`MapShip_FollowRoute` (`0x1401186a0`, formerly `MapShipBody_FollowRoute`) steers each
`MapShipBody` toward `MapGrid_CellToWorldPosition` with a rate limit and a 20-unit step
clamp. For the lead cell `(0, 0)`, the grid position is `fleet+0x150` plus a formation
offset of `5 * floor((childrenNumber - 1) / 7)` along the fleet heading (`MapShip.curs`
at `MapShip+0x98`; the plate previously said `+0x9c`, which is `prevCurs`), and while moving
the body can additionally trail the logical anchor. `Escadra_ClearMapShips` (`0x1400f0f00`,
formerly `MapShipBody_ClearOwnerList`) empties the list on the ground.

In high zoom, `Map_RenderSkyLayers` (`0x1402fbdb0`) calls `Hud_MarkerRenderLayerTimeFade`
(`0x1402fc890`) for layers 1–4. Within the marker path it obtains
`cameraDistance = MapShipBody_GetAdjustedDepth` (vtable `+0x1d0`), projects with `z=1.3` and
divisor `1.0`, adds `Gfx_WorldToScreenShaken`, and for a `MapShipBody` with
`logic == 0x5208` (21000) caches the final shifted screen point at
`MapShipBody+0xa40/+0xa44` (`MapShipBody.marker_screen_pos`) at `0x1402fcbd6`/`0x1402fcbde`.
`MapShipBody.marker_screen_pos` is therefore a cached high-zoom **per-ship marker screen
position**, not a sensor-contact aim point and not the logical fleet anchor.

## `displayLables` range circles

`displayLables` (`0x14010a980`) chooses the circle centre `local_1f0` as follows:

* `MAP_ZOOM_MODE == 1`: recomputes from the raw world anchor `param_3` with
  `Vec2_WorldToScreen(..., false, 1.3)`.
* otherwise: copies `param_4`, the projected marker screen point from
  `Map_DrawMarkerAndLabels` (which has no parallax offset outside high zoom).

Neither branch includes `Gfx_WorldToScreenShaken`. The white radar/FCR circle
(`0x14010b410`, `0x55ffffff`) and player cyan range circle (`0x14010c140`, `0xff00e4ff`) are
centred on this `local_1f0`. The radius is computed in **screen pixels** from the projected
world test point `anchor + (range, 0)` using the same zoom divisor, and the circle is drawn
with `Gfx_DrawCircleClipped(..., zoom_flag = 0)`. `Gfx_DrawCircleClipped` multiplies a
passed radius by float `ZOOM_LEVEL` (`0x1403c11c4`) only when its zoom flag is non-zero.

## Native missile range ring and `MISSILE_MARK`

`Player_GetAimPoint` (`0x1400f4fd0`) returns a screen point:

* `MAP_ZOOM_MODE != 1`: `Vec2_WorldToScreen(fleet+0x150, false, 1.0)`.
* `MAP_ZOOM_MODE == 1`: walks `fleet+0x288` for the first `MapShip` with cell
  `+0x90/+0x94 == (0, 0)`, reads its `MapShipBody` at `MapShip+0x50`, and returns
  `MapShipBody.marker_screen_pos (+0xa40)`. If no map body exists it returns `(0, 0)`.

`Hud_DrawMissileRangeIndicator` (`0x14027c170`) centres the conventional missile range ring
on that point and calls `Gfx_DrawCircleClipped` with zoom flag `1` at `0x14027c69e`. The
high-zoom point is therefore the cached shifted `MapShipBody` screen position, which can
differ from the logical fleet anchor and from the `displayLables` circle centre when the
fleet has multiple ships, is moving, or the map is panned.

The `MISSILE_MARK` arrow in `Gui_RenderElementPass` row 14 (`0x1401522c2`) instead projects
its origin as `Vec2_WorldToScreen(PLAYER_ESCADRA_+0x150, false, 1.0)` (no high-zoom divisor
or parallax) and its dragged target point via `Body_ProjectPointToScreen` with divisor
`1.3` in high zoom. Its arrowhead barbs are 15 px long, rotated ±45°.

## `ps_fisheye` and the render-target order

The map has **two** full-screen `ShaderMapPostProcessing` warps before layers `0x3f..0x45`:

| technique | function / address | role |
|---|---|---|
| `+0x128` | `ps_fisheye`, call at `0x14030d68d` (`Gfx_DrawOverlaySprite`) | geometric barrel/fisheye magnification about the screen centre |
| `+0x118` | `ps_main`, call at `0x14030d9b0` | VHS noise, glitch, channel shift, scanlines, brightness/contrast |

Order in `VideoTask_RenderMapScene` (`0x14030a6b0`):

1. `Hud_DrawZoomViewOverlay` (`0x14030cd58`) binds targets `0x14800ee78` / `0x14800eed8`
   with `ShaderDefault`; `handlePauseUnpause` (`0x140315add`) draws the native range circles,
   labels and map markers into `0x14800ee78`; flush at `0x140315aeb`.
2. Stage loop starts at `0x14030cea6` (`EDI = 0x3c`).
   - Stage `0x3c` draws the white `MAP_ESCADRA` marker into `0x14800ee78`.
   - Stage `0x3d` flush at `0x14030d620` flushes into `0x14800ee78`; bloom may run at
     `0x14030d657`; then `0x14030d676`–`0x14030d69f` runs `ps_fisheye` from target
     `0x14800ee78` into `0x14800ee48`. It then clears `0x14800ee78` and binds
     `0x14800ee48` as the current target (`0x14030d6a7`–`0x14030d722`).
3. Stage `0x3e` draws its markers into `0x14800ee48`; flush at `0x14030d935`, bloom, then
   `ps_main` (`0x14030d98b`–`0x14030d9b0`) from `0x14800ee48` into `0x14800eeb8`.
4. The `MAPMODE_FLEET` re-draw (`0x14030d9b5`) and layers `0x3f..0x45` then draw into the
   post-`ps_main` target.

`Shaders/MapPostProcessing_ps.hlsl` `ps_fisheye`:

```text
tex = (uv_out - 0.5) * 2
tex *= 0.9
x = tex.x; y = tex.y
tex.x *= 1 + y*y / 9
tex.y *= 1 + x*x / 9
uv_sample = tex / 2 + 0.5
```

So everything in the pre-fisheye target is magnified about the screen centre by roughly
`1 / 0.9 = 1.111` with barrel coupling. A point at screen `(sx, 540)` moves to roughly
`960 + 1.111 * (sx - 960)`. This is why the white marker and native cyan circle stay
mutually centred, while anything drawn **after** `ps_fisheye` at raw screen coordinates
stays put and appears displaced from the marker; panning changes the radial distance and
therefore the visible drift.

## CCU guidance (v0.4.9)

The projection formula in v0.4.8 was already right; the draw site was on the wrong side of
`ps_fisheye`. CCU v0.4.9 hooks the stage-`0x3d` flush call at `0x14030d620` and submits
`on_map_frame` **before** the original `FLUSH`:

```text
preserved_call(on_map_frame)          ; queue into pre-fisheye target 0x14800ee78
absolute_call(D3DEngine_Flush...)     ; original flush
relative_jump(0x14030d625)
```

For the centre/radius, mirror `displayLables`: project the logical anchor `fleet+0x150`
with `Vec2_WorldToScreen(..., false, 1.3 if MAP_ZOOM_MODE == 1 else 1.0)`, compute the
radius with the same divisor, and draw before `ps_fisheye` so the shader warps CCU's geometry
together with the native marker and range circle. Do not derive the centre from
`MapShipBody` world positions, `MapShipBody.marker_screen_pos (+0xa40)`, or
`Player_GetAimPoint` when matching the native range circles.

## Draw-site note

The old stage-`0x3e` flush at `0x14030d935` is **after** `ps_fisheye` and only before
`ps_main`; CCU's v0.4.6–v0.4.8 visuals missed the fisheye warp there. The correct seam for
pre-warp map geometry is `0x14030d620` before its original flush. Both `0x14030d620` and
`0x14030d935` are inside the stage loop (stage `0x3d` and `0x3e` respectively); after the
`0x3e` block the loop jumps back to `0x14030d727` for layers `0x3f..0x45`.

## Function and field changes applied 2026-12-15

| address | old name | current name |
|---|---|---|
| `0x1400fe400` | `MapShipBody_BuildChildMarkers` | `Escadra_BuildMapShips` |
| `0x1400f0f00` | `MapShipBody_ClearOwnerList` | `Escadra_ClearMapShips` |
| `0x1401186a0` | `MapShipBody_FollowRoute` | `MapShip_FollowRoute` |
| `0x1400f5200` | `MapShipBody_GetAdjustedField90C` | `MapShipBody_GetAdjustedDepth` |
| `0x140083b50` | `checkD3DEngineStatus?` | `D3DEngine_FlushAndRestoreDefaultShader` |

`MapShipBody` offset `+0xa40` (2624) was named `marker_screen_pos` with type `Vec2`.
Plates were updated for these functions plus `Player_GetAimPoint`, `Gfx_WorldToScreenShaken`,
`Hud_MarkerRenderLayerTimeFade` and `Map_DrawMarkerAndLabels`. The program was saved.
