# Ammo-launched rockets ignore `penetrative_power` and `incendiary_power` (1.163)

Status: read 2026-12-11 in `Highfleet.exe.unpacked.exe` (1.163) [code].
Program had 5716 functions, `analyzing:false`.
Everything below is from raw instructions (disassembly / byte reads), not from decompiler variable names.
Answers the play report: *"rockets (FireShell cases 51-55) have special explosion logic: incendiary power seems to feed explosive power, and penetrative power does nothing."*

Short version: **the four rocket cases of `FireShell` build the shell by hand and copy only two ammo fields — `explosive_power` (+0x160) and the projectile logic id (+0x150).**
**`penetrative_power` (+0x164) and `incendiary_power` (+0x168) are never read there, so the shell keeps the Body defaults (AP = 0.0, incendiary = 100.0).**
Penetration is therefore impossible, and incendiary is inert as well.
The field that *does* work is `explosive_power`, which is why only that one changes the blast.

## 1. `FireShell` dispatch and the four rocket sites

`FireShell` 1.163 `0x1400300d0` (`0x1400300d0..0x140032dc0`, 2228 instructions) switches on `ammo->index` at **`+0x154`**.
`ammo` is kept in `R15` for the whole switch.

| case | ammo rows | explosive read | store to Body+0x2dc | logic-id store to Body+0x3c4 |
|---|---|---|---|---|
| `0x33` = 51 | `ITEM_NAR122` | `0x140030e7c` `MOV EAX,[R15+0x160]` | `0x140030e83` `MOV [RBX+0x2dc],EAX` | `0x140030e90` |
| `0x34` = 52 | `ITEM_AMMO_220MM`, `ITEM_AMMO_220MM_INC` | `0x1400313b0` | `0x1400313b7` `MOV [RSI+0x2dc],EAX` | `0x1400313c4` |
| `0x36` = 54 | `ITEM_AMMO_300MM`, `ITEM_AMMO_300MM_INC` | `0x1400319bc` | `0x1400319c3` `MOV [RBX+0x2dc],EAX` | `0x1400319d0` |
| `0x37` = 55 | `ITEM_NAR340` | `0x140031c32` | `0x140031c39` `MOV [RSI+0x2dc],EAX` | `0x140031c46` |

The logic-id stores match `ammo_extended`'s `rocket_tuning.rs` site list exactly.
That module records `body->logic = ammo->logic` at the same four addresses because the Ammo pointer is live there.

Search result that is the whole answer: **`search_instructions function=0x1400300d0 operand_pattern=0x2e8` → 0 matches in 2228 instructions, and `operand_pattern=0x2e0` → 0 matches.**
`FireShell` as a whole reads exactly three Ammo fields:

* `+0x154` `index` — the switch key (one read per case).
* `+0x160` `explosive_power` — the four reads above.
* `+0x150` `caliber` (the projectile logic id) — the same four cases.

No other `ammo->xxx` appears in the function (14 textual `ammo->` references in the decompile: the switch plus these four pairs).
In particular `speed` `+0x158`, `ap_drag` `+0x15c`, `ttl` `+0x16c`, `penetrative_power` `+0x164` and `incendiary_power` `+0x168` are **not read by any case**.
The rocket cases also never call `Body_InitializeCannonShell`.

`Body_InitializeCannonShell` (`0x140052a80`) is the only place that copies the damage fields off the Ammo record.
Its 7 `CALL` sites are `0x140030405`, `0x14003058c`, `0x1400306e4`, `0x140030822`, `0x140030941`, `0x140030a5b` and `0x140030ba7`, i.e. the plain-shell cases 5/10/15/20/25/30/40 (20 and 25 share one site) **and the harpoon case 90**, which also uses the cannon-shell initialiser.
None of them belongs to a rocket case.
The copy itself, verified byte for byte:

```
140052b49  MOV EAX,[RDI+0x160]      ; explosive_power
140052b4f  MOV [RBX+0x2dc],EAX      ; Body.explosivePower
140052b55  MOV EAX,[RDI+0x164]      ; penetrative_power
140052b5b  MOV [RBX+0x2e0],EAX      ; Body.armorPiercing
140052b61  MOV EAX,[RDI+0x168]      ; incendiary_power
140052b67  MOV [RBX+0x2e8],EAX      ; Body.explosiveTemperature
140052b6d  MOV EAX,[RDI+0x150]      ; caliber == projectile logic id
140052b73  MOV [RBX+0x3c4],EAX
```

## 2. What a rocket body actually carries (Body defaults)

`Body::Body_Constructor` `0x140015ed0` calls `Body_InitDefaultFields` `0x140049570` unconditionally (`0x1400166ef`).
There `XOR EBP,EBP` at `0x1400495a5` makes RBP 0, then:

```
1400497df  MOV qword [RDI+0x2dc],RBP   ; +0x2dc = 0.0 (explosivePower) AND +0x2e0 = 0.0 (armorPiercing)
1400497e6  MOV dword [RDI+0x2e4],1     ; explosiveType = 1
1400497f0  MOV dword [RDI+0x2e8],0x42C80000   ; incendiary = 100.0
```

