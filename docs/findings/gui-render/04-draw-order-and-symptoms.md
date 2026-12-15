# Draw order, post-processing and the three symptom classes (parent reconciliation)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Written by the
parent after the four 2026-12-09 studies, from their notes plus direct re-reads of
`VideoTask_RenderMapScene`, `Gui_Update`, `Math_OscillateSin` and the shipped HLSL.

Status: `[code]` unless tagged. The HLSL is `[file]` (Steam install,
`Shaders/MapPostProcessing_ps.hlsl`). Nothing was renamed, commented or saved.

This page reconciles the four agent notes. Start with
[00](00-element-render-pass.md) for the gates, [01](01-sprite-lighting.md) for the
colour inputs, [02](02-map-gui-lifecycle.md) for the element lifecycle, and
[03](03-signatures-and-call-sites.md) for the ABI.

## 1. The one fact that explains most of the inconsistency

**The map post-process is drawn before the M11 seam.** Everything submitted before
`0x14030d9b0` is brightness/contrast/glitch/screen-on processed. Everything submitted
after it (including the game's own `MAPMODE_FLEET` panel and a mod's M11 sprite) is not.

Verified order inside `VideoTask_RenderMapScene` `0x14030a6b0`:

| # | address | what | inside map post? | inside shade? |
|---|---|---|---|---|
| 1 | `0x14030b8cf` | frame stamp taken once (`HGE` vtable `+0x108`) | — | — |
| 2 | `0x14030b9c0` | **P1**: global sprite list `0x143a51280`; active `+0x48 >= 2`; filter; `Body_UpdateRenderTransform`; `Hud_DrawSpriteAt` or mesh | **yes** | yes |
| 3 | `0x14030bc4a` | high-zoom branch (`MAP_ZOOM_MODE == 1`): `Map_RenderSkyLayers` / `Hud_MarkerRenderLayers` | **yes** | yes |
| 4 | `0x14030d0e0` | **stage loop 1**, layers `0x3c..0x45`; whitelist vector; transform at `0x14030d2e2`; marker draws | **yes** | yes |
| 5 | `0x14030d68d` | map-post fisheye variant (`ShaderMapPostProcessing` technique `+0x128`) | part of the pass | yes |
| 6 | `0x14030d973` | bloom overlay, gated `[0x14801fd00]` | before the main post | yes |
| 7 | `0x14030d98b`–`0x14030d9b0` | **map post `ps_main`**: `ShaderMapPostProcessing` `[0x143a139c8]` technique `+0x118`, full-screen `Gfx_DrawOverlaySprite` `0x1402f4410` | **is the pass** | yes |
| 8 | `0x14030d9b5`–`0x14030da75` | **`MAPMODE_FLEET` explicitly re-drawn**: `FindGuiElement("MAPMODE_FLEET")` (`0x14036d050`), `Body_ProjectPointToScreen`, `Gfx_RenderQuad` | **no** | yes |
| 9 | `0x14030dae4` | **M11 seam** (`D3DEngine_FlushAndRestoreDefaultShader` `0x140083b50`) | **no** | yes |
| 10 | `0x14030db31` | **screen-shade post-process**, mode `0x143a1196c`, six scalars | after | is the pass |
| 11 | `0x14030ddcd` | bloom/prebloom composite, gate `0x14801fd00` at `0x14030ddec` | after | after |
| 12 | `0x14030de15` | **stage loop 2**, resumes at the aborted layer | **no** | **no** |

Evidence for step 7: `0x14030d98b` loads `[0x143a139c8]`, reads technique `[+0x118]`,
calls the shader vtable `+0xa8`, then `0x14030d9b0` calls `Gfx_DrawOverlaySprite`. The
HLSL at `Shaders/MapPostProcessing_ps.hlsl` names `+0x118` `ps_main` and declares
`brightness`, `contrast`, `glitchPower`, `isOffsetY`, `screen_on`.

