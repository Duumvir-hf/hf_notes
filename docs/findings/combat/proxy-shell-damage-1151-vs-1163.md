# Proxy-fuse shells (`_PROXY`, logic 160): 1.151 vs 1.163 and the damage-vs-missiles knob

Status: read from both Ghidra programs on 2026-12-27 (code only, not live-tested). Tags: legend in `../../README.md`.
1.163 = `Highfleet.exe.unpacked.exe`, 1.151 = `Highfleet.exe.unpacked.exe v1.51`, base `0x140000000`.

## Short answer

A `_PROXY` shell does not hit the target directly: the logic-160 fuse bursts it within 150 u into fragments whose
blasts kill the target. In 1.163 the cheap **100mm proxy** ($50/shell; 130mm $100, 180mm $200) makes 5 fragments of
explosive 2.8 each, doing **16 damage at the centre** per fragment hit to a player's target (owner factor 1.0); a
tactical missile part (`MDL_MISSILE_01` Zenith, category 0x4000, body `m_health = 20` in `parts.seria`) dies to **2
fragment hits**. 130mm fragments do 20 (one-shot) and 180mm fragments 23 (one-shot, 15 fragments). Against strategic
missiles (category 0x8000000) 1.163's fragment roll passes 57% of bursts, where 1.151's fragment flag passed only 5%
per fragment.

**Yes, the damage can be reduced against missiles (and/or planes) cleanly**: hook `Body_AreaDamageFromBlast`
(1.163 `0x14002cdc0`, 1.151 `0x14002dca0`), which receives both the victim Body and the exploding Body plus the base
damage float. Scale the base damage only when the exploder is a proxy shell / proxy fragment and the victim is a
missile or aircraft. No collision filter change is needed (unlike the AA shell roll, hits stay hits). The hook has the
same shape in both versions; the fuse numbers differ (s2, s3), so tune per version.

## 1. How the 1.163 fuse works [code]

`creatureLogic` logic-160 block `0x14003409f` (no function entry; inside `creatureLogic 0x140033b90`), state in
`+0x3cc`, timer in `+0x3d0`:

* State 0 (`0x140034890`): `+0x3d0 = 100 / |v|` (`[0x1403524e0]` = 100); state -> 1.
* State 1: timer counts down; `< 0` -> state 2.
* State 2 (`0x1400340c8..0x140034296`): scans the whole body array `0x143a33c90` (count `0x143a51150`). Candidate:
  active (`vtable+0x78`), `layer (+0x1f0) != 0`, `+0x948 == 0`, different owner group (`+0xc0` vs shell's; skipped
  when the shell has no owner `+0xb8`), not `meta & 0xd == 0xd` (`Part_HasAllFlags 0x14001dab0` with 0xd), distance
  `0x14020fb80(shell, body) <= 150` (`0x140354870`), angle between velocity direction and direction to the body
  `< 0.628319 rad` (`0x1403546f0`).
* On trigger (`0x1400341f4..0x14003429c`), with `E = shell->explosivePower (+0x2dc)`:
  - `n = trunc(clamp(E * 0.25, 5, 15))` (`0.25` `0x14035279c`, low `5` `0x140352810`, high `15` `0x14035281c`);
  - `Projectile_ExplodeAndCluster 0x140032fb0(shell, angleSpread 1.0 [0x1403524d8], n, E/n, armorPiercing 0,
    ttl 0.3 [0x1403546b0], angle 0, impulseScale 1000 [0x140352844])` (call `0x140034269`);
  - then `shell->explosivePower = max(E / 5, 10)` (`0x14003426e..0x140034282`, `[0x140352818]` = 10) and
    `vtable+0x200` = `Body_DieExplode` (`0x140023ac0`).
* `Projectile_ExplodeAndCluster` `0x140032fb0` makes each fragment: `Body::Body`, `CreateShell(20, 20, 0.001, 3)`,
  `bullet = 1`, added to `Level_m_world`, owner link copied from the shell, `ttl = desowningTimer = desowningTime =
  0.3`, `ttlDesolveTime = 0.1`, `collisions = 2`, `stage = 0x29`, `layer = 7`, `health = maxHealth = 5`,
  `explosivePower = E/n`, `meta |= 0x405`, `collisionSensor = mass`, `dragLinear = 0.001`, `side` copied, velocity =
  impulse `rand(0.5, 1.0) * 1000 * mass` along the shell's velocity direction rotated by `rand(-0.5, +0.5)` rad
  (`angleSpread * 0.5`). It also creates the visual "strides" effect body.
