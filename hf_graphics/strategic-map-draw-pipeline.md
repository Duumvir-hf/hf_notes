# How to put an element on the strategic map: full graphics pipeline

Steam 1.163, image base `0x140000000`. This is the reusable recipe distilled from the
strategic-map marker / range-circle work in
[`../docs/findings/gui-render/native/n7-map-marker-projection.md`](../docs/findings/gui-render/native/n7-map-marker-projection.md)
and the CCU shelling visuals (v0.4.9). It covers the vanilla path: an element that follows
the map's projection, barrel warp (`ps_fisheye`) and CRT post-process (`ps_main`).

## 1. Frame pipeline in `VideoTask_RenderMapScene` (`0x14030a6b0`)

```text
1. P1 body/sprite pass                         0x14030b9c0
   target: pre-fisheye chain 0x14800ee78 / 0x14800eed8

2. High-zoom map layers                        0x14030bc22
   MAP_ZOOM_MODE == 1 -> Map_RenderSkyLayers (0x1402fbdb0)
   adds Gfx_WorldToScreenShaken parallax to per-ship markers and caches
   MapShipBody.marker_screen_pos (+0xa40)

3. Map overlay / labels                        0x14030cd58
   Hud_DrawZoomViewOverlay -> handlePauseUnpause (0x140315add)
   - binds 0x14800ee78 / 0x14800eed8 with ShaderDefault
   - displayLables (0x14010a980): native white/cyan range circles
   - map labels, marker labels, target lines
   - flush at 0x140315aeb into 0x14800ee78

4. Stage loop 1 starts at stage 0x3c            0x14030cea6
   clears 0x14800ee48, binds 0x14800ee78 / 0x14800eed8
   stage 0x3c: MAP_ESCADRA marker and map marker layers

5. Stage 0x3d boundary                         0x14030d617..0x14030d722
   a. FLUSH at 0x14030d620 into 0x14800ee78
   b. optional bloom/prebloom at 0x14030d65e
   c. ps_fisheye (technique +0x128) at 0x14030d68d
        input 0x14800ee78 -> output 0x14800ee48
        barrel magnification about screen centre (~1/0.9 = 1.111x)
   d. clears 0x14800ee78, makes 0x14800ee48 current

6. Stage 0x3e                                  0x14030d74e..
   marker/tooltip draws into 0x14800ee48

7. Stage 0x3e boundary                         0x14030d935..0x14030d9b0
   a. FLUSH at 0x14030d935 into 0x14800ee48
   b. optional bloom at 0x14030d973
   c. ps_main (technique +0x118) at 0x14030d9b0
        input 0x14800ee48 -> output 0x14800eeb8
        VHS noise/glitch/channel shift/scanlines/contrast
   d. current target becomes 0x14800eeb8

8. Post-ps_main GUI                           0x14030d9b5..0x14030da75
   MAPMODE_FLEET explicitly re-drawn
   stage loop resumes at 0x14030d727 for stages 0x3f..0x45
   (these skip ps_fisheye and ps_main, still get ESC shade)

9. Loop exit / M11 FLUSH                       0x14030daca..0x14030dae4

10. Screen-shade post-process                 0x14030db31
    ESC / QUIT_BLACK dimming, mode global 0x143a1196c

11. Bloom/prebloom composite                  0x14030ddcd

12. Stage loop 2                              0x14030de15
    only after a loop-1 abort at the shade element (e.g. QUIT_BLACK)
```

## 2. Where a draw lands

| Draw point | `ps_fisheye` | `ps_main` (CRT) | ESC shade | Use for |
|---|---:|---:|---:|---|
| `Hud_DrawZoomViewOverlay` / native marker/label pass | yes | yes | yes | Native labels, range circles, marker-attached overlays |
| Stage layers `0x3c..0x3d` | yes | yes | yes | Native GUI/marker content on the map surface |
| **`0x14030d620` before its original `FLUSH`** | **yes** | **yes** | **yes** | **Map-space geometry: rings, arrows, boxes, tracers, warning text** |
| Stage `0x3e` before `0x14030d935` | no | yes | yes | Content that should get CRT but not fisheye |
| `MAPMODE_FLEET` redraw / layers `0x3f..0x45` | no | no | yes | Crisp cockpit controls/panels above the map CRT |
| M11 `0x14030dae4` | no | no | yes | Clean overlay above panels, before ESC shade |
| Stage loop 2 | no | no | no | Only the abort band after the shade trigger |

## 3. Vanilla map-surface recipe

For anything that must sit on the map with the native markers and range circles (CCU's range
ring, targeting arrow, warning text, shell tracers, target card):

### Hook

Wrap the 5-byte `CALL D3DEngine_FlushAndRestoreDefaultShader` at `0x14030d620`:

```rust
let mut map_frame = Trampoline::new();
map_frame.preserved_call(on_map_frame as *const (), &[], &[], ReturnType::None);
map_frame.absolute_call(FLUSH as *const ());
map_frame.relative_jump(MAP_FRAME_SEAM + 5);
```

- `on_map_frame` runs while the pre-fisheye target `0x14800ee78` and `ShaderDefault` are bound.
- `preserved_call` restores the volatile registers (`RCX` engine pointer, `DL` restore flag)
  that the original flush expects.
- The game's own flush then submits the geometry; `ps_fisheye` warps it together with the
  native white marker and `displayLables` circles; `ps_main` adds the CRT pass.
