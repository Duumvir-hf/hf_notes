# Sprite colour, ambient, blend and post-process lighting (strategic map, 1.163)

Program: `Highfleet.exe.unpacked.exe v1.163`, project `HighfleetServer`, image base
`0x140000000`. Study date: 2026-12-09. Read-only.

Scope: every input to a GUI sprite's final RGB/alpha and the screen-level effects that
change it — sprite colour, `opacity`, `ambient`, quad `+0x16c`, blend mode, mesh colour,
light grid, shade/flash/bloom passes, the map post-process, and the two HGE globals.

Related: [render pass](00-element-render-pass.md), [lifecycle](02-map-gui-lifecycle.md),
[signatures](03-signatures-and-call-sites.md), `hf_graphics/sprite-blend-byte.md`.

Status: **complete for the questions asked**. Two sub-questions stay open and are listed
under "Remaining questions": the exact render target of the two map-post passes, and whether
the `Sprite` node field at `+0x114` is a stage or a HUD-marker id.

## What was read

| address | function | method | result |
|---|---|---|---|
| `0x1402e02c0` | `Sprite_PrepareRenderQuad` | decompile | colour/opacity/ambient/blend recipe, both clamp sites |
| `0x1402dfc60` | `Sprite_InitDefaultFields` | decompile | every default, incl. `opacity=1.0, ambient=0.0` |
| `0x1402df020` | `Sprite_SetProperty` | decompile | `.res` property parser: `m_opacity`, `m_ambient`, `m_blend_mode`, `m_outline`, `m_z` |
| `0x1402e2200` | `Sprite_UpdateAnimation` | decompile + scan | frame selection; one opacity read at `0x1402e22d7` |
| `0x14021b0a0` | `Sprite_LoadByNameAndSetFields` | decompile | `amp=1.0`, colour, blend |
| `0x1402e0bd0` | `Hud_DrawSpriteAt` | decompile | sprite draw through `HGE` slot `+0x2e0` |
| `0x14016cc80` | `Gfx_RenderQuad` | decompile | `Gfx_SubmitQuadA(hge+8)` |
| `0x140085f40` | `Gfx_SubmitQuadA` | decompile | blend from quad `+0x168`, emit through **current** shader |
| `0x140172aa0` | `Gfx_QuadRenderEx` | decompile | draw through `newValidHGE` |
| `0x14008cd10` / `0x14008ce70` | `ShaderDefault_EmitQuad` / `EmitVerticesA` | decompile | 40-byte instance record, **no `+0x16c` read** |
| `0x14008d880` / `0x14008ee80` / `0x140095b10` | `ShaderDeferringClose` / `…CloseAndPrebloom` / `ShaderLightingMap` `EmitVerticesA` | decompile | **all three read quad `+0x16c`** |
| `0x1400830f0` / `0x140082f30` / `0x140083b50` | `D3DEngine_SubmitVertices` / `ApplyShaderAndTextures` / `D3DEngine_FlushAndRestoreDefaultShader` | decompile | current shader is per-batch at `engine+0x1a0` |
| `0x1401b2320` | `handleLightShifts?` | decompile + xrefs | 30×20 light grid, callers, `lightPow` gate |
| `0x1401680f0` | `Gui_DrawFlashOverlay` | decompile | per-element additive flash overlay |
| `0x1402566c0` | `Gui_SetScreenShade` | decompile | shade globals |
| `0x140163640` / `0x1401b4490` | `Gui_DrawMotionBlurShape` / `Gui_ApplyLensDistortion` | decompile | neither is a lighting input |
| `0x1402130b0` / `0x140213fc0` / `0x1401ca120` | `Gui_BlackoutOverlay_BeginClear` / `BeginOpaque` / `Gui_CreateBlackOverlay` | decompile + call sites | full-screen `BLACK` mesh+sprite, black only |
| `0x14015f6f0` / `0x14016c2a0` | `MapModeProps_HalveFloat8f8` / `RestoreFloat8f8` | decompile + call sites | one-shot ×0.5 on one element's `+0x8f8` |
| `0x140096140` / `0x1400961e0` | `ShaderMapPostProcessing_UploadConstants` / `_Init` | decompile | CB layout and defaults |
| `0x14030a6b0` | `VideoTask_RenderMapScene` | disassembly windows | post-process parameter upload and pass order |
| `0x14026af80` | `UpdateZoom` | disassembly windows | all per-frame animation of the globals below |
| `0x14004dd50` | `Body_UpdateRenderTransform` | decompile | cached render block `+0x95c..+0x98c` |
| HLSL on disk | `DeferringClose_ps`, `DeferringCloseAndPrebloom_{vs,ps}`, `LightingMap_ps`, `MapPostProcessing_ps` | file read | names `ambient`, `lightness`, `brightness`, `contrast` |

`Gui_RenderElementPass` was not decompiled (oversized); its two colour writes were already
established by the 2026-12-07 pass and are only cited here.

## Colour pipeline: element -> sprite -> quad -> shader -> screen

Objects, in order. **Three different objects share offset numbers** and this is the source of
several wrong notes: the `Body` (`Gui`/`Node` layout, 0xa40), the `Sprite` node (0x1a8), and
the `Animation`/`GfxQuad` object (0x1a8) that the sprite points at. `+0x118` is colour on the
`Sprite`, `+0x188` is extent on the `Animation`, `+0x188` on the `Sprite` is inside its link
list.

| stage | field | scope | writer | effect on final pixel |
|---|---|---|---|---|
| element | `Sprite+0x118..+0x124` RGBA | per sprite | `Sprite_InitDefaultFields` (1.0), `Sprite_SetProperty` `m_*`, `Gui_RenderElementPass` (2 sites, `MAP_SKY*` only) | multiplies the atlas RGB; alpha multiplies |
| element | `Sprite+0x128` opacity | per sprite | `Sprite_InitDefaultFields` 1.0, `m_opacity` | `alpha = param_10 * opacity` |
| element | `Sprite+0x12c` ambient | per sprite | init **0.0**, `m_ambient` | added to body ambient, clamped 1.0 |
| body | `Body+0xa14` ambient | per body | every GUI builder writes **1.0** | added to sprite ambient, clamped |
| body | `Body+0x8f8` opacity | per body | most builders 1.0; `MapModeProps_HalveFloat8f8` ×0.5 | inherited into `+0x98c`, then alpha |
| body | `Body+0x98c` cached inherited opacity | per body, per frame | `Body_UpdateRenderTransform` (`Body_GetInheritedLightShift`) | actual alpha multiplier for text/sprites/flash |
| sprite | `Sprite+0xd4` blendMode | per sprite | init 2, `m_blend_mode` | copied to quad `+0x168` |
| quad | `GfxQuad+0x168` blend flags | per quad | `Sprite_PrepareRenderQuad`, `Sprite_LoadByNameAndSetFields` | selects additive vs alpha, see below |
| quad | `GfxQuad+0x16c` ambient scalar | per quad (= per shared Animation) | `Sprite_PrepareRenderQuad` at `0x1402e0739` | deferred G-buffer ambient channel only |
| quad | corner colour (`+0x18`, `+0x70`, `+0xc8`, `+0x120` of the quad) | per quad | `setSpriteFields` from the ARGB above | the vertex colour the shaders use |
| scene | current shader `engine+0x1a0` | per batch | `D3DEngine_SubmitVertices` `0x14008325f`, `ApplyShaderAndTextures` `0x140083058` | decides whether `+0x16c` is consumed at all |
| screen | shade `0x143a1196c/68` | global | `Gui_SetScreenShade`, `UpdateZoom` | post-process dim, whole frame |
| screen | map-post `0x143a1198c/90`, `0x1403c0e60`, `0x143a11978`, `0x1403c0e68` | global | `Screen_UpdateLevelSeria`, `creatureLogic`, `UpdateZoom` | brightness/contrast/glitch of the whole map |
| screen | `MAPMODE_SHADOW` overlay | one element, stage 0x3f | `GUI_initializeFleetMapGui` | 0.25 factor under the overlay |

