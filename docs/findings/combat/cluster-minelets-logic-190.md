# `creatureLogic` id 190: cluster minelets (engine-thrust proxy fuse, directed fragment, armour `/5`)

Status: **[V]** static read in Ghidra 1.163 (`Highfleet.exe.unpacked.exe`, image base `0x140000000`) on 2026-12-11. The blast arithmetic (`Body_Explode`, `Body_AreaDamageFromBlast`) is the same code path previously verified in play by `hf_hitscan`/`hf_blast`; the minelet logic itself is **not** run in game for this note.

Question: logic 190 is cluster minelets, normally launched by `MDL_MISSILE_CLUSTER_SFW_01` on airburst; a regular ammo can be given that logic. How is a minelet different from a regular munition, how does it decide to proxy-fuse, and why does it do almost nothing to armour while killing internals?

Short answers:

1. The minelet is a tiny, long-lived, **contact-armed** body (0.3 x 0.3 diamond, layer 7, health 5, `meta 0x20005`, drag 0.01) that only runs the logic-190 fuse. A regular round given logic 190 keeps shell physics (layer 0xF, `meta 0xD`, health 1, the ammo's ttl/drag/explosive) and, crucially, **never sets `collisionSensor +0x38c`**, so it cannot contact-detonate; only the fuse or its ttl ends it.
2. The fuse is a single scan: the **first** body in the global body array that is an engine part (`m_category & 0x100`), has an owner creature whose accumulated engine-force vector `+0x1804/+0x1808` is **non-zero** (i.e. that ship is applying thrust), and is within **150** units centre-to-centre. No side check, no cone, no flare rule, not nearest. On a hit it fires one directed fragment (full explosive, 2000 u/s, 1.0 s ttl) at the engine and dies.
3. The fragment is a `Projectile_ExplodeAndCluster` body with `meta |= 0x405` and `explosivePower < 100`, which is exactly the condition under which `Body_AreaDamageFromBlast` divides damage to armour (`m_category & 2`) by **5**. The fragment is aimed at the engine and explodes on the hit point, so the internals around the engine take the full area damage; the plate it hits takes `/5` and, because the directly hit body is excluded from the area candidate list, it does **not** cast the armour shadow that would shield the parts behind it.

---

## 1. Where the minelets come from (`MDL_MISSILE_CLUSTER_SFW_01`, fuze type 2)

`Libraries/OL.seria` (`Stats` record):

| field | value |
|---|---|
| `m_category` | `16384` (`0x4000`, tactical missile) |
| `m_mdl_armor` | `1` |
| `m_missile_explosive` | `200` |
| **`m_missile_explosive_cluster`** | **`1000`** (Stats `+0x16c`, read by `Part_GetCluster 0x1400488a0`) |
| `m_launched_speed` / `m_launched_speed2` | `300` / `800` |
| `m_missile_agility` | `10` |
| `m_launched_range` | `20` |
| `m_missile_fuze_type` | **`2`** |
| `m_missile_radar_cone` | `0.1` |
| `m_launched_health` | `5` |

In the guided-missile block of `creatureLogic` (`0x140036024`), the fuze-type-2 branch is `0x140036cb2 CMP EAX,2` (`GetMissileFuzeType 0x1400488d0`, `Stats+0x180`). The burst gate at `0x140036cbb` is `0 < XMM12 < 1.5` (`0x1403527cc` = 1.5) or `DIL != 0` (lock lost). When it fires (`0x140036cd4..0x140036d41`):

1. `XMM0 = Part_GetCluster(missile)` = **1000**; store it into the missile's own `+0x2dc` (`0x140036cdc`).
2. `count = (int)(cluster / [0x140354850])` = `(int)(1000 / 75.0)` = **13** (`0x140354850` = `0x42960000` = 75.0; `CVTTSS2SI R9D` at `0x140036cf0`).
3. Call `Cluster_SpawnRocketBomblets 0x14001c890` at `0x140036d1a` with:
   - `R8D = 1` (spread pattern 1: inherit the parent velocity + random kick),
   - `R9D = 13` (count),
   - `XMM1 = [0x14035282c]` = **200.0** (the speed argument; Ghidra types the 2nd parameter `undefined8`, but the caller sets XMM1, same as the logic-130/132 call sites),
   - `[RSP+0x20] = [0x140354850]` = **75.0** (per-bomblet explosive),
   - `[RSP+0x28] = [0x14035281c]` = **15.0** (ttl multiplier).
4. The missile's own `+0x2dc` becomes `max(1000 / 20, 10) = 50` (`0x140352820` = 20.0, `0x140352818` = 10.0) and `Body_DieExplode` runs (`0x140036d41`).

So one cluster missile airburst = **13 minelets x 75 explosive = 975**, ttl `rand(0.5,1) * 15` = **7.5..15 s**.

## 2. The minelet body (`Cluster_SpawnRocketBomblets 0x14001c890`)

For each of `count` bodies: `New(0xa40)` + `Body::Body_Constructor`, `CreateShell(body, x, y, 0.3, 0.3, 1000.0, -1)` (0.3 x 0.3, density 1000, 4-vertex diamond), then (`0x14001ca..`, all values verified in the decompile):

| offset | field | value |
|---|---|---|
| `+0x508` | `bullet` | `1` |
| — | added to the world via `Level_m_world vtable +0x50` | |
| `+0xb0` | owner link | `ReassignLinkNode(&body->owner, parent + 0xb0)` (inherits the missile's owner) |
| `+0x2c0` | `ttl` | `rand(0.5,1) * param_6` |
| `+0xf0` / `+0xf4` | `desowningTime` / `desowningTimer` | same value |
| `+0x2c4` | `ttlDesolveTime` | `0.1` |
| `+0x2b8` | `collisions` | `2` |
| `+0x8d8` | `stage` | `0x29` |
| `+0x1f0` | `layer` | **`7`** |
| `+0x2c8` / `+0x2cc` | health / healthMax | `5.0` |
| `+0x2dc` | `explosivePower` | `param_5` (75 for the cluster missile) |
| `+0x1c0` | `meta` | **`|= 0x20005`** |
| `+0x3c4` | `logic` | **`190` (`0xbe`)** |
| `+0x3c8` | `logicActive` | `1` |
| `+0x38c` | `collisionSensor` | **`= mass`** (contact-armed at birth) |
| `+0x94c` | field | `1.0` |
| `+0x1dc` | `dragLinear` | `0.01` |
| `+0x204` | `side` | parent `+0x204` |

`meta 0x20005` means two minelets never collide with each other (`ShouldCollide` rule: both `flags & 0x20005 == 0x20005` -> none), so a cluster does not shred itself. `collisionSensor = mass` means the first contact with a ship part detonates it (`Projectile_DetonateOnImpulse 0x14001d1e0` requires `0 <= +0x38c < I`; a ~45-mass body at 200+ u/s gives I in the thousands).

## 3. Logic 190 state machine (`0x1400342a1`)

Dispatch: `creatureLogic` byte table `0x140045170[189]` -> jump table `0x14004512c` -> `0x1400342a1`. `R14B` is 0 (the pause byte `0x143a11909` skips the block when set).

```
1400342a1  CMP byte [0x143a11909], R14B ; JNZ default
1400342ae  EBX = [RSI+0x3cc]            ; state
           state == 0 -> 140034462
           state == 1 -> 14003407b
           state == 2 -> 1400342ce
```

### State 0 (`0x140034462`): arm by distance

```
LEA RCX,[RSI+0x130]          ; velocity Vec2
CALL 0x140018ea0             ; magnitude
MOVSS XMM1,[0x140352824]     ; 50.0
DIVSS XMM1,XMM0              ; 50 / |v|
MOVSS [RSI+0x3d0],XMM1       ; logicF1 = arming timer (s)
state = 1
```

So the fuse cannot run in the first **50 units** of flight (0.25 s at 200 u/s, 0.07 s for a 700 u/s shell).

### State 1 (`0x14003407b`): countdown

`+0x3d0` counts down by `dt` (`0x1403c126c`) at `0x14003fbf6`; when it goes negative the state becomes 2 (`0x14003408f`). No other field is written (in particular `+0x38c` is **not** set here, see the regular-munition case below).

### State 2 (`0x1400342ce`): the engine scan

Pseudocode (addresses in the table below):

```
best = 0; found = 0; dist = FLT_MAX (0x1403524e8)
for (i = 0; i < bodyCount (0x143a51150); i++) {
    if (found) break;                       // 0x140034300 JNZ 0x140034394
    b = bodyArray[i] (0x143a33c90);
    if (!b) continue;
    if (!b->IsActive()) continue;           // vtable +0x78
    if (b->layer (+0x1f0) == 0) continue;
    if (!checkShipPartFlagActive(b, 0x100)) continue;   // 0x140049470: GetStats(partIndex)->m_category & 0x100
    owner = b->owner (+0xb8); if (!owner) continue;
    if (Vec2_IsZero(owner + 0x1804)) continue;          // 0x1400188c0: skip when the force vector is ZERO
    d = Math_CreatureBodyDistance(self, b);              // 0x14020fb80, centre-to-centre
    if (d > 150.0 (0x140354870)) continue;
    dist = d; best = b; found = 1;
}
if (!found) return;                          // 0x14003438b JZ default: keep flying
```

The `TEST AL,AL / JNZ skip` at `0x140034350/0x140034352` after `Vec2_IsZero` skips when the vector **is** zero, so the accepted candidate is the one whose owner is thrusting. `+0x1804/+0x1808` is the creature's accumulated engine-force vector: `Engine_ApplyThrustForce` adds `Fx`/`Fy` only in the branch where it really applies force (`0x140029aeb` `ADDSS XMM0,[R15+0x1804]`, `0x140029af4` `MOVSS [R15+0x1804],XMM0`; the `+0x1808` pair follows), and `Creature_CalculateStats(...,false)` zeroes the qwords at `0x140080dec` (`+0x17f8`, covers `+0x17fc`) and `0x140080df3` (`+0x1800`, covers `+0x1804`) plus the dword at `0x140080dfa` (`+0x1808`). It is **per creature**, not per engine: any engine on a thrusting ship satisfies the test for any engine part of that ship. An engine that is idle, unpowered, covered, locked or pointing away leaves it at zero.

Notes:

- `checkShipPartFlagActive 0x140049470` = `GetStats(partIndex)->m_category & flags == flags`. `0x100` is the engine bit; only `MDL_ENGINE_01..06` (and the `_OLD` clones) carry it in `OL.seria`.
- The distance is centre-to-centre (`Math_CreatureBodyDistance` calls vtable `+0xe8` on both bodies and returns the planar distance + 1e-6), not surface distance.
- **First match in array order wins.** `R12B` is set on the first accepted body and the loop exits at the top of the next iteration (`0x140034300`), so the `FLT_MAX` / nearest-distance bookkeeping (`XMM6`, `0x140034364..0x140034371`) is effectively dead.
- No side/team test, no angle/cone test, no flare/aircraft test, no `+0x948` test (unlike logic 160). A minelet can therefore lock a friendly engine, or its own launcher's engine, if one is within 150 and thrusting.

### On a hit (`0x140034394`)

```
dir = worldPos(target) - worldPos(self)     ; 0x140048b60 x2, 0x140018930, 0x140018ce0
angle = -atan2-style direction             ; XORPS XMM0,[0x140352890] (-0.0 mask)
Projectile_ExplodeAndCluster(self, 0, 1,   ; 0x140032fb0 at 0x140034448
    explosive = [self+0x2dc],              ; XMM3
    armorPiercing = 0,                     ; XMM1 = 0
    ttl = 1.0,                             ; [RSP+0x28] = [0x1403524d8]
    angle, speed = 2000.0)                 ; [RSP+0x30], [RSP+0x38] = [0x1403548bc]
[self+0x2dc] = max([self+0x2dc] / 5, 10)   ; 0x14003427a, [0x140352810] = 5.0, [0x140352818] = 10.0
Body_DieExplode(self)                      ; vtable +0x200 at 0x140034290
state++                                    ; 0x140034296
```

The fragment is created by `Projectile_ExplodeAndCluster` with `CreateShell(body, x, y, 20.0, 20.0, 0.001, 3)` at `0x14003321c`, then `+0x1fc = 1` at `0x140033221` (blast centre = hit point, see section 5), `meta |= 0x405`, `armorPiercing = param_5` (0 here), `collisionSensor = mass`, `layer = 7`, health 5, `ttl = 1.0`, `dragLinear = 0.001`.

### No target

The scan returns without writing anything (`0x14003438b JZ 0x14004501f`), so the minelet keeps flying. At ttl 0, `Body_PreStepUpdate` (`0x14001d4a6..0x14001d50b`) sets `+0x2c0 = 0` and calls vtable `+0x48` (kill/remove) — **no blast**. A minelet that never finds a thrusting engine simply disappears.

## 4. Minelet vs a regular munition given logic 190

`Body_InitializeCannonShell 0x140052a80` (the `FireShell` shell initializer) does:

- `layer = 0xF`, `meta = 0xD`, ttl/desowning from `ammo->ttl` (1.0 when `penetrative_power != 0`), `explosivePower = ammo->explosive_power`, `armorPiercing = ammo->penetrative_power`, `explosiveTemperature = ammo->incendiary_power`, `dragLinear = ammo->ap_drag`, health from the `FireShell` case (1.0 for a plain shell);
- `logic = ammo->nProjectile_logic_id` at `0x140052b6d` (`MOV EAX,[RDI+0x150]`) -> `0x140052b73` (`MOV [RBX+0x3c4],EAX`). Setting the ammo's `+0x150` field to 190 is exactly what makes a regular round run logic 190.

It **does not write `collisionSensor +0x38c`**; the `Body` constructor leaves it at `-1` (`Body_InitDefaultFields 0x140049570`, `MOV [RDI+0x38c],0xbf800000`). Logic 190 does not write it either. Consequences:

- A regular logic-190 shell is **not contact-armed**: `Projectile_DetonateOnImpulse` is skipped (`0 <= +0x38c < I` fails), so it bounces/graces off parts instead of exploding; only the 50-unit-arm / engine-fuse / ttl paths apply.
- It keeps `layer 0xF` (collides with every part layer) and `meta 0xD` (50 % chance vs another shell), so it does not get the minelet's no-self-collision rule.
- Its fragment carries the ammo's full `explosive_power` (e.g. 20 for 130 mm HE, 180 for a 220 mm rocket, 500 for a 300 mm rocket), so the fuse's fragment blast scales with the ammo, not with 75.
- It has 1 HP, not 5, and the ammo's drag/ttl, not 0.01 / 7.5..15 s.

Otherwise the behaviour is identical: 50 units of travel to arm, then the engine scan, then one directed fragment + a `max(E/5,10)` death blast.

## 5. Why armour barely takes damage and internals die

The damage is done by the **fragment**, not by the minelet's own death blast.

### 5.1 The fragment's blast centre is the hit point

`Projectile_ExplodeAndCluster` sets `+0x1fc = 1` on the fragment (`0x140033221`). `Body_Explode 0x140029b60` tests `[R14+0x1fc]` / `[R14+0x3b0]` at `0x140029d77/0x140029da2`: for such a body the blast centre is the hit point found by stepping along the velocity against the hit body, not the fragment's 20-unit body centre. The hit body link is `+0x3a8` (resolved pointer at `+0x3b0`), set by `Physics_ProcessContactRecord` (`LEA RCX,[R12+0x3a8]` at `0x140285100`, `LEA RCX,[R15+0x3a8]` at `0x14028516b`).

### 5.2 Blast math

In `Body_Explode` (`E = +0x2dc`):

- `S = 2*sqrt(E)` (`0x140029c2b`), then `S *= 0.66` unless the exploding body's owner is the player ship (`0x1403546f8` = `0x3f28f5c3` = 0.66; the test is `Get_Profile` + `Profile_IsPlayerShip(profile, [body+0xb8])` at `0x140029c79..0x140029cb9`). `S` is stored at `[RBP+0xf8]`.
- `R = S * 0.5 = sqrt(E)` (`0x140029c3d`, `0x1403527a4` = 0.5), in `XMM13`.
- `k = clamp(S / 5, 0, 1)` (`0x140029c42..0x140029c6c`, `[RBP+0xf0]`) — the armour-shadow scale.
- Per victim: `Body_AreaDamageFromBlast 0x14002cdc0` computes `d_edge = dist(centre, victim) - victim->radius (+0x20c)`, returns if `d_edge >= R`, then `damage = floor(5 * scale * (1 - d_edge/R)^2)`.
- `scale` is `visibility * S` for a non-armour victim and `visibility * S * k` for an armour victim (candidate loop: `0x14002a97e` armour, `0x14002aa5f` plain). The directly hit body is handled before the loop (`0x14002a513` armour, `0x14002a7f6` plain).

### 5.3 The `/5` armour rule

`Body_AreaDamageFromBlast` (decompile):

```c
if ((stats->m_category >> 1 & 1) != 0 &&              // armour bit 0x2
    source != NULL &&
    (source->meta & 0x405) == 0x405 &&
    source->explosivePower <= 100.0 && source->explosivePower != 100.0)
    damage = floor(damage / 5);
```

The fragment is exactly this source: `meta |= 0x405` and `explosivePower = E` (75 for a cluster-missile minelet, so `< 100`). **Armour takes 1/5; everything else takes full damage.**

The same function calls the damage slot as `(victim, damage, p3 = 0, p4 = 1, p5 = 0, defer)` — `p3 = 0`, so `Body_ApplyDamage 0x1400519d0` **does not apply the `m_mdl_armor` threshold** (that gate needs `p3 != 0 && p5 == 0`). The 5.0 armour number is irrelevant to blasts; only the `/5`, the falloff and the part's HP matter.

### 5.4 The directly hit plate does not shield the internals

`Body_Explode` iterates the body array, skipping the exploding body (`R14`) and the directly hit body (`R15`, `CMP RBX,R15` at `0x14002a141`; for a frame child `CMP RDI,R15` at `0x14002a1d2`). The directly hit body gets its own area call and is **not** in the candidate list, so it never reaches the shadow update `Array_SubtractClampZero` (`0x14002a995`, only in the armour branch). Only armour parts cast shadows; non-armour parts take full damage and do not block each other. Therefore a fragment that hits an outer armour plate damages the plate for `/5` and still delivers the full area damage to the engine and internals behind it.

### 5.5 Numbers

For a cluster-missile minelet (`E = 75`, non-player source, non-player victim):

| quantity | value |
|---|---|
| `S = 2*sqrt(75) * 0.66` | `11.43` |
| `R = sqrt(75)` | `8.66` game units |
| damage at the hit point, non-armour | `floor(5 * 11.43) = 57` |
| damage at the hit point, armour (`/5`) | `floor(57 / 5) = 11` |
| minelet's own death blast (`E = max(75/5,10) = 15`) | `S = 5.11`, `R = 3.87`, `~25` at the centre (its `meta 0x20005` does **not** trigger the `/5`; but it is at the minelet's position, usually outside the hull) |

If the fragment's owner resolves to the player ship, the 0.66 becomes 1.0: `86` internals / `17` armour. If the victim is the player's own ship, `Body_ApplyDamage` applies its x0.6: `~34` / `~7`.

Part HP (`Libraries/parts.seria`; a Body with no `m_health` uses the constructor default 100):

| part | HP |
|---|---|
| `MDL_ARMOR1X1_01` | 100 (default) |
| `MDL_ARMOR2X1_01` | 200 |
| `MDL_FSS_02` | 10 |
| `MDL_AMMO` | 20 |
| `MDL_FUEL_01` | 30 (`MDL_FUEL_02` 400) |
| `MDL_FERMA1X1_01` / `MDL_FERMA2X1_01` | 25 / 40 |
| `MDL_GENERATOR_02` / `MDL_GENERATOR_01` | 40 / 80 |
| `MDL_QUARTERS_01` | 80 |
| `MDL_ENGINE_03` / `MDL_ENGINE_04` | 100 |
| `MDL_ENGINE_01` / `MDL_ENGINE_02` | 400 |

So 57 one-shots FSS, ammo, fuel, trusses, generators and quarters and takes a large bite out of engines; 11 is ~11 % of a 1x1 plate and ~5.5 % of a 2x1 plate. The fragment is aimed at the engine, so the blast is centred in the engine compartment and the outer plate is either the direct hit (11) or already outside the 8.66 radius.

### 5.6 Caveat: contact detonation

A real minelet is contact-armed (`collisionSensor = mass`), so one that physically hits the hull explodes with its **full 75** (`Projectile_DetonateOnImpulse` -> `Body_DieExplode`); its `meta 0x20005` fails the `0x405` test, so that blast is **not** divided by 5 against armour. The "little to armour, lots to internals" pattern is the proxy-fuse fragment path, which is the path that reaches inside the ship. A regular logic-190 shell cannot contact-detonate at all (section 4).

## 6. Corrections to earlier notes

- `weapons-index.md` section 5.6 said the logic-190 scan looks for the "nearest active body that has stats flag `0x100` and is not on the owner's side (`+0x1804` list test)". Wrong on both counts: `+0x1804/+0x1808` is the owner creature's **engine-force vector** (the thrust test), not a side list; and the loop takes the **first** qualifying body, not the nearest. Fixed in that section, with a link here.
- `cluster-bomblet-ttl.md` covered logic 190 as the rocket-burst bomblet (`Cluster_SpawnRocketBomblets`) but not the cluster-missile path (fuze type 2 -> `Part_GetCluster` -> 13 x 75). This note adds it.

## 7. Open

- The minelet logic is not run in game for this note; the damage numbers are arithmetic from the verified blast code, not a play log.
- A minelet has no side test, so it can lock a friendly or own-ship engine. Whether the fragment then damages the owner's own ship (the fragment inherits the owner link, and `ShouldCollide` own-ship rules block direct collisions, but the blast area code has no ownership test) was not tested.
- `Math_CreatureBodyDistance` is centre-to-centre; the 150 is not a surface distance.
- `m_missile_explosive_cluster` is 1.163-only (new Stats field; absent from 1.151), so the same missile data on 1.151 does not spawn minelets through this path.