**2026-12-15 correction (re-read of `VideoTask_RenderMapScene`):** rows 4–8 are not one
straight line after the full stage loop. The stage-`0x3d` boundary runs the flush at
`0x14030d620`, then bloom, then `ps_fisheye` (technique `+0x128` at `0x14030d68d`, pre-warp
target `0x14800ee78` -> `0x14800ee48`). The stage-`0x3e` cursor-tooltip block then runs the
flush at `0x14030d935`, bloom, `ps_main` (`0x14030d9b0`, technique `+0x118`,
`0x14800ee48` -> `0x14800eeb8`), and the `MAPMODE_FLEET` re-draw (`0x14030d9b5`), before
jumping back to `0x14030d727` to continue layers `0x3f..0x45`. Details and the projection
notes: [n7-map-marker-projection.md](native/n7-map-marker-projection.md).

Evidence for step 8: the `LEA RCX, [0x14036d050]` at `0x14030d9b5` is the ASCII string
`MAPMODE_FLEET`; the block draws that element with `Gfx_RenderQuad` at `0x14030da51`.
It sits **between** the post and M11, so the game itself excludes one vanilla panel
from the map post. Why is `[guess]`: it is the world-anchored fleet panel and is
re-projected per frame; the code proves the placement, not the motive.

`[game]` consequence: "lighting depends on what is happening" is expected. Brightness,
contrast, screen-on and the CRT roll are applied to the map image **before** the later
draws. A mod that draws at M11 is outside the effect by construction; the vanilla
panels that are drawn in P1/stage loop are inside it.

## 2. The event-driven globals, verified

`ShaderMapPostProcessing_ps` consumes (`cbParam` index in `_Init` order):

| global | shader input | writer(s) | behaviour |
|---|---|---|---|
| `0x143a1198c` | `brightness` (0 -> 1.0) | `Screen_UpdateLevelSeria` `0x1402acc97`, `0x1402ad2f7`, `0x1402ad374` (= 0.9); `mainDialogWithChoices` `0x1400af5d7` (= 0); also `0x1400af918` (= 0.9) | sustained whole-frame ~10% darkening |
| `0x143a11990` | `contrast` (0 -> 1.0) | same sites (= 1.2) | sustained contrast stretch |
| `0x1403c0e60` | `glitchPower` | `creatureLogic` (`0x140040e88`–`0x140040ec3`, 20/1/0.1), `UpdateStrategicFleet` (`0x140113490`), `UpdateZoom` decay (`0x14026b5c3`), `Gui_RenderElementPass` (`0x140154d4a`), input/video tasks | transient CRТ tear |
| `0x143a11978` | `isOffsetY` | `creatureLogic` (`0x140040e00`), `UpdateStrategicFleet` (`0x140113498`), input/video tasks | vertical roll amount |
| `0x1403c0e68` | `screen_on` | `UpdateZoom` (`0x14026b6cb`, `0x14026b6ff`) from `0x1403c0e55` | 0..1 screen collapse; ramps 4.0/frame and forces glitchPower 10 |

Constants verified in the image: `0x1403527b0 = 0.9f`, `0x140354758 = 1.2f`,
`0x1403524dc = 30.0f`, `0x140352844 = 1000.0f`, `0x140360604 = 9000.0f`.

`UpdateStrategicFleet` (`0x140112f60`–`0x1401134a1`):

```text
value = clamp(Escadra+0x168, 0, 9000)
ratio = clamp01((1000 - value) / 1000)
isOffsetY   = ratio * 30
glitchPower = min(10, isOffsetY * 10)   when it is currently lower
```

Take-off snaps `+0x168/+0x368` to 9000 (`0x1401131a5`, `engine_ignit_int`, `env_horn`,
`MAPMODE_THRUST_SLIDER`); landing zeroes them (`0x14011338f`, `env_ship_landing`).
So the map rolls/tears when the ramp is low and becomes clean as it rises; `UpdateZoom`
decays `glitchPower` ×0.9/frame afterwards. Grounded/airborne direction is what the code
says; it has not been compared against a live screenshot.

