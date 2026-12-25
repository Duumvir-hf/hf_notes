# AA shell collision roll: 1.151 vs 1.163 (the "57mm hitbox shrunk" report)

Status: read from both Ghidra programs on 2026-12-25 (code only, no in-game test). Tags: legend in `../../README.md`.
1.163 is the open program `Highfleet.exe.unpacked.exe`, 1.151 is `Highfleet.exe.unpacked.exe v1.51`, base `0x140000000`.

## Answer in one paragraph

People report that 1.163 intercepts missiles/aircraft worse with 57mm guns and call it "bullet hitboxes shrunken".
**The collision polygons are identical in both versions** (same `CreateShell_` sizes, densities, 3-gon; same shape
builder, bounds, fixture creation, Box2D). What changed is `b2CFilter_ShouldCollide`: 1.163 adds a per-projectile
random roll (`Body +0x3c0`) that **turns off all collisions against aircraft, tactical missiles and heavy/strategic
missiles for a random fraction of every 37mm and 57mm shell, for the shell's whole lifetime**. 1.151 instead rolled a
0/1 flag (`Body +0x3b0`) that only gated collisions with strategic missiles (category `0x8000000`), and 57mm had the
*best* roll there (`p = 0.8`, others 0.5). So the 1.163 change is a real, large nerf to 57mm interception, but it is a
filter lottery, not geometry.

## 1. Geometry did NOT change [code, full diffs]

* `CreateShell_` 1.163 `0x14004edd0` vs 1.151 `0x14004c940`: identical except the trace line number. Same `0.5`
  half-extent factor (`0x1403527a4` 1.163 / `0x140326694` 1.151 = `0.5`), same `0.707107` for `n == -1`.
* Shape builder 1.163 `0x14001c300` vs 1.151 `0x14001bc90`: identical (pi / 2pi constants `0x14035280c` /
  `0x140352814` = `0x1403266fc` / `0x140326704`).
* `Body_ComputeMeshBounds` (vtable slot, 1.163 `0x140054720` vs 1.151 `0x140051f30`): identical, only the `+0x20c` /
  `+0x208` field offsets shift by +4.
* `Body_CreateFixture` (`0x14004b530` / `0x140049170`), `b2PolygonShape_Set` (`0x140319aa0` / `0x1402eeab0`),
  `b2World_Step` (`0x14031bc90` / `0x1402f0ca0`): identical.
* `FireShell` per-ammo `CreateShell_` args (size A for both extents, density rho, n=3 except rockets/canisters n=4/3):

| ammo index | shell | 1.151 A / rho | 1.163 A / rho |
|---|---|---|---|
| 5 | 37mm | 1.25 / 2.0 | 1.25 / 2.0 |
| 10 | 57mm | 1.25 / 7.5 | 1.25 / 7.5 |
| 15 | 100mm | 0.25 / 4185 | 0.25 / 4185 |
| 20 | 130mm | 0.25 / 8317.5 | 0.25 / 8317.5 |
| 25 | 180mm | 0.375 / 6666.67 | 0.375 / 6666.67 |
| 30 | 203mm | 0.625 / 1920 | 0.625 / 1920 |
| 40 | 305mm | **0.625 / 3200** | **0.375 / 6666.67** (see s5) |
| 90 | harpoon | - (no case) | 0.625 / 3200 |

  Spread is also unchanged: 0.05 for 37/57/100mm, 0.02 for the rest. 57mm TTL 3.0 s in both, speed 700, HP 1.0, mass
  the same. `BulletImpact__` collision layer went `0x7` (1.151) -> `0xf` (1.163), i.e. broader.

## 2. The 1.163 gate: `Body +0x3c0` random roll in `b2CFilter_ShouldCollide` [code]

`b2CFilter_ShouldCollide` 1.163 `0x1402858c0`, gate at `0x140285b1b..0x140285c05` (both directions: `RSI` = Body A,
`RDI` = Body B). For a body A with `A.launchTimer = *(float*)(A+0x3c0)`:

```
if (0.0 < A.launchTimer) {
    threshold = 0.0;
    if (checkShipPartFlagActive(B, 0x8000000))                 // strategic / map missile
        threshold = 0.9;                                        // [0x1403527b0] = 0.9f
    else if (checkShipPartFlagActive(B, 0x4000)                 // tactical missile (Zenith, MDL_MISSILE_01)
          || checkShipPartFlagActive(B, 0x400)                  // aircraft
          || (B.meta(+0x1c0) & 0x405) == 0x405)
        threshold = 0.8;                                        // [0x140354710] = 0.8f
    if (A.launchTimer < threshold) return false;                // NO COLLISION
}
```