### The arithmetic in `Sprite_PrepareRenderQuad` (`0x1402e02c0`)

```text
fVar1  = sprite->opacity              ; +0x128
fVar14 = sprite->ambient              ; +0x12c
if (param_3 /* body */ != NULL) {
    fVar14 += param_3->ambient        ; body +0xa14
    if (fVar14 >= 1.0) fVar14 = 1.0
}
quad->field3_0x16c = fVar14           ; 0x1402e0739
setSpriteFields(quad,
     ((int)(param_10 * fVar1 * 255) << 24) |   ; alpha
     ((int)(param_11[0] * 255) << 16) |        ; r  (param_11 = Sprite+0x118)
     ((int)(param_11[1] * 255) <<  8) |        ; g
     ((int)(param_11[2] * 255)      ), -1);    ; b
quad->blendState = sprite->blendMode  ; +0xd4 -> +0x168
```

No gain, gamma, tint or exposure factor. The only brightness inputs here are `opacity` (alpha)
and `ambient`. Everything else that changes brightness is outside this function.

Note the *shared-object* consequence: `quad` is `sprite->animation`, one object per `Animation`
resource in `Media/Tex/*.res`. The colour and ambient are written into that shared object on
every draw and copied into the vertex stream immediately by the emitter, so this is safe for
immediate emission — but a frame that writes the fields and *then* re-emits the same animation
from another body with a different tint must keep the order. There is no per-sprite copy.

## The `ambient` field and quad `+0x16c`

**Answer to the open question: `+0x16c` is `ambient`. It is not a scale. It cannot scale
geometry, and on the default sprite path it is not read at all.**

Who reads it (instruction scan for `[reg + 0x16c]`, filtered to emitters):

| reader | shader | written to instance field |
|---|---|---|
| `0x14008d9d0` | `ShaderDeferringClose_EmitVerticesA` | `f7` |
| `0x14008f086` | `ShaderDeferringCloseAndPrebloom_EmitVerticesA` | `f8` |
| `0x14008f4a3` | `…_EmitVerticesAuxA` | `f8` |
| `0x140091f29` | `ShaderDeferringMid_EmitVerticesA` | `f7` |
| `0x1400925da` | `ShaderDeferringSubscreen_EmitVerticesA` | instance+0x20 area |
| `0x140095ca9` | `ShaderLightingMap_EmitVerticesA` | `f9` |

Who does **not** read it: `ShaderDefault_EmitVerticesA` (`0x14008ce70`). Its instance record
`InstanceRecord@ShaderDefault` is 40 bytes — `f0..f5` (position, depth, uv, texture slot) and
`color` — with no slot for `+0x16c`. `ShaderDefault_EmitQuad` (`0x14008cd10`) copies only
position, depth, colour and the rect. So on the ordinary 2D sprite path the field is dead.

The shader sources name it. `DeferringClose_ps.hlsl`:

```hlsl
OUT.color2.r = _IN.tex2.x; // ambient;
OUT.color2.g = _IN.tex2.y; // fog;
```

`DeferringCloseAndPrebloom_ps.hlsl` lines 88–89 and 134–135 are the same two lines.
`DeferringCloseAndPrebloom_vs.hlsl` documents the source record:
`float4 data2; // ambient, fog, bloom, haze`. `LightingMap_ps.hlsl` consumes the G-buffer
channel:

```hlsl
float _ambient = _IN.tex2.z;          // the per-instance float fed from sprite +0x16c
float unambient = 1.0f - _ambient;
light += _ambient;                    // self-illumination
light += _sky_color.rgb  * _sky_color.a  * unambient;
light += lighting_simple(_IN.pos.xy)     * (1.0f - ltype * 0.7) * unambient;
light += lighting_bump(bump.rgb, …)      * ltype * 1.0        * unambient;
```

So `ambient` is the fraction of the surface that ignores scene lighting: `1.0` = fully
self-lit/flat, `0.0` = fully lit by the light grid and sky. It is a brightness term, and only
in the deferred map pipeline.

Corroborating writers of "1.0, meaning self-lit":

| address | function | value written |
|---|---|---|
| `0x14021b0e1` | `Sprite_LoadByNameAndSetFields` | `0x3f800000` |
| `0x140168318` | `Gui_DrawFlashOverlay` | `0x3f800000` |
| `0x140243f08` | `renderGuiFlashes?` | `0x3f800000` |
| `0x1402e0739` | `Sprite_PrepareRenderQuad` | `sprite.ambient + body.ambient`, clamped |

`highfleet-allies/ally/src/ally_reticles.rs` calls the field `SPRITE_SCALE` and writes `1.0`.
The value `1.0` is what the engine's own helpers write, so the result is correct, but the name
is wrong in two ways: it is not a scale (geometry comes from the quad corners and
`extentX/extentY` at `+0x188`/`+0x18c`, set by `Gfx_QuadSetGeometry` `0x1401720e0`), and on
the default shader path the value is discarded. If the mod relied on `1.0` meaning "normal",
that is coincidence: `1.0` means "fully ambient".