The black `"BLACK"` overlay is a **separate** mechanism: a real GUI body created by
`Gui_CreateBlackOverlay` `0x1401ca120` (stage `0x45`, `meshRender = 1`, `meshColor` pure
black, `logic = 10000`), armed by `Gui_BlackoutOverlay_BeginClear` `0x1402130b0` /
`BeginOpaque` `0x140213fc0` and by `Camera_DeathCamFocus` `0x140251eb0`. It is submitted
in the body pass **before** M11, so it darkens vanilla panels but not an M11-drawn mod
sprite. It does not hide elements.

## 3. Symptom -> mechanism

### 3.1 "Inconsistent lighting for GUI elements"

Ranked, all confirmed unless marked:

1. **Draw-order side of the map post.** Vanilla P1/stage-loop panels are inside;
   `MAPMODE_FLEET` and M11 content are outside. A mod drawn at M11 cannot match the
   brightness/contrast/glitch of the panels around it. `[code]`
2. **`MAPMODE_SHADOW`** (`pnl_shadows`, opacity 0.75, stage 0x3f) is a static overlay
   inside the post; it darkens vanilla controls to ~0.25 of the atlas art. A sprite drawn
   after it is not darkened. `[code]` in `strategic-map-gui.md`, re-confirmed by 01.
3. **High zoom applies the same 0.9/1.2 step** at `0x14030b52d` (`MAP_ZOOM_MODE == 1`),
   independent of the event globals. Two screenshots at different zoom differ by 10%.
   `[code]`
4. **`ambient` is not the cause for native GUI.** `Body_ConfigureGuiShell` writes
   `Body+0xa14 = 1.0`; `Sprite_InitDefaultFields` writes `Sprite+0x12c = 0`, so
   `Sprite_PrepareRenderQuad` clamps to 1.0. The scene light grid therefore cannot change
   native GUI brightness. `quad +0x16c` is that `ambient`, not a scale; the name
   `SPRITE_SCALE` in `highfleet-allies` is wrong. `[code]`

### 3.2 "Sharp brightness change depending on the event"

The sharp whole-frame change is `ShaderMapPostProcessing` (step 7 above), not the eased
screen shade:

* take-off: `isOffsetY` 30 -> 0 and `glitchPower` decays; also `screen_on` if
  `Screen_UpdateLevelSeria` set `0x1403c0e55`. Reads as "normalises".
* flight: clean (`isOffsetY = 0`, glitch at its floor).
* landing: the reverse; plus the 0.9/1.2 state in the branches read.
* missile hit: `creatureLogic` sets `glitchPower` 20/1/0.1 and `isOffsetY`, arms `BLACK`,
  and `UpdateZoom` decays it. Short, dark, tear.

The ESC/transition screen shade (`0x143a11968`, animated 0.04/frame by `UpdateZoom`) is a
*different*, eased effect and is not the sharp event change.

### 3.3 "Flashing"

| cause | evidence | what a mod sees |
|---|---|---|
| switching draw paths between the loop-1 transform detour (inside post) and the M11 fallback (outside post) | order above; `hf-ccu` uses both | the overlay steps between two brightnesses frame to frame |
| using `Body_UpdateRenderTransform`'s `+0x958` stamp as a "drawn this frame" key | `0x14004dd50` early-out; stamp reused by the scene | missing draw / double draw / blink |
| `setupPropsSecondaryMapModes` runs for every live element every frame and rewrites `+0x8f8`/`+0x8d8`/`+0xa38` by name | `Gui_Update` `0x14016c6f8` calls vtable `+0x348`; branch at `0x140149553` calls `Math_OscillateSin(5.0, trough, 1.0, 0)` and writes `+0x8f8` at `0x14014958f`; cross-fade `1 - linked.opacity` at `0x1401496a7` | a mod element that borrows a vanilla identifier pulses or cross-fades against its will |
| repeated `Body_AddSprite` appends sprites instead of replacing | `0x14001be50` | two copies at slightly different alpha/position = shimmer |
| sprite animation frame / per-frame `+0x118` writes | `Sprite_UpdateAnimation` `0x1402e2200` | normal animation, but can look like flicker |
| frame-stamp reuse + two stage loops | `0x14030d0e0` / `0x14030de15` | double marker draw in the abort case |

