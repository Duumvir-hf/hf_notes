# The 3 s spawn world preview in the ship panel (`Scene_RenderView`), and the main-view jump-scare (1.163)

Status: **static read in the 1.163 program on 2026-12-26** [code]; the visible effect is
confirmed by the user's in-game screenshot (Dungeon.seria with `LVL_SCRIPT=SCR_COMBAT`, panel timer
`00:00:10`) [game screenshot]. The exact state that carries the preview image into the main frame
is **inferred** (see "Why the main view shows it"); a probe is proposed below. Companion pages:
[the panels](battle-ship-panels.md), [their render pass](battle-panel-render-pass.md),
[callouts and colours](battle-hud-callouts.md). Tags: legend in `../README.md`.

This page decodes what `battle-ship-panels.md` called "a transient third path at
`0x140309ab9`..`0x140309b31` (not decoded)": it is not a schematic draw - it is a live world
render of one creature, with the game camera temporarily put on it, shown instead of the target
schematic for 3 s after a ship spawns.

## What the branch is [code]

`VideoTask_RenderBattleScene` (`0x1403050a0`) renders the two bottom panels at the end of the frame:

* `0x140309ab4`: `DrawBattleShipPanel([0x14800efa8], [0x14800efe8], 2)` - own ship, left panel,
  always the x-ray schematic (unchanged).
* `0x140309ab9`..`0x140309b33`: if the global timer/token below is valid, call
  `Scene_RenderView([0x14800efb8], [0x14800eff0], token)` at `0x140309b1e` (the **right / target
  panel** colour + depth targets, 350 x 300) and `JMP 0x140309c1d`, skipping the target panel
  render. `TEST AL,AL` on the return; if `Scene_RenderView` fails the code falls through to the
  schematic.
* `0x140309b55`: the normal `DrawBattleShipPanel([0x14800efb8], [0x14800eff0], 3)` - target
  schematic ("x-ray"), gated by `[0x147fc6fca] == 0`.

The map renderer `VideoTask_RenderMapScene` (`0x14030a6b0`) contains the same block: timer test at
`0x14030e385`..`0x14030e3cf`, `Scene_RenderView` call at `0x14030e3e9`, fallback
`DrawBattleShipPanel(..., 3)` at `0x14030e45c`.

### Timer / token record `0x1403c2d78` (16 bytes) [code]

| offset | field | value / meaning |
|---|---|---|
| `+0x0` | `int windowMs` | static `0xBB8` = **3000 ms** (read from memory `0x1403c2d78`: `B8 0B 00 00`) |
| `+0x4` | `int startMs` | elapsed ms since `g_startTicks100ns` when the token was adopted |
| `+0x8` | `void* token` | the previewed `Creature*` (0 = none) |

* Inline test in the battle renderer (`0x140309ab9`..`0x140309b04`): `token != 0` and
  `(nowMs - startMs) <= windowMs` keeps it; past that the renderer itself zeroes the token
  (`0x140309b04` `MOV [0x1403c2d80], R8` with `R8 = 0`).
* `TimerToken_Update` (`0x1403182a0`) sets it: `{windowMs, startMs, token}` unchanged while the
  current token is inside its window; otherwise stores the candidate token and restarts the window.
  Called with the **just-spawned creature** from:
  * `BattleSpawner_SpawnShips` `0x1402d1a60`, call `0x1402d21ab` (RCX = `&0x1403c2d78`, RDX = creature);
  * `Battle_DeployFromReserve` `0x1402d22e0`, call `0x1402d2b94`;
  * `Reserve_SpawnShipsOnGround` `0x1402d2d00`, call `0x1402d3012`.
  All three are spawn paths and all discard the return value, so **the first spawn wins** and
  later spawns inside the window do not replace the token. A new spawn after expiry adopts a new
  creature and restarts the 3 s window. So the previewed ship is not "a ship that is off-screen":
  it is the creature that claimed the token on the latest spawn (battle start, later wave-spawner
  waves, reserve deploys - e.g. a screenshot at clock `00:00:10` is a mid-battle spawn).
* Read-only query: `TimerToken_IsValid` (`0x1402f4150`), used by the map body visibility
  `MapObject_UpdateVisibilityAndZoom` (`0x140054380`, call `0x140054428`).