Also do not confuse it with the **`Sprite` node's** `+0x16c`: `Sprite_InitDefaultFields` writes
a qword `0` at `Sprite+0x16c` (`0x1402dfdc3`). That is a different field on a different object
(the node's link area at `+0x178`-relative bookkeeping); zeroing it has nothing to do with
ambient. `GfxQuad+0x16c` is the ambient.

## Blend modes and `Sprite_SetProperty`

`Sprite+0xd4` (`m_blend_mode`) is copied verbatim into the quad's `+0x168`, and
`Gfx_SubmitQuadA` (`0x140085f40`) passes `quad+0x168` to `Render_SetBlendState`
(`0x140086500`) for **every** quad, so it is per-quad state (see `sprite-blend-byte.md` for
the bit table: `&2` clear = additive, set = `INV_SRC_ALPHA`; `&0x10` = overlay descriptor;
`0x10` is what the battle panels use). The default after `Sprite_InitDefaultFields` is **2**
(`0x1402df...`, `*(u32*)(sprite+0xd4) = 2`), i.e. ordinary alpha blending.

Blend mode changes brightness on the same atlas art without changing the art: additive
(`drawn = art*k + scene`) reads as brighter than alpha (`a*art + (1-a)*scene`) wherever the
scene is not black, and as *transparent* where it is. This is the explicit subject of
`sprite-blend-byte.md` and a confirmed cause of "same art, different look".

`Sprite_SetProperty` (`0x1402df020`) is worth knowing because it is a second, data-driven
writer of the same fields, reached from the `.res`/`.gui` serialiser, not from gameplay code:
`m_type`, `m_position.x/y`, `m_angle`, `m_z`, `m_scale.x/y`, `m_tile`, `m_adjust`,
`m_animation_name`, `m_animation_file`, `m_animation_speed`, `m_stage`, `m_opacity`,
`m_ambient`, `m_focus`, `m_debris`, `m_anistate`, `m_blend_mode`, `m_outline`. A resource can
therefore author `ambient != 1.0` or an additive blend, and a mod that copies "the same sprite
setup" from a resource does not necessarily copy its authored ambient/blend.

## Screen-level effects

### 1. `MAPMODE_SHADOW` (per-element, but covers the frame)

Already established in `hf_graphics/strategic-map-gui.md` §3: `pnl_shadows` from `Mapmode5`,
stage `0x3f`, opacity `0.75`, pure black, full 1920×1080. It darkens everything drawn before
it to `1 - 0.75*alpha` (0.25 under the opaque block). It is an overlay polygon, not a tint, and
a sprite at the M11 seam is above it.

### 2. ESC/transition screen shade (post-process, global)

`Gui_SetScreenShade` `0x1402566c0` is the shared setter:

```text
0x143a1196c = mode          ; 0 = off, 1 and 2 = two composite paths
0x143a11970 = param_5
0x1403c0e58/0x1403c0e5c = param_3/param_4
0x1403c12e8/0x1403c12ec = param_6/param_7
SetLink(0x143944470, gui_element)
```

`VideoTask_RenderMapScene` reads the mode at `0x14030db31` and, for mode 2, uploads
`&0x143a11968` and the neighbouring scalars into the shade shader
(`0x14030db40`–`0x14030dcb7`); mode 1 uses the six-scalar path. The amount `0x143a11968` has
exactly one writer, `UpdateZoom` `0x14026b5a7`:

```text
if (0x143a1196c != 0)  amount += 0.02 * 2.0     ; 0x1403527e8 = 2.0
else                   amount -= 0.02 * 2.0
amount = clamp(amount, 0, 1)
```

0.04/frame is 25 frames ≈ 0.4 s at 60 fps: a fast ramp, not a step, and it only darkens.
`Gui_BuildQuitMenu`'s `QUIT_BLACK` is the trigger element, not the effect.

### 3. Per-element flash overlay (per element, additive)

`Gui_DrawFlashOverlay` `0x1401680f0`, GUI vtable slot `+0x2d0`. It runs whenever
`element+0xe08 != 0` and:

```text
color   = element+0xe50 & 0xffffff
alpha   = clamp(element+0xe08_timer * element+0x98c, 0, 1)
quad->blendState  = 0                    ; additive
quad->+0x16c      = 1.0                  ; fully ambient
setSpriteFields(quad, alpha<<24 | color)
Gfx_QuadRenderEx(quad, element+0xe0c + element+0x95c,
                       element+0xe10 + element+0x960, 0, element+0xe54, 0)
```

Two shader float properties (`[0x143a13a20]+0x1c0`, `[0x143a13a30]+0x1c0`) are forced to 0
before the draw and 1.0 after — the outline/bloom shaders are muted for the overlay.
`0xe44` is a countdown (`-= element+0xe40 * frame_time`), and below `0.5` it multiplies alpha
by `0.6 * value`, so the flash decays over its authored duration and then stops.
Writers of `+0xe08` include `setupPropsSecondaryMapModes` (30 sites, values `1.0`, `2.0`,
`0.0`), `Gui_ResetButtonDefaults` `0x1401bc666`, `GUI_ClickFunc` `0x140134ba1/0x140134cc8`,
`Hud_DrawMissileRangeIndicator` `0x14027c516/0x14027c574` and `handleRadioPanelSounds?`
`0x1401591b1`. This is a **per-element** flash and only additive-brightens.

### 4. Blackout overlay (full screen, black only)

`Gui_CreateBlackOverlay` `0x1401ca120` allocates a 0xe70 `Gui`, gives it the name `BLACK`, the
sprite `flash_large_shadow` at frame size, `meshRender = 1`, `meshColor = colour`,
`opacity = 0 or 1`, `logic = 10000`, `logicActive = 1`, `logicF1 = delay`, `logicF2 =
duration`, `logicState = (fade ^ 1) * 2`, `stage = zOrder`, and links it to
`DAT_143a13b00` and the cursor list `0x143a1c230`. `Gui_BlackoutOverlay_BeginClear`
(`0x1402130b0`) and `_BeginOpaque` (`0x140213fc0`) drive the state machine and are the only
public entry points.

All observed callers pass **black** (`EDX = 0` or `0xff000000`) — `creatureLogic`
`0x140040e76` (stage `0x3b`), `Dialogue_EvaluateMarkupTag` `0x140230be6` (stage `0x45`),
`Screen_UpdateLevelSeria` (four sites, stage `0x45`). So this mechanism is a uniform
**darkening** fade, transient, and it is used by the battle/landing transitions.

### 5. Bloom / prebloom / outline composite (per body, additive into the frame)

The stage loop emits, for each body, a prebloom+outline composite: techniques are bound from
`[0x143a13a20]`/`[0x143a13a30]` (`0x14030d31d`, `0x14030d33a`, `0x14030d6f3`, `0x14030d71b`)
and `D3DEngine_DrawVertices1/2` (`0x1400834e0`/`0x140083450`) add the accumulated buffers
(`0x14800ee48`, `0x14800eed8`, `0x14800efe0`). `D3DEngine_SubmitVertices` sets the current
shader (`engine+0x1a0`) to the shader passed as `param_2`, so after one of these composites
the *next* sprite emitted through `Gfx_SubmitQuadA` goes through that same shader until
something rebinds. This is the mechanism by which a GUI sprite can end up in the deferred
pipeline where `+0x16c` matters at all. It is per body and additive: it *brightens* edges and
emissive areas, it does not darken.

### 6. Map post-process (global, per frame, sRGB-level)

This is the one that matters for the new observation. `VideoTask_RenderMapScene` binds
`ShaderMapPostProcessing` (`[0x143a139c8]`, techniques `+0x118` = `ps_main`, `+0x120` =
`ps_mainNoFishEye`, `+0x128` = `ps_fisheye`) and draws full-screen overlay quads with
`Gfx_DrawOverlaySprite` (`0x1402f4410`) at `0x14030d68d` (stage `0x3d` boundary, fisheye) and
`0x14030d973` (after the stage loop, `ps_main`). Its constant buffer is filled per frame:

| cbuffer slot | HLSL name | source | default (`ShaderMapPostProcessing_Init`) |
|---|---|---|---|
| cbParam0 `+0x148` | `param` (w,h) | vec4 `[RBP-0x70]` | — |
| cbParam1 `+0x150` | `time` | `0x148075e00` | — |
| cbParam2 `+0x158` | `glitchFactor` | not written per frame | 1.2 (literal in `_Init`) |
| cbParam3 `+0x160` | `glitchPower` | **`0x1403c0e60`** | 0.01 |
| cbParam4 `+0x168` | `isOffsetY` | **`0x143a11978`** | 1.0 |
| cbParam5 `+0x170` | `screen_on` | **`0x1403c0e68`** | 1.0 |
| cbParam6 `+0x178` | `lightness` | local `[RBP+0x10]` | 1.0 |
| cbParam7 `+0x180` | `contrast` | **`0x143a11990`** (0 = use 1.0) | 1.0 |
| cbParam8 `+0x188` | `brightness` | **`0x143a1198c`** (0 = use 1.0) | 1.0 |
| cbParam9 `+0x190` | `pullPower` | not written per frame | 0.0 |

Field-to-slot mapping is exact: the `ShaderMapPostProcessing` struct has `cbParam0..9` at
`+0x148,+0x150,+0x158,…,+0x190` and `_Init` sets the defaults in the same order as the HLSL
declaration. The pixel shader then does:

```hlsl
OUT.color.rgb *= 0.8f + 0.2f * lightness;
OUT.color.rgb += 0.2f * (1.0f - lightness);
OUT.color.rgb *= brightness + (1.0f - brightness) * (1.0f - screen_on);
OUT.color.rgb  = ((OUT.color.rgb - 0.5f) * max(1.0f + (contrast - 1.0f) * screen_on, 0)) + 0.5f;
OUT.color     += _light.Sample(...);      // bloom texture
```

`lightness` comes from `([RSP+0x50] + 1.0) * 0.5` at `0x14030b4fe`–`0x14030b51a`, i.e. the
time-of-day ramp — slow. `brightness`, `contrast` and `screen_on` are **event-writable
globals**, and the pass is applied to the whole map frame, so every GUI element is scaled
identically by it.

### 7. Screen-space light grid (world bodies only)

`handleLightShifts?` `0x1401b2320`:

```text
pos  = Body.lightShiftXY (+0x930/+0x934) + Body.centerXY (+0x528/+0x52c)
Body_ProjectPointToScreen(body, pos, true, 1.0, true)
cell = clamp(floor(pos.xy / (frameW/30, frameH/20)))     ; 30 x 20 grid
if (cell.maxPower <= lightPow && lightPow != cell.maxPower) {
    cell.pos = pos; cell.color = Body.lightColorRGBA (+0xa00..+0xa0c);
    cell.directional = Body.lightDirectional (+0x940);
    cell.dir = rotate(Body.lightDirXY, Body+0x949 + 0x27);
    cell.maxPower = lightPow;
}
cell.power += lightPow;
```

Grid base `0x143a15b00`, stride `0x2c`, 30 columns × 20 rows. Callers: `Body_UpdateHudMarkers`
`0x14002d80a`, `GuiMapMap_RegisterHudMarkers` `0x14015de93`, `GuiMapSky_RegisterHudMarkers`
`0x14015e988`; consumer `Scene_BuildLightBatch` `0x140224480`, called once per map frame at
`0x14030b02f`. It fills the `_light_pos[8]`/`_light_dir[8]`/`_light_col[8]` block of
`LightingMap_ps`, so it only affects bodies whose ambient is below 1.0 and which are drawn
through `ShaderLightingMap`. `Body+0x92c` (`lightPow`) writers are the gameplay lights:
`Engine_ApplyThrustForce` `0x14002888c`, `FireFlareLauncher` `0x14002f1c7` (=10.0),
`FireShell` `0x14003204d`, `Nuke_Detonate` `0x14002bfa6` (=10000.0), `creatureLogic`
`0x14003fc0b` (=300.0), `FX_SpawnExplosionDebris` (4 sites), `Creature_SetOuterGunLight`,
`Part_Tick`. So take-off (engine thrust) and a missile hit (explosion) both write it.

**It cannot explain the GUI observation.** Native GUI bodies have `Body.ambient = 1.0`
(written by every GUI builder, e.g. `Shell_Constructor` `0x14016a1d8`,
`Body_ConfigureGuiShell` `0x14016a406`), and `Sprite_InitDefaultFields` sets
`Sprite.ambient = 0.0`, so `Sprite_PrepareRenderQuad` clamps `ambient` to exactly 1.0 for
every native GUI sprite. With `_ambient = 1` the lighting pass contributes
`light = 1` and multiplies *all* scene-light terms by `unambient = 0`; the grid value cannot
change the result. On `ShaderDefault` the field is not even read.

## Event-driven lighting

Constraints from the game observation: the change is **uniform across vanilla and mod GUI**,
**sharp** (not the slow time-of-day ramp), and **event-driven** (take-off, flight, landing, a
missile hit).

Ranked, with the reason each candidate passes or fails.

### 1. Map post-process `brightness` / `contrast` — PASSES all three

`0x143a1198c` = brightness, `0x143a11990` = contrast, consumed by
`MapPostProcessing_ps`, applied to the entire map frame including every GUI element drawn in
the stage loops. `VideoTask_RenderMapScene` starts from 1.0/1.0 (`0x14030b51f`/`0x14030b526`),
then applies a **zoom-mode** override when `0x1403c11cc == 1` (`0x14030b52d`: brightness
`0x3f666666` = 0.9, contrast `0x140354758` = 1.2), and then the globals override that when
non-zero (`0x14030b54a`/`0x14030b55e`: 0 means "keep the current local"). So there are two
distinct sources of the same 0.9/1.2 step: high zoom (`MAP_ZOOM_MODE == 1`) and the
event-written globals. Comparing a screenshot taken at high zoom with one at normal zoom also
shows this 10% step.

Writers, in `Screen_UpdateLevelSeria` (`0x1402ac970`, read by disassembly window only):

| site | writes | meaning |
|---|---|---|
| `0x1402acc97` | `0x143a1198c = 0.9` (`0x1403527b0`), `0x143a11990 = 1.2` (`0x140354758`), `0x1403c0e55 = 1` | map is drawn at 0.9 brightness / 1.2 contrast |
| `0x1402ad2f7` | same three, plus `0x143a11994` | same, second branch |
| `0x1402ad374` | same, plus `0x143a11994`, `0x143a11998` | same, third branch |
| `0x1400af5d7` (in `mainDialogWithChoices`) | all four back to **0** | neutral: 1.0/1.0 |
| `0x1400af918` (same) | `0.9` / `1.2`, `0x1403c0e55 = 1`, `0x1403c11d0 = 0x1403c11cc = 5` | zoom mode 5 |

`0.9` brightness with `screen_on = 1` multiplies the whole frame by 0.9; `1.2` contrast
stretches it around 0.5. The net effect is a uniform, immediate ~10% darkening plus more
contrast, on **everything**, including atlas art, text and the mod's sprites, and it lasts as
long as the state holds. The transitions that set it are exactly the strategic-map events in
`Screen_UpdateLevelSeria` (which also allocates a 0xe70 GUI node in the same block) and the
mission dialog code. **This is the best explanation: sustained state, not a flash, sharp at
the frame the global changes, and uniform by construction.**

### 2. Map post-process `glitchPower` / `isOffsetY` — PASSES "sharp event", but it is a glitch

`0x1403c0e60` (cbParam3) and `0x143a11978` (cbParam4) are set by `creatureLogic`, i.e. by
combat/damage code, and `UpdateZoom` decays `0x1403c0e60` by `×0.9` per frame with a floor of
`0.01` (`0x14026b5c3`) and clears `0x143a11978` once the decay passes it (`0x14026b5d5`).
`creatureLogic` writes `20.0`, `1.0` and `0.1` at `0x140040e00/0x140040e48/0x140040e92/...`
and calls `Gui_BlackoutOverlay_BeginClear` (`0x140040e76`) with a black colour in the same
block. So a missile hit / creature damage produces a **transient** (decay ≈ 0.9ⁿ, a few dozen
frames) full-screen VHS glitch plus a black fade — sharp onset, uniform, and it visibly
changes brightness/colour of the GUI. It is a *flash-like* transient, not a sustained level.

### 3. Screen-space light grid — FAILS for GUI

Sharp (per frame, additive per contribution) and event-driven (`lightPow` from thrust and
explosions), but native GUI sprites are saturated at `ambient = 1.0` and the grid is only read
by `LightingMap_ps`; on `ShaderDefault` the field is not read at all. It explains brightness
changes of *map-world markers and sky*, not of the panels. **This is the mechanism behind the
"world markers change with take-off/flight" half of the observation**, not the GUI half.

### 4. Screen shade — PARTIAL

Uniform and global (all stage-loop bodies and the M11 seam are before the pass), and
event-driven via `Gui_SetScreenShade`/`QUIT_BLACK`, but the amount is eased at 0.04/frame and
it only darkens. It explains slow fades around scene transitions, not a sharp step, and it is
not active during normal flight.

### 5. `Gui_DrawFlashOverlay` — FAILS "uniform"

Per element, driven by `element+0xe08`, additive. It brightens only the element whose timer is
armed. Vanilla `setupPropsSecondaryMapModes` arms its controls, a mod element is unaffected
unless the mod's element is in that list.

### 6. Blackout overlay — FAILS "brightens", PASSES transient

Uniform and black-only; sharp-ish (its own `logic 10000` fade over `logicF2`). Explains a
black flash on a hit or a transition, never a brightening.

### 7. Bloom / prebloom — FAILS "uniform"

Per body and additive into the frame; an event changes it only where emissive sprites exist
(explosions, engine glow), so it is local to the event, not uniform across panels.

### Conclusion for the event observation

Two mechanisms cover the observation, and they are separable by looking at the symptom:

* **Sustained brightness/contrast shift of the whole map** (vanilla and mod GUI identical,
  no flicker, survives while the state lasts) → `0x143a1198c` / `0x143a11990`, written in
  `Screen_UpdateLevelSeria` (`0x1402acc97`, `0x1402ad2f7`, `0x1402ad374`) and reset by
  `mainDialogWithChoices` (`0x1400af5d7`, `0x1400af918`), applied by
  `ShaderMapPostProcessing`.
* **Short glitch/dark burst on damage** (a hit, a launch) → `0x1403c0e60` /
  `0x143a11978` from `creatureLogic`, decaying at `×0.9` per frame in `UpdateZoom`, plus the
  black `BLACK` overlay.

Neither of them is per-element, so a mod cannot opt out of either by changing its own sprite
fields. The map post-process (`ps_main`) is drawn at `0x14030d9b0`, **before** M11
(`0x14030dae4`): an M11 sprite is *after* the map post and therefore does **not** receive
brightness/contrast/glitch/screen-on, while P1/stage-loop GUI does. It is still inside the
screen-shade pass at `0x14030db31`. This is the draw-order split that explains the
inconsistent lighting; see [04](04-draw-order-and-symptoms.md). (Correction: an earlier
revision of this section said M11 was before the post pass.)

### Follow-up: the `UpdateStrategicFleet` glitch ramp (verified)

`UpdateStrategicFleet` `0x140111ff0`, window `0x140112f60`–`0x1401134a1`. The parent's
reading is confirmed and the inputs are now identified.

```text
; XMM8 = frame delta (it is divided by 400.0 and used as a rate elsewhere in the function)
XMM15 = 1000.0                      ; 0x140352844, the ratio's denominator
XMM2  = 10.0                        ; 0x140352818, the glitchPower multiplier
XMM9  = 0.0                         ; the routine's zero
XMM14 = 1.0                         ; 0x1403524d8, the ratio's ceiling
XMM6  = clamp( fleet+0x168 , 0 , 9000.0 )   ; 0x140360604 = 9000.0; stored back at 0x1401134a1

if (R12B != 0 && XMM6 != 0.0 && byte[0x143a11909] == 0) {        ; 0x14011342d..0x140113441
    ratio = (1000.0 - XMM6) / 1000.0                            ; 0x140113443..0x14011344b
    if (0.0 > ratio) XMM10 = 0.0
    else             XMM10 = min(1.0, ratio)                     ; 0x140113450..0x140113460
    XMM10 *= 30.0                                               ; 0x1403524dc, 0x140113465
    if (glitchPower <= XMM10 * 10.0)                            ; 0x14011347c..0x140113487
        glitchPower = min(10.0, XMM10 * 10.0)                   ; 0x140113489..0x140113490
    isOffsetY = XMM10                                           ; 0x143a11978, 0x140113498
}
```

**The ratio is not altitude or an animation phase; it is a 0..9000 ramp on
`fleet+0x168`.** The two ends are named by the sounds played in the same block:

| branch | evidence | writes |
|---|---|---|
| `XMM6 > 0` (thrust / take-off) | `playSFXSound(…, "engine_ignit_int", …)` `0x140113074`; `playSFXSound(…, "env_horn", …)` `0x1401130d0`; `MAPMODE_THRUST_SLIDER` looked up at `0x14035fc30` and driven through vtable `+0x2f0` (`0x1401131d3`, `0x1401133c2`) | `fleet+0x168 = 9000.0`, `fleet+0x368 = 9000.0`, `fleet+0x464 = 1.0` (`0x1401131a5`–`0x1401131b9`); icon-body sprite opacities `+0x564`, `+0x568`…`+0x57c` = 1.0 (`0x1401130e5`–`0x14011319b`) |
| `XMM6 == 0` (landing) | `playSFXSound(…, "env_ship_landing", …)` `0x1401132d2` | `fleet+0x168 = 0`, `fleet+0x368 = 0`, `fleet+0x464 = 0` (`0x14011338f`–`0x14011339d`); same sprite opacities set to 0 (`0x1401132e7`–`0x140113388`) |

So the state field is **`Escadra + 0x168`** (the ramp, clamped against `+0x9000`), with
`+0x368` the target/snap value and `+0x464` a 0/1 "airborne" companion. There is no separate
reset flag: landing *is* the zero branch, and it zeroes all three.

Consequences: `XMM6 = 9000` (airborne) gives `ratio = 0` clamped, `isOffsetY = 0`, and
`glitchPower` keeps its current value (the `JA` at `0x140113487` leaves it alone;
`UpdateZoom` then decays it ×0.9/frame). `XMM6 = 0` (on the ground) gives `ratio = 1`,
`isOffsetY = 30.0` and `glitchPower = 10.0`. The transition in either direction is a linear
ramp through `isOffsetY` 30↔0 and `glitchPower` 10↔0, i.e. **grounded = maximum vertical roll
+ tear, airborne = clean**, with a visible ramp of a few hundred ms to seconds at each end.
`byte 0x143a11909` suppresses the whole computation (it is read by `Input_KeyUp`,
`Dialog_HandleAnswerKey`, `handlePauseUnpause`, `creatureLogic` and `UpdateZoom`, i.e. a
shared "UI/pause busy" gate; its exact meaning was not resolved).

Two additional writers of `glitchPower` matter for the map GUI:

* **`Gui_RenderElementPass` itself** reads `0x1403c0e60` at `0x140154d23` and writes it at
  `0x140154d4a`. The oversized body was not decompiled, but the xref types are definitive:
  the element render pass also drives the glitch scalar.
* `SomethingInputTask` (`0x14018e4f2`, `0x14018e507`), `HIDS_UpdatePlayerOverlay`
  (`0x1401869ea`, `0x140186a17`) and `SomethingVideoTask` (`0x1403177c0`) write it as well, so
  the value can change on input as well as on gameplay events.

### Follow-up: the `HGE +0x110` colour step is the title logo, not the map

Slot resolution first: the HGE_Impl vtable is based at `0x1403672f0`
(`Input_GetEvent` is at slot `+0x2c0` = `0x1403675b0`, `Gfx_RenderQuad` at slot `+0x2e0` =
`0x1403675d0`, both confirmed). Slot **`+0x110` at `0x140367400` = `HGE_RandFloat`**
(`0x1401742d0`, `float(HGE_Impl *this, float min, float max)`).

The site `0x1402c5f16`–`0x1402c5fad` is inside `Screen_UpdateLevelSeria` and reads:

```text
XMM9 = 0.0                    ; set at 0x1402c5bb3 (XORPS XMM9, XMM9)
XMM10 = 1.0                   ; set at 0x1402c5acf from 0x1403524d8
XMM12 = 0.9                   ; 0x1403527b0, 0x1402c5f3c

r1 = HGE_RandFloat(0.0, 1.0)                       ; 0x1402c5f28
colour1 = (r1 > 0.9) ? 0xffffff : 0x777777         ; 0x1402c5f45..0x1402c5f49
bodyA = [RBP-0x60]; sprite = bodyA->sprites[1]; sprite->+0x118 = colour1   ; 0x1402c5f6a
r2 = HGE_RandFloat(0.0, 1.0)                       ; 0x1402c5f83
colour2 = (r2 > 0.9) ? 0xffffff : 0x777777
bodyB = R13;     sprite = bodyB->sprites[1]; sprite->+0x118 = colour2     ; 0x1402c5fad
```

`0x140016fe0` is `Color_CharToFloatArray`, so the ARGB is converted to the float4 written into
the sprite. **This is a repeating random clock, not a fade and not a state test**: a fresh
uniform `[0,1)` sample every frame per body, with `P(white) = 0.1` — an irregular ~6 Hz blink
at 60 fps, independently phased per body.

Which bodies: they are not map panels. The pointers come from named lookups with
`FindGuiElement` (`0x1401a9170`) at `0x1402c5c05`/`0x1402c5c15`, and the strings are
**`LOGO_STANDARD_L`** (`0x140371770`) and **`LOGO_STANDARD_R`** (`0x140371798`). The
surrounding block also builds `LOGO_L`/`LOGO_R` (`0x14036e9f4`/`0x14036eac8`),
`LOGO_LIGHT` (`0x140371750`), `LOGO_STANDARD_L2`/`_R2` (`0x1403717a8`/`0x1403717d8`) and the
title scene. So the 0x777777/0xffffff step is the **title-screen logo's second sprite**
(a lamp glint), and it cannot be the cause of any strategic-map symptom. Body scope: exactly
two bodies, sprite index 1 of each; nothing else in the loop is coloured.

### Follow-up: transient vs sustained, per event

| event | mechanism and exact global | type | direction |
|---|---|---|---|
| **take-off** | `UpdateStrategicFleet`: `fleet+0x168/+0x368 → 9000`, `+0x464 → 1` (`0x1401131a5`); `isOffsetY 0x143a11978` ramps 30→0, `glitchPower 0x1403c0e60` 10→0 (decayed ×0.9 by `UpdateZoom 0x14026b5c3`). Same block plays `engine_ignit_int` / `env_horn` and drives `MAPMODE_THRUST_SLIDER`. If the transition also sets `0x1403c0e55`, `UpdateZoom` ramps `screen_on 0x1403c0e68` 0→1 at 4.0/frame and forces `glitchPower = 10.0` (`0x14026b6d3`) during the ramp. | transient (ramp + exponential decay), then settles clean | **brightens** to normal as the CRT/glitch clears; a short tear/roll burst at the start |
| **flight** | `fleet+0x168 = 9000` → `isOffsetY = 0`; `glitchPower` decays to its 0.01 floor; `brightness/contrast` at neutral (1.0/1.0) unless `0x143a1198c/90` is set | sustained steady state | **cleanest / brightest** state of the map |
| **landing** | `fleet+0x168/+0x368/+0x464 → 0` (`0x14011338f`), `env_ship_landing`; `isOffsetY` ramps 0→30, `glitchPower → 10`; when `Screen_UpdateLevelSeria` also writes `MAP_POST_BRIGHTNESS 0x143a1198c = 0.9` / `MAP_POST_CONTRAST 0x143a11990 = 1.2` (`0x1402acc97`, `0x1402ad2f7`, `0x1402ad374`), the whole frame also drops 10% and gains contrast | transient ramp into a sustained dimmed/glitchy state | **darkens** (0.9 × plus contrast stretch) and adds roll/tear |
| **missile hit** | `creatureLogic`: `glitchPower 0x1403c0e60` set to 20.0 / 1.0 / 0.1 (`0x140040e88`–`0x140040ec3`), `isOffsetY 0x143a11978 = 0x3f800000` (`0x140040e00`/`0x140040e48`), black `BLACK` overlay armed (`0x140040e76`); `HIDS_UpdatePlayerOverlay` also raises `0x1403c0e60` and `0x143a1197c` (`0x1401869ea`, `0x140186a17`) | transient (decay ×0.9/frame from `UpdateZoom`) | **darkens** briefly with a strong glitch; a white flash is not part of this path |

Every row is uniform over the GUI because the mechanism is either the whole-frame
`MapPostProcessing` pass or a full-screen overlay; none of them is per-element.

### Follow-up: `screen_on` (`0x1403c0e68`) is event-driven indirectly

Confirmed: the **only** writers of `0x1403c0e68` are `UpdateZoom` `0x14026b6cb` and
`0x14026b6ff`. But its target is the event byte **`0x1403c0e55`**, which is written by
`Screen_UpdateLevelSeria` (`0x1402acb37`, `0x1402accaf`, `0x1402ada66`, `0x1402adada`,
`0x1402adb10`), `mainDialogWithChoices` (`0x1400af92c`) and `GUI_ClickFunc`
(`0x140134e80`, `0x140134f5b`). `UpdateZoom` tests that byte at `0x14026b6a3` and moves
`screen_on` toward 1.0 or 0.0 at `4.0 × frame_time` per frame (`0x1403547d0` = 4.0, so ~0.25 s
for a full transition), forcing `glitchPower = 10.0` on every step of the ramp. So a
take-off/landing/dialog transition that sets `0x1403c0e55` does change screen brightness — a
fast CRT power-on/off, not an instant cut.

## The two HGE globals: `HGE` and `newValidHGE`

| global | address | written by | object |
|---|---|---|---|
| `HGE` | `0x143a119e0` | `Init_HGE` `0x1401ad0b6` | the main `HGE_Impl`, 0x…, owns the D3D engine |
| D3D engine of `HGE` | `0x143a13950` | `Init_HGE` `0x1401ad377` = `(*HGE->vtable[+0x2e8])(HGE)` | the engine every scene pass binds state on |
| `newValidHGE` | `0x1439e8670` | `GfxQuad_Constructor` `0x140171de3` | a separate `CreateHGE(0x180)` instance |

Confirmed: they are written at two different sites, by two different constructors, and
`0x143a13950` is the engine *inside* `HGE` (obtained through the vtable accessor, not a field
alias). `newValidHGE` is a second HGE object created lazily by the first quad constructor.

What that changes: `Gfx_SubmitQuadA` reads the current shader from the engine it is given
(`param_1 + 0x1a0` in `Gfx_SubmitQuadA` is the engine passed by `Gfx_RenderQuad` as `hge+8`),
and `D3DEngine_SubmitVertices` only ever writes `engine+0x1a0` on the engine it is handed.
The map scene binds its shaders through `0x143a13950`. Therefore:

* a sprite submitted via **`HGE`** (`Hud_DrawSpriteAt` -> `Gfx_RenderQuad` ->
  `Gfx_SubmitQuadA(HGE+8)`) is emitted by whatever shader the scene last bound on
  `0x143a13950` — the map-post, prebloom/outline or default shader, in that order of recency;
* a sprite submitted via **`newValidHGE`** (`Gfx_QuadRenderEx`, and therefore
  `Gui_DrawFlashOverlay` and most mod code written from `images-and-sprites.md`) goes through
  the second HGE's own engine, whose current shader is whatever that object was constructed
  with — in practice `ShaderDefault`, where `+0x16c` is dropped.

That asymmetry is a real trap: two sprites with identical fields can take different shaders
depending only on which of the two draw helpers was used. Whether the two objects share one
D3D device was not read (`CreateHGE` was not decompiled); the shader/texture state caches are
per engine struct either way.

## Explaining the observed symptoms

### "Same atlas art, different brightness" (vanilla vs mod element)

Ranked by evidence strength:

1. **`MAPMODE_SHADOW` overlay / draw order.** Confirmed: a vanilla control inside stage 0x3f
   is at `1 - 0.75*alpha` (0.25 under the opaque block); a sprite at the M11 seam is not.
   This is the single largest factor and is already measured.
2. **The map post-process state.** `brightness 0.9 / contrast 1.2` vs neutral 1.0 is applied
   to the whole frame, so a mod's sprite and a vanilla panel change *together*; it cannot make
   them differ, but it changes the absolute level both are compared at, and comparing a
   screenshot taken in one state with one taken in another is a common false positive. The
   same step is applied whenever `0x1403c11cc == 1` (high zoom), so zoom state is another
   confound with an identical 10% signature.
3. **`Body.opacity` `+0x8f8` and the inherited `+0x98c`.** Per body, not per sprite. A parent
   body with halved opacity (`MapModeProps_HalveFloat8f8`, one-shot ×0.5 with the `+0xc7c`
   guard, restored by `MapModeProps_RestoreFloat8f8`) dims every child, and
   `Body_UpdateRenderTransform` caches the inherited value in `+0x98c` for the frame. Two
   elements at the same atlas alpha can therefore differ by 2× if one is under a halved parent.
4. **Blend mode** (`Sprite+0xd4` -> quad `+0x168`): additive vs alpha changes perceived
   brightness by `scene` (see `sprite-blend-byte.md`). Same art, different state.
5. **Ambient** (`+0x12c` + `Body+0xa14`, clamped): only matters in the deferred path, and
   native GUI saturates at 1.0, so it explains a *mod* sprite that authored
   `m_ambient < 1` or sits on a body with `ambient < 1`, not a vanilla panel.
6. **`meshColor` / `meshRender`** (`+0x8f0` / `+0x8ec`): the filled mesh polygon only
   (`Body_DrawMeshPolygon` `0x14004d8e0`, RGB from `+0x8f0`, alpha
   `meshColor>>24/255 * +0x98c`). It never touches atlas art, but a body drawn with both a
   mesh and a sprite will look like "the same art, plus a coloured wash".
7. **Texture-level**: none. `TextureSingle_CreateFromMemory` `0x1400852b0` passes a null
   load-info to `D3DX11CreateTextureFromMemory`; no gamma/colour processing exists.

### "A sprite flashes frame to frame"

| cause | writer | cadence | what you see |
|---|---|---|---|
| animation frame selection | `Sprite_UpdateAnimation` `0x1402e2200` (`animationTime`, `+0xe0`), `hgeSprite_SetFrame` in `Sprite_PrepareRenderQuad` | per draw, from `floor(animationTime)` | frame changes at the resource's `frames`/speed; deterministic, not random |
| per-element flash overlay | `Gui_DrawFlashOverlay` `0x1401680f0`, timer `+0xe08`, countdown `+0xe44` | every frame while the timer is non-zero | additive colour overlay, decays over the authored duration |
| duplicate sprites from repeated `Body_AddSprite` | `Body_AddSprite` `0x14001be50` appends to `Body.sprites` `+0x8c0` | once per call, *if the mod calls it every frame* | N stacked copies; additive ones brighten, alpha ones get no darker past opaque |
| opacity/ambient written per frame | `Sprite_PrepareRenderQuad`, or mod code writing `Sprite+0x128/+0x12c` | per frame | a 0→1 alpha sweep or an ambient that saturates, reads as a pulse |
| blend mode toggling | quad `+0x168` from `Sprite+0xd4` | per frame if the mod re-sets it | additive/alpha flip = strong brightness flip |
| outline/prebloom composite | `0x14030d31d`/`0x14030d6f3` per body | every stage loop | bright edge halo, not a whole-sprite blink |
| shade/blackout amount | `0x143a11968` (`UpdateZoom`, ±0.04/frame), `BLACK` overlay `logic 10000` | per frame while active | whole-screen dark pulse |
| map-post glitch | `0x1403c0e60` (`×0.9`/frame), `0x143a11978` | per frame while non-zero | horizontal tearing / vertical roll of the whole frame, reads as flicker |
| frame-stamp reuse (drawing twice) | caller keeps its own "drawn" flag | per render | a double-draw is only visible with additive/translucent quads |

The most likely "element blinks but the screen does not" is the per-element flash overlay or a
mod re-writing `+0x128`/`+0x168` each frame. The most likely "everything blinks" is the
map-post glitch or the shade amount. A blinking that stops when the mouse stops moving is the
frame-stamp/M11 double-draw problem, already documented.

## Confirmed / uncertain

Confirmed (`[code]`):

* `quad +0x16c` is `ambient`; the default 2D shader never reads it; three deferred shaders do;
  the HLSL names it `ambient` and `LightingMap_ps` adds it to the light term.
* `Sprite_InitDefaultFields` sets `opacity = 1.0` and `ambient = 0.0` with one qword write at
  `+0x128` (`0x3f800000` little-endian), not `1.0` for both.
* `Sprite_PrepareRenderQuad` clamps `sprite.ambient + body.ambient` at 1.0 and writes it to the
  **shared Animation object**.
* GUI bodies get `Body.ambient = 1.0` from every builder; the clamp therefore saturates at 1.0.
* `Body+0x92c` is `lightPow`, `Body+0xa14` is `ambient`, `+0x930..+0x944` are the light
  shift/direction block, `+0xa00..+0xa0c` the light colour, `+0xa10` `lightFade`.
* `Body+0x98c` is a **cached inherited opacity**, recomputed per frame by
  `Body_UpdateRenderTransform`; it is not a stored authoring field.
* `MapPostProcessing_ps` scales the whole frame by `lightness`, `brightness`, `contrast`,
  `screen_on`, and the map scene feeds those from `0x143a1198c/90`, `0x1403c0e60`,
  `0x143a11978`, `0x1403c0e68`.
* `Screen_UpdateLevelSeria` writes `brightness 0.9` / `contrast 1.2` at three sites and
  `mainDialogWithChoices` clears them.
* `+0x188` / `+0x18c` are `extentX`/`extentY` on the **Animation/`GfxQuad`**, not on the
  `Sprite` node (where `+0x188` falls inside `links`). The old line
  "sprite +0x188 width" is right for the quad object and wrong for the node.
* `HGE` `0x143a119e0` and `newValidHGE` `0x1439e8670` are distinct objects from distinct
  constructors, and `0x143a13950` is the engine obtained from `HGE`.

Uncertain / not read:

* The exact render target each of the two map-post passes writes (the buffers at
  `0x14800ee40`, `0x14800ee48`, `0x14800ee70`, `0x14800ee78` were not identified).
* Whether `newValidHGE`'s embedded engine shares the D3D device with `0x143a13950` (no
  `CreateHGE` decompile).