- Do not call `FLUSH` or switch render target/shader yourself inside the callback.
- Gate on the campaign-map flags (`0x147fc6fd0` etc.) and live map state; the renderer also
  runs behind intros/dialogues.

### Projection

For a logical map point (`Escadra+0x150`, `Location+0x150`, etc.):

```text
divisor = 1.3 if [0x1403c11cc] == 1 else 1.0
Vec2_WorldToScreen(point, false, divisor)     // 0x1401adfc0
  x = (world.x - TARGET_SCREEN_X - FAST_SHAKE_X - SLOW_SHAKE_X)
      * ZOOM_LEVEL(0x1403c11c4) / divisor + VIEW_CENTER_X(0x14801fd10)
  y = ... + VIEW_CENTER_Y(0x14801fd14)
```

Range circles matching `displayLables` use the projected raw anchor and
`radius_px = world_range * ZOOM_LEVEL / divisor` with `Gfx_DrawCircleClipped(..., zoom_flag=0)`.
CCU's `draw_range_ring` instead passes a world radius with `zoom_flag=1` and divides by the
divisor.

High-zoom per-ship markers (`MAP_ZOOM_MODE == 1`) additionally add the
`Gfx_WorldToScreenShaken` palette offset from `MapShipBody_GetAdjustedDepth`; the native
`displayLables` circles intentionally omit it. If an element is attached to a city/marker,
project the same world anchor the marker uses (`Location+0x150`).

Map zoom levels live in the integer `MAP_ZOOM_MODE` at `0x1403c11cc` (campaign map range
`1..=4`, closest to farthest; `ZOOM_LEVEL` at `0x1403c11c4` is the eased scalar from
`CalcZoom` `0x14024f170`). To show an element only at the two closest levels, test
`MAP_ZOOM_MODE == 1 || MAP_ZOOM_MODE == 2`.

### Native `MISSILE_MARK` arrow (cursor-aligned)

`MISSILE_MARK` is an ordinary map `Gui` element whose content is drawn by
`Gui_RenderElementPass` row 14 (`0x1401522c2`) during the stage-loop GUI pass after
`ps_main`, in raw screen coordinates: origin `Vec2_WorldToScreen(fleet+0x150, false, 1.0)`,
target projected from the marker's world position (divisor `1.3` in `MAP_ZOOM_MODE == 1`),
line primitives via HGE vtable `+0x2c8`. The cursor is stage `0x45`, also post-`ps_main`. A
mod arrow submitted before `ps_fisheye` gets its tip barrel-warped while the cursor does not,
so it visually misses the cursor; draw cursor-pointing overlays at a post-`ps_main` seam
(e.g. the `0x14030da75` flush before layers `0x3f..0x45`) and use raw screen coordinates.

### Primitives that enter the batch

Use existing renderers; never switch target or shader:

- Screen-space lines/rectangles: `Gfx_DrawWorldLine` (`0x140248ba0`) with `alreadyScreen = 1`
  and pixel coordinates; width/colour/alpha are quad properties. Four lines draw a border.
- World-space lines: same call with `alreadyScreen = 0` (projection is applied internally).
- Circles/arcs: `Gfx_DrawCircleClipped` (`0x140244b00`) with screen centre and `zoom_flag = 0`
  (pixel radius) or `zoom_flag = 1` (radius multiplied by `ZOOM_LEVEL`).
- Filled rects/quads: `Gfx_DrawSolidRect` (`0x14024a900`), `Gfx_QuadRenderEx` (`0x140172aa0`).
- Text: `GetFont` (`0x1401703e0`) on `Media.res` (`0x143a119e8`), style via
  `StyleFont(name, scale, blend, colour)` (`0x1401a8710`), draw with `RenderText`
  (`0x14016eb40`): ASCII only, `y` is the top of the line, align `0/1/2` = left/right/centre.
  Fonts are shared mutable objects: save and restore `+0x100c` scale, `+0x1020` colour,
  `+0x1028` blend. Round coordinates to whole pixels. `vcr_16`/`fixed_16` give the terminal
  look; CP1251 bytes work for Cyrillic strings such as CCU's `СБРОСЬ СКОРОСТЬ` warning.

All of the above is immediate-mode: primitives are queued each frame into the current batch.
Animation state (box growth, terminal typewriter reveal, cached random icons) therefore lives in
mod state and changes the emitted geometry/strings; the map post-process stays untouched.

### Native GUI elements instead

If the element is a control/panel rather than map geometry, create a native `Gui` child the
way CCU's `MAPMODE_FLEET` controls do (`shared/gui.rs` and `map_overlay.rs`): `New(0xe70)` +
`GUI_DefaultConstructor` + parent vtable `+0x50` add + `Body_ConfigureGuiShell` +
`Body_AddSprite` / `SetBackground_` + `GUI_Load` + `resetGuiStrings`. Stage/layer
(`Body+0x8d8`, computed by `Body_UpdateHudMarkers` `0x14002d7b0`) picks the post-pass:
`<= 0x3d` before `ps_fisheye`, `0x3e` between fisheye and CRT, `>= 0x3f` above both (still
under ESC shade). Native children are owned, shaken/opacity-managed and rebuilt by the game;
seam-drawn primitives are simpler for map-anchored overlays that must move with the camera and
receive the same fisheye/CRT as native labels/range circles.