`checkShipPartFlagActive` 1.163 `0x140049470` tests `GetStats(part+0x188)->m_category(+0xb0) & flags == flags`.
The constant `[0x1403527a4]` = 0.5 is the same-value random for the two-shells rule just below. The gate is symmetric
(A and B each tested), and applies to every body with `+0x3c0 > 0`: shells, AA interceptors, K-13 (see s3).

**`+0x3c0` is NOT a timer.** Nothing decrements it. Full writer list in 1.163 (search for operand `+ 0x3c0`):
`FireShell` (7 stores, s3), `AirDefense_LaunchInterceptor` (`0x14002e51d`), `AirDefense_FireInterceptorFromOwner`
(`0x14002e75d`), `AircraftLogic_LaunchAAMissile` (`0x14000f714`), `Projectile_ExplodeAndCluster` (copies the parent's
value to bomblets at `0x140033307`), and `Body_InitDefaultFields` `0x140049570` (inside `0x1400498e0`) which writes
`-1.0f` (`0xbf800000`) to `+0x3c0`; called from Body ctor `0x140015ed0` at `0x1400166ef`. The only readers are
`ShouldCollide` (`0x140285b1b..0x140285bf8`). The notes' old name "launch timer" and "launch grace for missiles" are
wrong: it is a permanent per-projectile random threshold rolled at creation.

## 3. Who rolls it in 1.163 `FireShell`, and with what `n` [code]

Value = `Math_MaxOfRandomSamples(n)` (`0x1401af7b0`): max of `n` `HGE randFloat(0.0, 1.0)` draws; `n <= 0` gives 0.0.
`FireShell` 1.163 `0x1400300d0`, `EAX = ammo->index(+0x154) - 5`; `RBX` = owner creature, `[RBX+0xad4]` side float
(`> 0` = player side, per `structures.md`).

| case | ammo | store | n |
|---|---|---|---|
| 5 | 37mm | `0x140030485` -> `0x14003048a` | player (`side > 0`): **5**; AI: **5**, or **4** if `Profile+0x164` (easy flag) |
| 10 | 57mm | `0x1400305e2` -> `0x1400305e7` | player: **3** (reuses CreateShell `ESI=3`); AI: **3**, or **2** if `Profile+0x164` |
| 15..40 plain shells | 100/130/180/203/305mm | none | **-1.0** default -> gate skipped |
| 51, 52, 54, 55 | rockets | `0x140030eb8`, `0x1400313ec`, `0x140031a01`, `0x140031c6e` | **1** (`ECX=1` before each call) |
| 90 | harpoon | `0x140030bea` (`ECX=1` at `0x140030be0`) | **1** |
| non-shell | AA interceptor missiles | `0x14002e51d`, `0x14002e75d` | **8**, or **6** when `Profile+0x164` |
| non-shell | K-13 AAM | `0x14000f714` | **4** |

37mm's block also has an unrelated 50% `rand > 0.5` early-return path (`0x14003043b..0x1400304a3`, returns 1 via
`0x140032d6c` vs the common epilogue); the `+0x3c0` store happens before it.

## 4. The 1.151 counterpart: `EvaluateHostilityPair` and `+0x3b0` [code]

The 1.151 contact filter is `EvaluateHostilityPair` `0x140263300` (vtable `0x14033cda0`, installed in
`PrepareMainLoop` at `0x14019e205..0x14019e220`; 1.151 physics world global `0x143921f80`). Its ONLY rule using the
FireShell roll is:

```
if (A.specialFlag(+0x3b0) == 0.0f && checkShipPartFlagActive(B, 0x8000000)) return 0;   // strategic only
if (B.specialFlag(+0x3b0) == 0.0f && checkShipPartFlagActive(A, 0x8000000)) return 0;
```

There is **no** restriction against category `0x4000` or `0x400`: in 1.151 every shell can hit aircraft and tactical
missiles. The 1.151 `FireShell` (`0x1400307f0`) rolls `+0x3b0` for every shell case:
`specialFlag = (rand[0,1] < behavior * p)` (stores at `0x140030b81`, `0x140030ce5`, `0x140030e0f`, `0x140030f39`,
`0x140031060`, `0x14003118b`, `0x1400312b2`), where
`p = 0.5` default (`0x140326694`) and `0.8` for 57mm (`0x140328590`); rockets use `[0x140326688]` = 0.2.
`behavior`: player / neutral / difficulty >= 2 = 1.0; enemy on difficulty 0 (`[0x1439220b0] == 0`) = 0.5, difficulty 1
= 0.75 (`0x14032858c`). So the player's 57mm had an **80 %** anti-strategic-missile pass, other calibers 50 %.