* `Sprite+0x114`: the struct layout names it `stage`; the 2026-12-07 note says
  `Body_AddSprite` stores `markerId` there. Both may be true (a sort key doubling as a stage);
  not resolved.
* `Sprite+0x16c` on the **node** (written as a zeroed qword by `Sprite_InitDefaultFields`) has
  no identified reader.
* Whether `0x143a11994`/`0x143a11998` reach any shader (they are written beside
  brightness/contrast; no map-scene upload found in the windows read).
* `ShaderMapPostProcessing` `ps_mainNoFishEye` skips the bloom add (`//OUT.color += light`),
  so which of `+0x118`/`+0x120` is used decides whether bloom reaches the frame; the call at
  `0x14030d98b` uses `+0x118` (`ps_main`).

## Rename and improvement suggestions

Recorded only; nothing applied.

| address | current | suggestion | evidence |
|---|---|---|---|
| `GfxQuad+0x16c` | none | `ambient` | HLSL `// ambient`, `LightingMap_ps _ambient` |
| `0x1401b2320` | `handleLightShifts?` | `Scene_AccumulateBodyLight` | adds a body's light into the 30×20 grid |
| `0x143a15b00` | `DAT_…` | `SCENE_LIGHT_GRID` | 30×20, stride 0x2c, read by `Scene_BuildLightBatch` |
| `0x143a1198c` | unnamed | `MAP_POST_BRIGHTNESS` | cbParam8 of `ShaderMapPostProcessing` |
| `0x143a11990` | unnamed | `MAP_POST_CONTRAST` | cbParam7 |
| `0x1403c0e60` | unnamed | `MAP_POST_GLITCH_POWER` | cbParam3, decays ×0.9/frame |
| `0x143a11978` | unnamed | `MAP_POST_OFFSET_Y` | cbParam4, set by `creatureLogic`, cleared by `UpdateZoom` |
| `0x1403c0e68` | unnamed | `MAP_POST_SCREEN_ON` | cbParam5, eased in `UpdateZoom` |
| `0x143a11968` | unnamed | `SCREEN_SHADE_AMOUNT` | only writer `UpdateZoom` `0x14026b5a7` |
| `0x143a1196c` | unnamed | `SCREEN_SHADE_MODE` | `Gui_SetScreenShade`, read at `0x14030db31` |
| `0x140083b50` | `D3DEngine_FlushAndRestoreDefaultShader` | applied 2026-12-15 | releases the current shader, rebinds `engine+0x228` |
| `0x140172ae0` | `setSpriteFields` | `Gfx_QuadSetColour` | style: game functions are `Subsystem_VerbObject` |
| `0x140163640` | `Gui_DrawMotionBlurShape` | `Body_DrawShapeAtInterpolatedPosition` | draws one scaled shape and advances two offsets; no blur |
| `0x1401b4490` | `Gui_ApplyLensDistortion` | `Screen_ApplyLensWarp` | warps a point; no GUI element involved |
| `0x1401ca120` | `Gui_CreateBlackOverlay` | keep, but plate: "black only" | every caller passes 0/0xff000000 |