* `launchTimer (+0x3c0)` on fragments (1.163 AA gate): if the source shell's `+0x3c0 >= 0`, fragments inherit it;
  otherwise they get `Math_MaxOfRandomSamples(8)` for the player/creature owner, or 8 on normal / 6 on easy
  (`Profile+0x164`) otherwise (`0x140032fb0` prologue). Because proxy shells come from 100mm+ cases in `FireShell`,
  their `+0x3c0` is `-1.0`, so proxy fragments get the roll: for the player, 16.8% of bursts cannot collide with
  aircraft/tactical missiles (`roll < 0.8`) and 43.0% cannot collide with strategic missiles (`roll < 0.9`); easy AI
  bursts are 26.2% / 53.1% blocked. See [aa-shell-collision-roll-1151-vs-1163.md](aa-shell-collision-roll-1151-vs-1163.md).

Proxy shell `explosivePower` comes from the base ammo (the `_PROXY` entry copies the base shell and sets `logic = 160`,
price and rarity; `DefineAmmos 0x140256f10`): **100mm E = 14, 130mm E = 20, 180mm E = 82** (`0x41600000` at
`0x1402576d4`, `0x41a00000` at `0x140257951`, `0x42a40000` at `0x140257bce`). Proxy ammo prices: 100mm 50, 130mm 100,
180mm 200 (`+0x170`).

## 2. What changed in 1.151 [code]

* Fuse block `0x140033ac0` (inside `creatureLogic 1.151 0x1400335b0`), state `+0x3bc`, timer `+0x3c0`: same 150 u
  (`0x1403286f0`) and 0.628319 rad (`0x140328570`) scan, same state-0 `100 / |v|` (`0x1403263f0`).
* Burst call at `0x140033c80` to `Projectile_ExplodeAndCluster 0x14002c170`: `XMM1 = 1.0` (angle spread),
  `XMM2 = 30.0` (`0x1403263ec`), `R9D = 10` (cap), stack `ttl = 0.3` (`0x140328530`). Inside the helper the count is
  `min(10, E * 30)` -> **10 fragments for every vanilla proxy calibre**; each gets `explosive = E / count`; the parent
  gets `explosive = max(E / 5, 10)` and dies (the helper does both, unlike 1.163 where logic 160 does the parent part).
* Fragment setup is the same shape: `CreateShell(20,20,0.001,3)`, `bullet`, `layer = 7`, `ttl = 0.3`, hp 5,
  `meta |= 0x405`, `collisionSensor = mass`, `dragLinear = 0.001`, `side` copied. Differences:
  - In 1.151 each fragment's speed is `Body_SetLinearVelocity(helper)(source velocity)` then a random impulse (not
    just the 1.163 500-1000 impulse); same `rand(-0.5, 0.5)` angle spread.
  - In 1.151 each fragment rolls `field218_0x3b0 = (rand[0,1] < f * 0.05)`, with `f = 1.0` for player/other and
    `0.3`/`0.6` for easy/difficulty-1 enemy owners (per fragment, inside the loop). `EvaluateHostilityPair`
    (`0x140263300`) blocks a collision only when this flag is 0 **and** the other body is category `0x8000000`
    (strategic launch); so player proxy fragments pass 5% vs strategic missiles, 100% vs everything else.
  - 1.151 has no `/5` armour rule in `Body_AreaDamageFromBlast 0x14002dca0` (1.163 rule: armoured victim, exploder
    `meta & 0x405 == 0x405`, explosive < 100); consequences for proxy-vs-armour in s2b.