Two red herrings, now excluded: the `0x777777`/`0xffffff` per-frame step is the
title-screen logo lamp (`LOGO_STANDARD_L/R`, `HGE_RandFloat() > 0.9`, ~6 Hz), and the
shader's 0.9/1.2 is a sustained state, not a blink.

### 3.4 "Elements disappear when vanilla GUI code runs"

| mechanism | evidence | symptom / fix |
|---|---|---|
| `+0x48` is a state, and the draw test is `>= 2` | `0x140005e60` | writing `1` or `0` hides it; use `2` only after membership checks |
| opacity `0` removes the body from HUD marker registration | `GuiMapMap_RegisterHudMarkers` `0x14015de98` returns when `opacity <= 0` | "still there" but not drawn; restore a non-zero opacity |
| `BLACK` / `MAPMODE_SHADOW` cover the pixels | `0x1401ca120`, stage `0x45`; `pnl_shadows` stage `0x3f` | element is alive; M11 content stays above `BLACK` |
| destroy by prefix | `Gui_DestroyElementsByName` destroys by prefix (`0x1401a9420`); `A_` hard-coded in `Gui_DestroyElementsWithPrefix`; `MISSILE_MARK` / `PRESELECT` rebuilds | never name a persistent mod element `A_*`, `MISSILE_MARK*`, `PRESELECT*` |
| parent death kills children recursively; a hidden child (`+0x48 = 0`) is skipped by the kill | `KillAndQueueDead` `0x1402805e0` | re-show before the parent dies, or do not parent it |
| radar-sector half latch `+0xc7c` | `MapModeProps_HalveFloat8f8` `0x14015f6f0` / `Restore` `0x14016c2a0` | at most half; restored on the next update after it is shown |
| scene dispatch does **not** swap for take-off/landing | `VideoTask_Dispatch` `0x140300c20`; only `ShipDesign_RenderPreviewFrame` uses index 1 | not the cause |

The classic "visible until I open a panel" is usually the HUD-marker opacity rule or the
`BLACK`/`MAPMODE_SHADOW` overlay, not a destroy.

## 4. Practical routing rules for a new map GUI

1. **Choose the side of the post-process first.** If the element should look like the
   vanilla cockpit panels (including their event dimming/glitch), draw it **before
   `0x14030d9b0`**: a native `Gui` element, or a seam inside the stage loop / the
   `Body_UpdateRenderTransform` detour at `0x14030d2e7`. If it should stay clean like
   `MAPMODE_FLEET` or M11, draw **after** `0x14030d9b0`.
2. **Never switch sides per frame.** The loop-1 detour and the M11 fallback are on
   opposite sides of the post; alternating them is a brightness flicker, not a safety
   net.
3. **Drawing after the post buys a clean image, not immunity from the ESC shade.** The
   shade pass at `0x14030db31` is after M11; only stage loop 2 is outside both.
4. **If you draw at M11 and want the map's brightness**, replicate
   `brightness`/`contrast`/`screen_on` from `0x143a1198c` / `0x143a11990` /
   `0x1403c0e68` (0 means 1.0). The roll/tear from `glitchPower`/`isOffsetY` is a
   screen-space distortion and cannot be reproduced faithfully per sprite.
5. **Do not reuse vanilla identifiers.** `setupPropsSecondaryMapModes` is a per-frame,
   per-element name dispatch that rewrites opacity/stage/focus. Keep mod identifiers
   <= 15 characters, or handle the heap-string form (`+0xa40` data, `+0x50` length,
   `+0x58` capacity).
6. **One background sprite.** `Body_AddSprite` appends; call it once, then change the
   existing sprite's animation/colour.