Two corrections for existing notes:

* `hf_graphics/images-and-sprites.md` "sprite `+0x188` width/height": correct for the
  `Animation`/`GfxQuad`, wrong for the `Sprite` node.
* the brief's "Body ambient/light (+0x92c?)": `+0x92c` is `lightPow` (a light **source**
  strength); body `ambient` is `+0xa14`.

## Remaining questions

1. Identify the render targets of the two map-post passes and confirm that the GUI stage loop
   writes into the texture bound as `_base` for `ps_main` (the xrefs and the draw order say
   yes; the buffer identities were not read).
2. `CreateHGE` (`0x140171de3`'s callee) — is the D3D device shared between `HGE` and
   `newValidHGE`? That decides whether `Gfx_QuadRenderEx` sprites can ever pick up a
   scene-bound shader.
3. `Sprite+0x114` — stage or HUD-marker id? Read `Body_AddSprite` `0x14001be50` and
   `Gui_ResolveMediaName` again with this specific question.
4. Which exact gameplay state sets `0x143a1198c` to 0.9: the three `Screen_UpdateLevelSeria`
   sites were read as instruction windows only (the body is 118 KB). The surrounding blocks
   also write `SCENE_SELECTOR 0x147fc6fc4` to 2, 4 and 5 (`0x1402acc80`, `0x1402ad35d`,
   `0x1400af933`), so they are scene/mission transitions, but the guard at `0x1402acc71`
   (`UCOMISS/JNZ`) was not resolved to a named state.
5. Does `0x143a11994`/`0x143a11998` reach a shader in the menu/battle scenes (they are written
   next to brightness/contrast but were not found in the map-post upload block)?
6. The meaning of the `0x143a11909` gate: it is read by `Input_KeyUp`,
   `Dialog_HandleAnswerKey`, `handlePauseUnpause`, `creatureLogic` and `UpdateZoom`, and
   written by `displayTextOnCreature?` (`0x14023271d`) and `LocalFileReadAndUpdate`
   (`0x140269cd3`); "UI busy / text mode" is a guess, not established.
7. What `Gui_RenderElementPass` does with `glitchPower` at `0x140154d23`/`0x140154d4a`
   (read + write) — the body is oversized and was not decompiled.