`0x1400497df` is a **qword** store, so one instruction zeroes both `explosive_power` and `armor_piercing`.
`0x42C80000` is 100.0f (it is the same constant as `0x1403524e0`).

So an ammo-launched rocket always has:

| Body field | value | source |
|---|---|---|
| `+0x2dc` explosive | ammo `+0x160` | the four FireShell stores |
| `+0x2e0` armorPiercing / penetration | **0.0** | Body default only |
| `+0x2e4` explosiveType | **1** | Body default (canister cases 60/70 set 2 themselves) |
| `+0x2e8` explosiveTemperature / incendiary | **100.0** | Body default only |
| `+0x3c4` logic | ammo `+0x150` | the four stores, with `logicActive=1`, `logicF2=1.5` |
| `+0x2c8/+0x2cc` health | 10.0 | literal in each rocket case |
| `+0x2c0` ttl | 10.0 (51/55) or 30.0 (52/54) | literal; `ammo->ttl` is **not** read |

`ttl` note: the `10.0` / `30.0` stores are literals in each case, so `ammo_extended`'s `lifespan` (the native `+0x16c`) is dead for rockets too.
Same for `speed` `+0x158`: ammo_extended has a separate `rocket_speed.rs` for that exact reason ("They never read `ammo->speed`, unlike cannon shells").
Canister cases `0x3c`/`0x46` also never set AP/incendiary; they write `E=200.0` at `0x140031efb`, `E=0.0` at `0x140032631` and `explosiveType=2`.

## 3. Why penetration can never engage (three consumers of `Body+0x2e0`)

`Body_Explode` (`0x140029b60`) is the only routine that turns AP into effect.
It has exactly three `+0x2e0` reads, and all three are neutralised by 0.0:

1. **Entry gate** `0x140029bc5` / `0x140029bd9`:
   `E = [RCX+0x2dc]; if (E == 0 && [RCX+0x2e0] == 0) return 0;`
   (`0x140029bd9 MOVSS XMM0,[RCX+0x2e0]`, `0x140029be7 JZ 0x140029bf2` → `XOR AL,AL; JMP 0x14002baad`.)
   Consequence for rockets: with `E = 0` they cannot explode at all, because AP is 0 as well.
   The `explosiveType == 4` nuke branch (`0x140029bf9 CMP dword [RCX+0x2e4],4`, `0x140029c02 CALL 0x14002bb50`) never fires for rockets, which are type 1.
2. **Blast-radius floor** `0x14002a060..0x14002a079`:
   `R = sqrt(E)` normally (`S = 2*sqrt(E)` at `0x140029c14..0x140029c2b`, `R = S*0.5` at `0x140029c30`/`0x140029c3d` with the 0.5 constant `0x1403527a4`), but `0x14002a064 MOVSS XMM0,[R14+0x2e0]` … `0x14002a075..0x14002a079 MAXSS XMM6,[0x14035282c]` with `0x14035282c = 200.0f`.
   So **any AP shell gets R = max(R, 200)**.
   With AP = 0 a rocket keeps R = sqrt(E) (220 mm HE: 13.4 units).
3. **Penetration-chain strength** `0x14002a45e..0x14002a471`:
   `XMM11 = min([R14+0x2c0] + 0.5, 1.0) * [R14+0x2e0]` (the `MULSS XMM11,[R14+0x2e0]` at `0x14002a471`), i.e. `strength = min(ttlFactor + 0.5, 1) * AP`.
   The chain damages each part along the path by `strength * 4` and decrements `strength` by `part maxHP/20` and then by 10 (`fVar32 = fVar32 - 10.0` at the end of the chain loop, decompile lines 590-595 before `LAB_14002ab2f`).
   AP = 0 → strength 0 → no pierced parts, ever.

Two more gates confirm that "penetration alone" is not a thing for a rocket either:

* Contact detonation `Projectile_DetonateOnImpulse` `0x14001d1e0`: `0x14001d30e MOVSS XMM0,[RBX+0x2dc]`, `0x14001d31e JZ` skips, `0x14001d326 CALL [RAX+0x200]`.
  Only `explosive != 0` detonates on impact.
  (Harpoon logic `0x87` is a separate test, `CMP [RBX+0x3c4],0x87` at `0x14001d32c`.)
* Death explosion `Body_DieExplode` `0x140023ac0`: the same `E || AP` test at `0x1400240ac` / `0x1400240bc` before `CALL 0x140029b60` at `0x1400240d8`.

So `penetrative_power` on a rocket is dead data in the table.
ammo_extended writes it correctly to `Ammo+0x164`; the game simply never reads it for cases 51/52/54/55.

## 4. Incendiary is dead for rockets too (and cannot feed explosive power)

`Body+0x2e8` is read in exactly six places in `Body_Explode`, and none of them is the blast magnitude:

* `0x14002a4e4`, `0x14002a7c3`, `0x14002a94c`, `0x14002aa2d` — the 7th argument (`incendiary`) of the four `Body_AreaDamageFromBlast` calls (`0x14002a513`, `0x14002a7e8`, `0x14002a971`, `0x14002aa52`).
  In `Body_AreaDamageFromBlast` `0x14002cdc0` that argument is used **only** at the end: `[part+0x2f0] += falloffTermSquared * scale * incendiary * (0.5 if player)` (decompile lines 143-144), i.e. a fire dose.
  The damage line `d = floor(5 * scale * (1 - dist/R)^2)` does not contain it.
* `0x14002abf4..0x14002ac0b` — `if (100.0 < [R14+0x2e8]) particle_count /= 3.0;` (`COMISS XMM1,[0x1403524e0]` = 100.0, `SETA`, `DIVSS XMM6,XMM7`).
  Purely the airblast particle density; a rocket at the default 100.0 does not even trip `>`.
* `0x14002ac4d..0x14002ac56` — copied into the 0x24-byte visual record (`New(0x24)` at `0x14002ac39`) at `+0x14`, next to `+0x10 = S` and `+0xc = explosiveType`.

Nowhere in the program is `explosiveTemperature` added to, multiplied into, or compared against `explosivePower`.
The only writers of `+0x2dc` in explosion code are the ammo/part copies and `Body_DieExplode`'s `[RDI+0x2dc] = 20.0` for ammo-crate parts (`0x140024484`).
For rockets the ammo field never reaches the Body at all (see §1).
**So raising `incendiary_power` on a rocket cannot change its blast; the "incendiary feeds explosive" observation has to come from something else** (blast fire dose is already fixed at 100 for every rocket, and fuel/ammo cook-off looks like extra explosive power).
If incendiary were ever copied, the only effects would be a larger fire dose and the >100 particle divide.

Proof test in play, if wanted: set a rocket ammo to `explosive_power: 0` and `incendiary_power: 10000`.
The shell keeps AP = 0, so `Body_Explode`'s entry gate and both detonation gates drop every explosion; nothing happens at all, not even fire.
Then set `explosive_power: 180` and vary incendiary 100 ↔ 10000: identical blasts.

## 5. Contrast: ship-part projectiles do copy the part stats

The ship-part launch initialiser (the block at `0x140037301..0x140037334` that turns a part into a projectile: bullet flag `+0x1fc`, layer 7 at `+0x1f0`, collision sensor 1e6 at `+0x38c`) does exactly what the rocket ammo cases omit:

```
140037324  MOVSS [RSI+0x2dc],XMM0   ; Part_GetExplosive(this)    -> call 0x140048870 at 14003731f
140037334  MOVSS [RSI+0x2e0],XMM0   ; Part_GetArmorPiercing(this)-> call 0x140048840 at 14003732f
```

`Part_GetExplosive 0x140048870` is `GetStats(part+0x188)->m_missile_explosive` (Stats `+0x168`).
`Part_GetArmorPiercing 0x140048840` is `GetStats(part+0x188)->m_missile_ap` (Stats `+0x170`).
So a missile launched as a **part** (Zenith and friends) gets penetration from `OL.seria` `m_missile_ap`, while an **ammo-launched rocket body** is a stat-less Body (partIndex -1) and can only get what `FireShell` writes.
That asymmetry is the root of the play report.

## 6. If AP/incendiary on rockets is ever wanted

Minimum edit: write `ammo->penetrative_power` → `Body+0x2e0` and `ammo->incendiary_power` → `Body+0x2e8` right after each of the four `explosive_power` stores (`0x140030e83`, `0x1400313b7`, `0x1400319c3`, `0x140031c39`; `ammo` is in `R15` at all four).
Caveats, all verified above:

* **AP forces the blast radius to at least 200 game units** (`MAXSS` at `0x14002a079`), not just the pierce chain.
  A small pen value becomes a giant area blast.
* AP > 0 also arms the blast when `E == 0` (the entry gate is `E || AP`), but contact detonation still needs `E != 0` (`0x14001d30e`), so an `E = 0` rocket would only explode on ttl/death.
* Rocket `meta` is `|= 0x10015` (`0x140030dd2`, `0x140031306`, `0x140031912`, `0x140031b88`; the harpoon does the same at `0x140030bd5`), not the plain-shell `0xd` written by `Body_InitializeCannonShell` (`0x140052b38`).
  Code that keys on the plain-shell meta class (e.g. the armour `/5` test in `Body_AreaDamageFromBlast`) therefore does not apply to rockets.
* The plain-shell-only rule "`penetrative_power != 0` forces a 1 s lifetime" lives in `Body_InitializeCannonShell`, not in the rocket cases, so an AP rocket would keep its 10/30 s ttl.
* Blast fire dose is `falloff² * S * incendiary` (∝ √E), so raising `explosive_power` already increases ignition; incendiary only adds a separate multiplier.