* Separate from the 2 s spawn box: `ship+0xbe8` (`GameClock - ship+0xbe8 < 2.0`, `sign_aim`
  sprite around the player's own ship; see [battle-hud-callouts.md](battle-hud-callouts.md)).
  The "2 s" people see is not the preview window - the preview window is 3.0 s from token
  adoption (so the on-screen time can be anything from ~0 to 3 s depending on when in the frame
  the spawn happened).

## `Scene_RenderView` (`0x1402fa610`) - the camera attached to the creature [code]

Signature: `bool Scene_RenderView(RenderTarget *renderTarget, void *depthStencil, Creature *viewCreature)`;
returns `false` when `viewCreature` is null. Body `0x1402fa610`..`0x1402fbdac` (about 6 KB; a
stripped-down twin of `World_Render` `0x140309d70`).

1. **Saves** `ZOOM_LEVEL` `0x1403c11c4`, `TARGET_SCREEN_X/Y` `0x148075ce8/cec`,
   `_FAST_SHAKE_X`/`_SLOW_SHAKE_X` `0x148075cf0/cf8`; **restores** them at `0x1402fbc1e..2c`.
2. **Puts the camera on the creature**:
   * `TARGET_SCREEN_X/Y = viewCreature->m_bounds_center` (`+0x1840/+0x1844`) at `0x1402fa7ad`;
   * `ZOOM_LEVEL = min(((W - (W - H*7/6)*0.5) / (2 * (r*7))) / 0.142857 * 0.6, 21.000021)` at
     `0x1402fa785`, where `r = viewCreature->m_bounding_radius` (`+0x1850`) and `W,H` are the
     frame size (`0x143a158fc` / `0x143a13e5c`). At 1920 x 1080: `W - H*7/6 = 660`,
     `ZOOM = 477.6 / r` (cap 21). The ship is therefore framed at `2r * ZOOM = 954` virtual pixels
     (about half the frame width) **for every ship size**.
     Compare the normal SCR_COMBAT battle zoom: `g_nMapZoomMode` = 3 (`0x1402c31b5..d0`),
     `GetDefaultZoom` `0x14024f170` case 3 -> `0.7000007`; the same r = 68 ship is ~95 px there.
     Preview zoom is ~10x that for a large ship (and `477.6/r` up to the 21 cap for small ones).
   * Builds a full-frame ortho with 16:9 side insets: `Scale(1,-1,1) * TranslateY(H) *
     OrthoOffCenter((W - H*7/6)*0.25, W - (W - H*7/6)*0.25, 0, H, 0, 1)` (`0x1402fa808..882`).
   * Uploads to the world shaders `0x143a13958/68/70/78/80`: projection matrix (vtable `+0x80`),
     `cbParam0 = {350, 300, ZOOM*0.142857, TARGET_SCREEN_Y/60000 + 0.5}` (the last two by
     `ShaderParamNew_UpdateVector4`), `vectorParam0 = {0, 0.15, 0, 0}` (or `{0,0,0,0}` when
     `[0x147fc6f82] != 0`), float params; then fills the background shader params
     (`0x143a13988[0x28..0x33]`, `0x143a139a8[0x27]`, `0x143a139b0[0x2c]`).
   * `frameStamp = randInt(-2e9, 2e9)` (HGE vtable `+0x110`) - each call gets a fresh stamp for
     `Body_UpdateRenderTransform`'s cache (`+0x958`).
3. **Draws the creature's real world view** (live every frame, not a snapshot):
   * clears `0x14800eea8` + `0x14800eeb8`, then `D3DEngine_DrawVertices2(engine, PTR_143a13958,
     DAT_14800eea8, DAT_14800eeb8, depth)` - sky/fullscreen layer into the MRT pair;
   * **only bodies owned by the creature**: layer loop 0x3c..0x45 checks
     `(Body*)...->owner.node == viewCreature` (`+0xb8`) then
     `Body_UpdateRenderTransform(part, frameStamp)`, `Hud_MarkerType4Render`,
     `Hud_MarkerType2Render`, `Hud_MarkerType1Render`, `Trail_DrawLayer(viewCreature)`;
   * background: `lvlRenderBackgroundVal_ == 0` -> only clears `renderTarget` to
     `g_levelBackgroundColor` (Dungeon.seria takes this branch: flat/black background);
     otherwise clears `0x14800ee48` + `0x14800ee68` and draws the level background/sky via shader
     `0x143a139a0` (gradient bands, sun/rays quads `DAT_14800ea98`..);
   * clears `0x14800ee48/ee58/ee68`, `DrawVertices3(engine, PTR_143a13978, ee48, ee58, ee68,
     depth)`, then loops marker layers 1..0x27 over bodies owned by the creature
     (`Body_UpdateRenderTransform` + type-4/2/1 marker renders -> the ship's part sprites);
   * composites into `renderTarget` ([0x14800efb8], 350 x 300): shader `0x143a13988` variant
     `[0x24]`/`[0x26]` samples the sprite textures of `0x14800ee50` (RT ee58) and `0x14800ee60`
     (RT ee68); second pass variant `[0x25]` adds RT eea8's texture (`0x14800eeb0`); flushes
     (`Gfx_QuadPositionFromExtents` on `0x14800ee40` / `0x14800eea0`).
4. Restores the camera globals (step 1) and returns `true`.

So the preview contains: that ship as it actually looks (its part sprites, trails, marker
effects), and the level background/sky/lighting from a camera placed on it - no other ships'
bodies (the owner filter drops them).

## Why the main view shows it too (the "giant ship jump-scare") [code + inference]

Observed (user, 1.163, Dungeon.seria + `SCR_COMBAT`): while the preview panel is in world mode the
**main view** is the preview camera image at full frame - the ship centred at ~950 px wide
(= `2r * 477.6/r` on the 1920 virtual frame), the level terrain/background around it at the same
preview framing. HUD overlays are unaffected (the `СЛАВА` target box stays at its
normal-camera projected position, drawn before the preview runs). In Combat.seria the same image
is behind the fog pass, so barely visible; in Dungeon.seria no fog and the
`lvlRenderBackgroundVal_ == 0` black background make it glaring. The ratio preview-panel ship
(~175 px of the 350-wide panel) : main-view ship (~950 px) is 350/1920 = 5.49, i.e. the main
view is the same full-frame render.

Why: `Scene_RenderView` is not a self-contained thumbnail render. It reuses the battle renderer's
own full-frame world pipeline and buffers:

* the same world shader objects the main renderer sets up at `0x1403056ec..140305891`
  (`0x143a13958/60/68/70/78/80`, projection `Gfx_BuildFullscreenProjection` `0x1402ee440` and
  vector `{W, H, ZOOM*0.142857, TARGET_SCREEN_Y/60000 + 0.5}`), and
* the same 1920 x 1080 render targets the main world passes bind (`0x14800ee48`, `ee58`, `ee68`,
  `eea8`, `eeb8` - created in `VideoTask_Constructor` `0x1402e7760`; the main renderer binds them
  at `0x1403064d0..140307fb` and its final world composite at `0x140307f39` samples the
  `0x14800ee50` sprite texture, i.e. RT ee58).

Order inside `VideoTask_RenderBattleScene`: `World_Render` `0x140309d70` (call `0x1403051b2`),
the world/HUD passes `0x1403056xx..140309xxx`, the panel composite (`0x1403090fc`, `0x140309151`),
own panel `0x140309ab4`, then the preview call `0x140309b1e` - last, after the main frame was
already composed. `Scene_RenderView` restores only the camera globals; it leaves the shared
shader projection/camera params, the shared RT contents (`ee48/ee58/ee68/eea8/eeb8`) and the
bound render state holding the preview camera view.

Inferred, not probed: which of those leaked shared states is the one the next frame's main world
pass actually consumes (the battle renderer re-uploads the world shader camera at
`0x1403056ec`, but that runs **after** `World_Render` `0x1403051b2` and before the world GPU
passes). What is certain from the code: same shaders, same buffers, same frame, last in the
frame, no restore. Probe to confirm: zero `windowMs` at `0x1403c2d78` (or skip the
`0x140309b1e` call) - the panel should go straight to the x-ray schematic **and** the giant ship
should never appear on the main view; or hook `0x1402fa610` and log `ZOOM_LEVEL` /
`TARGET_SCREEN_X/Y` at entry and exit plus the `renderTarget`.

Not checked: whether the same leak appears on the city/shop/repair screens that share the battle
renderer (`bc8`/`bd4`/`bc9`), and whether 1.151 has the same code.