## 5. Consequence: pass rates (player's shells) vs 1.151

Collide requires `timer >= threshold` (strict: blocked when `0 < timer < threshold`; ties are measure zero). For a
shell with `n` samples, `P(timer >= t) = 1 - t^n`.

| shell | vs aircraft (0x400), tactical missile (0x4000), meta 0x405 | vs strategic missile (0x8000000) |
|---|---|---|
| 1.151 57mm | **100 %** | **80 %** |
| 1.163 57mm, n=3 | **1 - 0.8^3 = 48.8 %** (51.2 % always pass through) | **1 - 0.9^3 = 27.1 %** (72.9 % never hit) |
| 1.151 37mm | 100 % | 50 % |
| 1.163 37mm, n=5 | 1 - 0.8^5 = 67.2 % | 1 - 0.9^5 = 41.0 % |
| 1.163 100..305mm | 100 % (timer -1.0) | 100 % |
| 1.163 57mm AI easy, n=2 | 36.0 % | 19.0 % |
| 1.163 37mm AI easy, n=4 | 59.0 % | 34.4 % |
| 1.163 AA interceptor, n=8 | 1 - 0.8^8 = 83.2 % | 1 - 0.9^8 = 57.0 % |
| 1.163 K-13, n=4 | 59.0 % (vs aircraft/other AAM/nuke rules) | 34.4 % |

This is why the reports single out **57mm**: it went from the best anti-missile gun in 1.151 to just under half of its
shells being unable to touch aircraft or tactical missiles, and ~73 % unable to touch strategic missiles.

## 6. Also found: 305mm shell body changed (unrelated to 57mm) [code]

1.151 case 40 block `0x1400311a2`, `CreateShell_` at `0x1400311f7`: size `[0x14032856c]` = 0.625, density
`[0x140328748]` = 3200, shake `[0x1403286bc]` = 60. 1.163 case 40 jumps into the 180mm block (`0x140030a8e` ->
`0x14003087d`, `CreateShell_` `0x1400308ad`): size `[0x1403546c0]` = 0.375, density `[0x1403548d0]` = 6666.67, shake
`[0x1403524dc]` = 30. The old 305mm body is what 1.163 case 90 (harpoon) uses (`0x140030abb`, `CreateShell_`
`0x140030b13`). Note vanilla `MDL_CANNON_305_2` has `m_weapon_caliber = 25` (fires 180mm), so index 40 is only reachable
via custom ships/mods.

## 7. If a mod restores sensible AA interception [proposal, not built]

* Cleanest, smallest: patch the two 1.163 threshold constants in `.rdata` to `0.0f`:
  `0x140354710` (0.8, aircraft/tactical missiles) and `0x1403527b0` (0.9, strategic missiles). With threshold 0.0 the
  block condition `threshold > timer` is never true for `timer > 0`, so the gate is disabled for every body (37/57mm
  shells, AA interceptors, K-13, rockets). 8 bytes total, no code hooks, works no matter who sets `+0x3c0`.
* Narrower (shells only): NOP the two FireShell stores `0x14003048a` and `0x1400305e7` (9 bytes each,
  `MOVSS [r13+0x3c0],xmm0`). Then 37/57mm shells keep `-1.0` and the gate is skipped; AA interceptors/K-13 are still
  rolled. This restores 1.151's 100 % vs aircraft/tactical missiles, but also removes the 1.163 20 %/10 % anti-strategic
  gate that 1.151 had at 80 %/50 % - if the 1.151-like nuke lottery is wanted, do not NOP 57mm; instead force the
  threshold behaviour per target.
* Alternative if the roll is to be kept as a "dud" mechanic: force the FireShell case 5/10 store to a constant `1.0f`
  (the value passes the 0.9 check too) or scale `n` up; the store is a 9-byte MOVSS that can be replaced by a
  constant store to `[r13+0x3c0]`.
* Also check whether the 305mm body should be restored to 0.625/3200 if mods use index 40; the 1.163 behaviour is that
  case 40 is identical to the 180mm shell.
