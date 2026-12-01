# Explosion radius, fall-off and the visible explosion (1.163)

Status: read in Ghidra 2026-12-01 and **verified in play** the same day in `hf-customizable-explosions-radius` v1.0.0 (https://github.com/Duumvir-hf/hf-customizable-explosions-radius).
Addresses are 1.163, image base `0x140000000`. Related: [blast-and-penetration.md](blast-and-penetration.md)
(the damage chain and the armour shadows), [nuke-mechanics-1.163.md](nuke-mechanics-1.163.md).

The useful result: **radius, damage scale, fall-off and the picture on screen are four separate
knobs**, although vanilla derives the first three from `explosive_power` and the fourth from the
damage scale.

## 1. Radius and damage scale are two registers

`Body_Explode` `0x140029b60`, right after `E = body+0x2dc`:

```text
140029c18  SQRTSS XMM14, XMM1        XMM14 = sqrt(E)
140029c2b  ADDSS  XMM14, XMM14       XMM14 = 2*sqrt(E) = S   (the damage scale)
140029c30  MOVAPS XMM13, XMM14
140029c3d  MULSS  XMM13, XMM9        XMM13 = 0.5*S = sqrt(E) = R   (the radius)
140029cb9  MULSS  XMM14, XMM6        S *= 0.66 unless the shooter is the player ship
```

`XMM13` is the radius for the rest of the function and is written nowhere else:

| use | address |
|---|---|
| candidate gather | `14002a060`, `14002a075` (each `MOVAPS XMM6,XMM13`, then `MAXSS XMM6, 200.0` on the AP path) |
| blast-centre helper `0x14002d0f0` | `14002a172` `MOVAPS XMM2,XMM13` |
| the four `Body_AreaDamageFromBlast` calls | `14002a509`, `14002a7e8`, `14002a971`, `14002aa52` (`MOVAPS XMM3,XMM13`) |
| direct-hit range tests | `14002a936`, `14002aa1c` `COMISS XMM13,[RDI-0x1c]` |
| camera shake | `14002abab` `MULSS XMM13,[0x1403527cc]` (`1.5`) |

`S` lives in `XMM14` and is spilled to `[RBP+0xf8]`; nothing derives it from `XMM13`. Replacing
`XMM13` therefore changes reach and leaves the damage per part untouched.

Constants: `0x1403527a4` `0.5`, `0x1403546f8` `0.66`, `0x140352810` `5.0`, `0x1403524d8` `1.0`,
`0x1403524e0` `100.0`, `0x1403527cc` `1.5`, `0x140352804` `3.0`, `0x140352824` `50.0`,
`0x14035282c` `200.0`, `0x140354678` `0.025`.

## 2. The fall-off is one 12-byte block

`Body_AreaDamageFromBlast` `0x14002cdc0`:

```text
14002cf3b  SUBSS XMM1, XMM11         d_edge - R
14002cf44  DIVSS XMM0, XMM11         1/R
14002cf49  MULSS XMM1, XMM0          u = (d_edge - R)/R
14002cf4d  MOVAPS XMM6, XMM1         \
14002cf50  MULSS XMM6, XMM10          > XMM6 = S*u^2
14002cf55  MULSS XMM6, XMM1          /
14002cf59  MOVAPS XMM0, XMM6
14002cf5c  MULSS XMM0, XMM9          * 5.0
14002cf61  CALL 0x1403365fa          floorf
```

`u` is strictly inside `(-1, 0)` — `R <= d_edge` returns at `0x14002cf11`, and `d_edge` is clamped
at zero at `0x14002a274` — so a general `|u|^p` never evaluates at an endpoint.

The same function is also called from `b2CListener_PreSolve` `0x140284960` (the decoy/truss
proximity blast), which computes its own radius; a radius override does not reach that path, a
fall-off override does.

## 3. The picture is a queued record, not the airblast `Body_Explode` spawns

This cost a day. `Body_Explode` contains its own `Media/Prt/airblast_01.psi` spawn, once per damaged
victim (`0x14002b2c2` path A, `0x14002b422` path B, frame sets `airblast_01/02/03` +
`airblast_fire_01/02/03`, all in `Media\Tex\Midground4.res`), sized
`0.025 * clamp(1.5*R, 3, 50)`.

**That block does not run for ordinary shells.** Two battle logs with 2 385 logged detonations
produced zero calls into it: it is reached only after the damaged-victim vector at `0x1403ef050`
is non-empty, and `Body_Explode` jumps straight past it (`14002b24b JZ 0x14002b547`) when it is
empty. Patching the size there changed nothing in play.

The real chain:

```text
Body_Explode 14002ac39  New(0x24) -> record, RAX kept in [RBP+0xe8]
             14002ac6c  record+0x00 = centre.x
             14002ac73  record+0x04 = centre.y
             14002ac78  record+0x08 = XMM14 (a dither value)
             14002ac7e  record+0x0c = body+0x2e4 (kind)
             14002ac81  MOVSS XMM0,[RBP+0xf8]        S
             14002ac89  record+0x10 = XMM0           the queued "power"
             14002ac8e  record+0x14 = body+0x2e8 (incendiary)
World_ThermalPass 0x140128aee  drains the queue (container 0x1439e6038 / begin 0x1439e6040):
             XMM1=[RCX+0x14] XMM3=[RCX+0x10] R8D=[RCX+0x0c] ... -> CALL 0x1401c7270
FX_SpawnExplosionDebris 0x1401c7270
             1401c72ed  MOVAPS XMM7, XMM3            XMM7 = the queued power (S)
             1401c73a2  MULSS XMM7, 1.5
             1401c7384  XMM10 = 2.0 (or XMM13=3.0) when the record flag is set, else that value
             1401c73ad  XMM10 = 50.0 ; MINSS XMM10, XMM7      upper clamp
             1401c8391  sizeStart = (float)((double)XMM10 * 0.023)   [0x140372248]
             1401c839d  sizeEnd   = sizeStart * 4.0                  [0x1403547d0]
             1401c8395  FX+0x1c4 = sizeStart, 1401c83a5 FX+0x1c8 = sizeEnd
             1401c83ad  FX+0x190 = 20.0, 1401c83b7 FX+0x194 = 40.0   particle life
```

So the visible size is `clamp(2, 1.5*S, 50) * 0.023` — a function of `explosive_power`, **not** of
the radius. That is why a wider blast kept a small picture, and why the impact sound followed the
size once the record's power was scaled (the sound is chosen from the same record).

An entry probe on `FX_CreateRegisteredWithFrameSets` `0x140122200` that logs `RDX` (the definition
name) and the caller is the cheap way to answer "which effect is this" for any visual.

## 4. The FX object

`FX` is 0x270 bytes; `HgeParticleSystemInfo` sits at `FX+0x180`:

| FX offset | field | FX offset | field |
|---|---|---|---|
| `+0x180` | `sprite` | `+0x1c4` | `sizeStart` |
| `+0x188` | `emission` | `+0x1c8` | `sizeEnd` |
| `+0x18c` | `lifetime` | `+0x1cc` | `sizeVar` |
| `+0x190` | `particleLifeMin` | `+0x1d0` | `spinStart` |
| `+0x194` | `particleLifeMax` | `+0x1d4` | `spinEnd` |
| `+0x198` | `direction` | `+0x1d8` | `spinVar` |
| `+0x19c` | `spread` | `+0x1dc`..`+0x1e8` | `colorR/G/B/A` |
| `+0x1a0` | `relative` | `+0x1ec`..`+0x1f8` | `dColorR/G/B/A` |
| `+0x1a4`/`+0x1a8` | `speedMin`/`speedMax` | `+0x1fc` | `age` |
| `+0x1ac`/`+0x1b0` | `gravityMin`/`gravityMax` | `FX+0xac` | the effect scale from the `.psi` |
| `+0x1b4`..`+0x1c0` | radial/tangential accel | `FX+0x244` | the render-time scale |

`FX_SetupParticleEmission` `0x140122e10` computes, per particle, `size = Random(sizeStart, sizeEnd) *
FX+0xac` and a growth rate `(sizeEnd - size) / lifetime`, and `FX_RenderParticles` `0x14011f690`
passes `halfWidth = particle_size * FX+0x244` to
`Gfx_QuadRenderEx(quad, x, y, rotation, halfWidth, halfHeight)`.

## 5. Tying a body back to its ammo

`Body_InitializeCannonShell` `0x140052a80` copies exactly four fields out of the `Ammo` record and
keeps no pointer to it:

| body | from `Ammo` | field |
|---|---|---|
| `+0x2dc` | `+0x160` | `explosive_power` |
| `+0x2e0` | `+0x164` | `penetrative_power` |
| `+0x2e8` | `+0x168` | `incendiary_power` |
| `+0x3c4` | `+0x150` | the projectile logic id |

`+0x1c0` gets `meta = 0xd` (`140052b38`, a qword store) and `+0x1f0` gets the layer `0xf`; `& 0xd ==
0xd` is the game's own "this is a projectile" test, so a ship part can never match by accident.

That quadruple is therefore the identity of an explosion, and it is enough to key per-ammo settings
without hooking the launch path. The table is `AmmoDefList` `0x143a13be0` (begin) / `+8` (end),
stride `0x188`, built by `DefineAmmos` `0x140256f10`; `ammo-extended` replaces the storage and keeps
the layout, so the lookup must happen at the first explosion, not at mod init.