Per-version table for `_PROXY` bursts (E = base explosive; player's shell, owner factor 1.0):

| calibre | E | 1.151 fragments n / E each | 1.151 centre dmg per fragment | 1.163 n / E each | 1.163 centre dmg per fragment |
|---|---|---|---|---|---|
| 100mm | 14 | 10 / 1.4 | **11.8** | 5 / 2.8 | **16.7** |
| 130mm | 20 | 10 / 2.0 | **14.1** | 5 / 4.0 | **20.0** |
| 180mm | 82 | 10 / 8.2 | **28.6** | 15 / 5.47 | **23.4** |

So 1.163 halves the fragment count of 100/130mm and raises the per-fragment damage (same total explosive), makes
180mm 15 smaller fragments, and changes the strategic-missile gate from 5% per fragment (1.151) to 57% of bursts
(1.163). Any balance work has to account for both.

## 2b. Armour: 1.151 full damage, 1.163 divides fragment blast by 5

This is the answer to the recollection that `_PROXY` hurt armour much more in 1.151 than in 1.163. The 1.163
`Body_AreaDamageFromBlast` (`0x14002cdc0`) has an extra step after computing `iVar7 = floor(5 * baseDamage * (1 -
d/R)^2)`:

* if the victim is armoured (`Stats category (+0xb0) & 0x2`, e.g. `MDL_ARMOR*` plates), the exploder exists,
  `(exploder->meta (&0x1c0) & 0x405) == 0x405`, and `exploder->explosivePower (+0x2dc) < 100`, then the damage is
  divided by five: `floor(iVar7 / 5)` (the decompile's "if `(uVar6 >> 1 & 1)` ... divide by 5" block; the probe log
  line for an ordinary shell reads `meta=0x0d /5=N`, because `0x0d` does not satisfy the `0x405` mask).
* Proxy fragments satisfy both conditions: `Projectile_ExplodeAndCluster` sets `meta |= 0x405` and passes `E/n`
  = 2.8 / 4.0 / 5.47 (all < 100) for the three calibres. So **every 1.163 proxy fragment blast is /5 against armour**.
  The parent shell (`meta = 0x0d` from `BulletImpact__`) does NOT get `/5`; only its fragments do.
* The 1.151 area routine (`0x14002dca0`) has **no corresponding rule** (recorded in
  `explosion-damage-1151-vs-1163.md`; its `Projectile_ExplodeAndCluster 0x14002c170` also sets `meta |= 0x405` on the
  fragments, but the 1.151 area routine never reads the flag).

Integer centre damage per fragment vs an armour plate (player's shell, k = 1.0; `floor(10 * sqrt(E/n))`, then the
1.163 `/5` floor):

| calibre | 1.151 per fragment (full) | 1.151 fragments | 1.163 pre-/5 | 1.163 per fragment after /5 | 1.163 fragments |
|---|---|---|---|---|---|
| 100mm | 11 | 10 | 16 | **3** | 5 |
| 130mm | 14 | 10 | 20 | **4** | 5 |
| 180mm | 28 | 10 | 23 | **4** | 15 |

So per fragment 1.151 did ~3.7x / 3.5x / 7x the 1.163 damage to armour, and for 100/130mm it also had twice as many
fragments per burst. This `/5` rule (an addition in 1.163, not a 1.163 nerf of 1.151) is the reason 1.151 proxy felt
brutal against armour. The 1.163 static reading is from 2026-12-27/29; the 1.151 no-rule statement is from the earlier
2026-11-25/27 read (the 1.151 program was not open for a fresh re-disassembly on 2026-12-29).

## 3. Blast damage arithmetic and target HP [code + test-install data]

All damage from a proxy burst reaches the victim through `Body_AreaDamageFromBlast` (see s4): for `Body_Explode`
the base passed is `2 * sqrt(explosive) * k` (`k = 1.0` for the player's own explosions, `0.66` otherwise; the
`incendiary`/armour thresholds are separate), then the routine computes
`damage = floor(5 * base * (1 - d/R)^2)` with `R = sqrt(explosive)`, `d = distance(centre, victim centre) - victim
radius (+0x20c)`. At point-blank (`d <= 0`) that is `10 * sqrt(E_frag) * k`.

* **Tactical missiles** (`m_category = 0x4000`): `MDL_MISSILE_01` Zenith in `163 Highfleet/Libraries/parts.seria` has
  body `m_health = m_health_max = 20`; its stats record in `OL.seria` also carries `m_launched_health = 5` (the
  map-level missile health; whether the battle body's health is overwritten from it at launch was not re-traced).
  Armour threshold does not apply (blast calls `Body_ApplyDamage` with direct flag 0). So:
  100mm fragment 16 -> 2 hits; 130mm fragment 20 -> 1 hit; 180mm fragment 23 -> 1 hit. Enemy owners with `k = 0.66`
  do 11 / 13 / 15 instead (100mm 2 hits, 130mm 2 hits, 180mm 2 hits).
* **Strategic missiles** (`m_category = 0x8000000`): same blast path; whether the body also has 20 HP or another value
  was not checked here. Planes (`m_category = 0x400` and/or `+0xa20 != 0`) additionally get the 1.163 x5 aircraft
  multiplier inside `Body_AreaDamageFromBlast`, so a 100mm fragment does ~83 to a plane.
* Parent shell blast: at the fuse point (up to 150 u from the target) its radius is `sqrt(max(E/5,10))` = 3.16
  (100/130mm) or 4.05 (180mm), so it normally misses the target unless the target is nearly touching the shell.
  The fragments (speed 500-1000, ttl 0.3, fan ±0.5 rad) are what hit.

## 4. Hook recipe: reduce proxy damage vs missiles (and optionally planes) [proposal]

`Body_AreaDamageFromBlast` is the single choke point for every blast victim; it is called 4x from `Body_Explode`
(1.163 `0x14002a513`, `0x14002a7f6`, `0x14002a97e`, `0x14002aa5f`) plus once from `b2CListener_PreSolve`
(`0x140284960`). Hook its entry (1.163 `0x14002cdc0`, ~0x32d bytes; 1.151 `0x14002dca0`).

Register/stack contract at 1.163 entry (`0x14002cdc0` disassembly):

```
RCX  = victim Body (-> RBX)
RDX  = exploder Body (-> RBP; the parent shell or a fragment)
XMM2 = baseDamage (float; -> XMM10; the value to scale)
XMM3 = blastRadius (float; -> XMM11)
[entry rsp+0x28] = Vec2* blastCentre
[entry rsp+0x30] = float* outFraction
[entry rsp+0x38] = incendiary float
[entry rsp+0x40] = flag byte
```

The function immediately does `*outFraction = 0`, gets the victim world pos, computes the falloff, then applies
`baseDamage *= 5` for aircraft (`victim+0xa20 != 0`) at `0x14002cf24..0x14002cf2d`, then
`damage = floor(5 * baseDamage * (1-d/R)^2)`. So scaling `XMM2` at entry is the whole change.

Suggested filter:

1. **Victim class**: `GetStats(victim+0x188)->m_category (+0xb0)`; mask against `0x4000` (tactical missile),
   `0x8000000` (strategic missile), and optionally `0x400` (aircraft; equivalently `victim+0xa20 != 0`). Use the
   safe test (`checkShipPartFlagActive 0x140049470` returns false if stats are missing).
2. **Proxy exploder**:
   - parent proxy shell: `exploder->logic (+0x3c4) == 160`;
   - proxy fragment: `(exploder->meta (+0x1c0) & 0x405) == 0x405` and `logic == 0`. Caveat: all
     `Projectile_ExplodeAndCluster` fragments (proxy, logic-150 airburst, rocket cluster) get `meta |= 0x405` and
     leave `logic == 0`; if you need strictly proxy-only, tag fragments by hooking `Projectile_ExplodeAndCluster`
     (`0x140032fb0`) when `source->logic == 160`, or keep a small set of the fragment pointers. A broader small-blast
     nerf against missiles is also defensible.
3. **Scale** `XMM2`: e.g. `× 0.25..0.4` for missile classes (`0x4000 | 0x8000000`) and a plane factor that accounts
   for the in-function x5: `S = 0.2` cancels the aircraft x5 (net 1x base), `S = 0.4` leaves 2x. With `S = 0.3`, a
   100mm fragment does ~5, 130mm ~6, 180mm ~7 to a missile: 3-4 hits to kill a 20 HP tactical missile instead of
   1-2, and the parent shell is covered by the same test.
4. For 1.151 use the same function role (`0x14002dca0`); field offsets differ: `logic` `+0x3b4`, `aircraftLogic`
   `+0x9e8`, `explosivePower` `+0x2cc`, `meta` `+0x1c0`, stats index `+0x188`, Stats category `+0xb0` same as 1.163
   ([../../../version-differences.md](../../version-differences.md)). Its 1.151 fragments are `specialFlag`-rolled
   instead of `launchTimer`-gated (s2), so the effective pre-damage pass rates differ even with the same damage scale.

Do **not** fix this by changing the `ShouldCollide` roll for proxy fragments: that reintroduces the "shot passes
through the target" feel. Damage scaling keeps the visual hit and makes the HP cost tunable; alternatively raise the
missile bodies' health or make the fragment count/size per-calibre, but that changes all blast sources or all targets.