7. **`+0x48` is not a bool.** Use `>= 2`; hide with `0` only if you will restore it.
8. **Never cache a pointer across a rebuild.** Rebuild destroys the element and its
   children; `FindGuiElement` only returns active (`>= 2`) elements.

## 5. Corrections to the agent notes and older pages

* **[01] §Conclusion** says M11 is before the post pass. It is after it: the `ps_main`
  draw is at `0x14030d9b0`, M11 at `0x14030dae4`. An M11 sprite **does** dodge the map
  post (but not the shade). The rest of [01] stands.
* **[00] §4/§5** omits the map-post draws. The frame table above adds them; the
  `"BLACK"` overlay and the screen shade conclusions still hold.
* **[02]** says the sine pulse is `0.2..0.75`. `Math_OscillateSin(5.0, trough, 1.0, 0)`
  pulses between `trough` (`0.2` or `0.75`, selected by byte `0x1403bd3bf`) and `1.0`.
* **[03]** is consistent with the parent re-read of `Body_ConfigureGuiShell` (12 slots,
  x/y in `XMM2/XMM3`, width/height on the stack, font scale in the last float slot).
* Older claims now superseded: the `140 x 85` ammo icon (03: 85 x 140), the
  "16-slot" `Body_ConfigureGuiShell` (03: 12 slots), and `SPRITE_SCALE` for quad
  `+0x16c` (01: `ambient`).

## 6. Still open

* Why the game re-draws `MAPMODE_FLEET` after the post (motive only; the placement is
  proven).
* Which event branch writes `Screen_UpdateLevelSeria`' 0.9/1.2 state; the bodies are
  oversized and were not decompiled.
* The exact visual sign of `isOffsetY = 30` on the ground vs 0 in flight; not compared
  against a live frame.
* `Gui_RenderElementPass`'s own read/write of `glitchPower` (`0x140154d23`/`0x140154d4a`)
  is unread; the body is too large for the decompiler.
* Whether a body can be in both the P1 sprite list and a stage-loop layer array and be
  drawn twice in one frame without the abort case. The lists are separate; the marker
  path is repeated in loop 2, the sprite path is not.

## 7. In-game check: the M11-only overlay draw (CCU v0.3.59)

CCU v0.3.59 moved the whole strategic-map overlay from the stage-loop detour to M11, on the
reasoning above. The 2026-12-09 12:19 run (`Highfleet_2026-12-09_12-19-31.log`) showed four
regressions; v0.3.60 reverted it (commit `d181641`).

| case | what happened | why |
|---|---|---|
| landed / missile panel | knobs read at the wrong brightness | the knobs sit on the missile panel, which is drawn before the post; M11 is after it, so they lost the post's time-of-day/event lightness |
| missile target selection | overlay gone | `map_ready()` includes `MAP_TARGET_TOOL`, which is set after the first stage loop but before M11; the stage draw had already run, the M11 draw was gated off |
| landing ship selection | overlay stayed over the black landing screen | the map stage loop does not reach the cursor there, so the old detour did not fire; M11 does fire in the same renderer |
| ESC shade | overlay/button gone | the shade/active-dialog state is changed after the stage loop and before M11, so the same gate flips between the two draw sites |

The general lesson: **the draw site is also a time in the frame.** `map_ready()`,
`COCKPIT_BUILT` and `shade_pass_active()` are not pure predicates; the game mutates their
inputs between the stage loop and M11.

The correct split, not yet implemented:

* knobs (and anything on the missile/instruction panels, inside the post) stay on the
  `Body_UpdateRenderTransform` stage-loop detour;
* the counter and button (on `MAPMODE_FLEET`, which is re-drawn after the post) move to M11;
* the M11 side is gated on the state current at M11, and the stage side keeps the stale-state
  behaviour that keeps the controls visible through targeting and the ESC shade;
* hide both during the landing ship-selection screen.

The cursor is already handled by the stage detour for the knobs; the M11 side needs the
`Hud_DrawSpriteAt` re-submit when its counter/button covers the pointer.
