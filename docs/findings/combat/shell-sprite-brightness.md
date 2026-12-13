# Shell and sprite brightness/opacity (1.163)

Status: verified against Ghidra `Highfleet.exe.unpacked.exe v1.163` on 2026-12-02,
plus the CCU shelling replay logs. Tags: **[V]** read in the 1.163 image/code,
**[log]** observed in the live shelling replay, **[open]** not fully proven.

## Short answer

- **Tactical 180 mm shell glow is light, not sprite opacity.** The shell body is a
  tiny physics diamond with no sprite; its visible brightness is the Body light
  (`lightPow +0x92c`, colour `+0xa00..+0xa0c`, fade `+0xa10`).
- **Explosion smoke/spark brightness is the FX colour block** at `+0x1dc..+0x1f8`
  (base RGBA and delta RGBA). RGB controls additive brightness, alpha controls
  normal-blended opacity.
- **`Body.opacity +0x8f8` is not a general explosion brightness knob.** It is the
  GUI alpha / inherited light-shift field; the stage-`0x29` flash body renders no
  sprite, and scaling its opacity amplified the shelling flash in the live test.
- **CCU world-line tracers** use `Gfx_DrawWorldLine` colour `0xAARRGGBB`: alpha is
  line opacity, RGB is brightness, width is in screen pixels.
- **`Effect_SetColour4f` (`0x140126530`) is inert for render brightness.** It writes
  `fx+0x15c..+0x168`, which is read only as an `HGE_Random(min,max)` range into a
  particle-record slot that the render/simulate path does not consume.

## Tactical 180 mm shell

`FireShell` (`0x1400300d0`) case `0x19` creates the 180 mm HE round through
`Body::BulletImpact__` / `Body_InitializeCannonShell` (`0x140052a80`). The round is
a `0.375`-unit physics body with no particle trail, plus a very bright warm light:

| Field | Offset | 180 mm HE value |
|---|---:|---|
| shell body | `Body` | `0.375`-unit 3-vertex/diamond mesh, no sprite |
| light power | `Body+0x92c` | `10000` |
| light colour | `Body+0xa00..+0xa0c` | `1.0 / 0.9843 / 0.8235`, alpha `1.0` |
| light fade | `Body+0xa10` | power × `10` |
| opacity | `Body+0x8f8` | `1.0` (not the glow control) |

The light is accumulated into the 30×20 light grid by `handleLightShifts_`
(`0x1401b2411`): a body wins the cell when its `lightPow` is at least the current
cell power, stores its colour/position, then adds `lightPow` to the cell.
`Scene_BuildLightBatch` (`0x140224480`) turns non-zero cells into light quads with
alpha proportional to accumulated power. Dimming `+0x92c` is therefore the direct
way to dim the shell's glow; `+0x8f8` does not feed this grid.

## Explosion particles and sprites

`FX_SpawnExplosionDebris` (`0x1401c7270`) creates one stage-`0x29` flash Body plus
particle FX through `FX_LoadParticle` (`0x1401218f0`),
`FX_CreateRegisteredWithFrameSets` (`0x140122200`) and
`FX_CreateFromMediaFile` (`0x140122650`). The FX object is `0x270` bytes.

Particle colours live in the FX object:

| Field | Offset |
|---|---:|
| base R/G/B/A | `+0x1dc` / `+0x1e0` / `+0x1e4` / `+0x1e8` |
| delta R/G/B/A | `+0x1ec` / `+0x1f0` / `+0x1f4` / `+0x1f8` |
| colour variance | `+0x1fc` / `+0x200` |

`FX_SetupParticleEmission` (`0x140122e10`) samples the start colour between the
base and delta values and copies the end colour from the delta fields.
`FX_RenderParticles` (`0x14011f690`) tints the quads from those per-particle
records, using the blend state from the `.psi` media. Scaling the base and delta
RGBA before the first FX tick covers both additive glow and alpha-blended smoke.
The `fx+0x16d/0x170` fixed-colour override is for map route trails, not battle
explosions.

For a shelling-only change, the global FX list is enough to identify exactly the
objects created by one synchronous impact:

- `0x1439e5fd8` holds a **pointer to the sentinel node** (not the sentinel itself).
- `0x1439e5fe0` is the element count (64-bit).
- A node is `0x18` bytes: previous link at `+0x0`, next/back link at `+0x8`, FX
  object at `+0x10`.
- Start at `*(sentinel+8)` (newest) and follow `+0x8` to walk older entries.
- FX owner Link is at `+0x50`; the target Body is at `FX+0x58`.
- `FX_CreateFromMediaFile` dust FX never calls `SetLink`, so their owner is null;
  skip them rather than treating them as failures.
- The flash Body has stage/layer `0x29` at `Body+0x8d8`, `ttl` at `+0x2c0`,
  light power `+0x92c`, and light fade `+0xa10`.
- Worst-case heavy hull hit plus plume creates about 27 FX; a 32-object bound is
  tight, 64 is safer.

## `Body.opacity +0x8f8`

`Body_UpdateRenderTransform` (`0x14004dd50`) calls
`Body_GetInheritedLightShift` (`0x140033ac0`) and stores the result in the render
transform at `+0x44`. `Body_GetInheritedLightShift` multiplies `+0x8f8` through the
Body master chain. The same field is the map-mode GUI alpha changed by
`MapModeProps_HalveFloat8f8` / `RestoreFloat8f8` (guard byte `+0xc7c`), and
`Body_UpdateHudMarkers` uses it as a gate before drawing markers.

The explosion flash Body created by `CreateShell` (`0x14004edd0`) has **no sprite**.
In the shelling replay, scaling this field to `0.01` made the visible flash worse,
not dimmer. Do not use `+0x8f8` to dim explosion sprites or the shell glow.

Generic GUI/sprite records have their own visibility/opacity float at
`Sprite+0x128`, used as a visibility gate by the Allies panel code. That is a
different path from Body opacity; its exact render-alpha use is still **[open]**.

## Practical recipe

- **Tactical 180 mm shell glow:** scale `Body+0x92c` (and optionally the light
  colour at `+0xa00..+0xa08`). Leave `+0x8f8` alone.
- **Explosion brightness/opacity:** scale FX base/delta RGBA at `+0x1dc..+0x1f8`,
  and the flash Body `lightPow +0x92c` if the screen glow should drop too.
- **Shelling-only scope:** snapshot the FX-list count before the synchronous
  spawn and walk the new nodes from the sentinel pointer; do not apply the scale to
  ordinary battle effects.
- **World-line tracer opacity:** set the alpha byte of the `0xAARRGGBB` colour
  passed to `Gfx_DrawWorldLine` (`0x140248ba0`).
