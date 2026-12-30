# Gathering (enemy) city "repair" = whole-ship refresh gated by `m_damageCounter` (1.163)

Status: code read 2026-12-31 in Ghidra 1.163 (`Highfleet.exe.unpacked.exe`); not yet play-checked here. All addresses 1.163 unless noted. Prompted by a third-party report claiming Gathering ship repair is ~7.7x slower than a Normal player with no repair bonuses, whole-ship at once, charged by launched aircraft, and 36.4 h per Longbow full strike / 60.8 h after a second strike.

## Verdict

Enemies are **slower**, but they do **not** use the player repair path. Enemy/Gathering "repair" at a city is a **safe-unload refresh**: the damaged ship is deleted and replaced with a fresh `Ship_CloneForFleet` of its design once a decaying damage counter reaches zero and a cooldown has elapsed. No gradual part healing, no repair queue.

Exact binary numbers for a default Longbow's 8 aircraft (2x `CRAFT_T7` price 2500 + 6x `CRAFT_LA29` price 2000 = **17000** price, total `repair_cost` = 96):

- enemy gate: `17000 / 0.14 = 121428.6 s = 33.73 h` (third party's 36.4 h is approximate);
- vs **Normal, no repair parts** player: total `repair_cost 96` -> `96 * 135 s = 3.6 h` -> **9.37x slower**;
- vs **Normal, with repair parts** player: 1.8 h -> **18.74x slower**;
- vs **Hard, no repair parts** player: 7.2 h -> **4.69x slower**;
- vs **Hard, with repair parts** player: 3.6 h -> **9.37x slower**.

The message's "regardless of difficulty" is true only for the enemy timer (no difficulty term). Player repair has a 2x/1x difficulty factor, so the relative slowdown halves on Hard. The multiplier also depends on each lost part's **price / repair_cost** ratio, because the enemy timer charges price while the player timer charges `repair_cost`.

## Enemy refresh path

Fields (Creature):
- `+0x15d0` `m_tele_price` float: sum of `GetValue(part)` over the ship's `parts`; `GetValue` `0x140048b80` returns `Stats.price` (0 if profile `endwar`, or category bit 0x40).
- `+0xc94` `m_damageCounter` float: property name at `0x1403550f0`, registered `0x14007767b`; init 0 at `0x140073118`.
- `+0xc80` `shipLoadTime` double: `< 0` = placeholder/unmaterialized; `Ship_CloneForFleet` sets it to `-1.0`, real materialization stamps `g_strategicHours`.
- `+0xa90` design-name string used by refresh; `+0xad4` `m_alignment` float/alignment stored as float (the `Ship_CloneForFleet` int arg is `CVTTSS2SI` of it).

Fields (Escadra):
- `+0x52c` `canBeUnloaded` byte: init 1 (`Escadra_InitBaseFields` `0x1400f7ae3`); cleared by `Escadra_DetachShips` `0x140201a23`, some `Scene_UpdateLevelScript` sites `0x1402b1ae0`/`0x1402b2072`/`0x1402b2559`, `Profile_InitTutorial` `0x140291626`.
- `+0x528` `resetUnloadTime` float: set to `g_strategicHours + 24.0` by `Escadra_ApplyBlastDamage` (`0x1400f0cc0`), `TryLaunchAiAircraftGroup` (`0x1400ef9f3`), `MapCraft_ReturnChildrenToParent` (`0x1402cbae9`), and `SCR_COMBAT_ReturnToMap` on enemy fleets (`0x1402ce42c..0x1402ce43c`, explicit `MOVSS [RBX+0x528]`).
- `+0x340` `inCity` Location link.

Accumulation:
- `Creature_CalculateStats` `0x14007fcf0`: loads old `m_tele_price` into XMM12 at `0x14007fd47`; after rebuilding totals, at `0x140080dbf..0x140080ddb` if `old_price > new_price`, `m_damageCounter += old_price - new_price` (float SSE at `+0xc94`).
- Consequence: only **removed/lost parts** add to the counter. Health damage to a still-present part does not change `m_tele_price` and does not add. Destroyed parts, detached aircraft and launched ordnance (removed from `parts` / fleet) do. Returning/re-attaching parts raises `m_tele_price` but does **not** refund `m_damageCounter`.

Decay:
- `UpdateStrategicFleet` `0x140111ff0` at `0x140112984..0x1401129cf`: for every ship child where `Node_IsEvacPod(creature)` `0x140074080` returns false, `m_damageCounter = max(0, m_damageCounter - dt * 0.14)`; constant `0x140360544` = 0.14.
- `dt` is the substep `deltaSeconds` passed to the fleet virtual method (`vtable+0x160`, pointer `0x14035e640` -> `0x140111ff0`) from `StrategicMap_Update` (`0x14022a06b`, etc.).
- No difficulty check on this decay.

Refresh:
- `UpdateStrategicFleet` at `0x1401126cf`: if Escadra `inCity (+0x340)` and global `[0x1403c13a0] == 0`, calls `Escadra_RefreshMemberPhotos` `0x140111e00` `0x1401126ec`.
- `Escadra_RefreshMemberPhotos` (name is misleading, it is the safe-unload refresh):
  - requires `canBeUnloaded (+0x52c) != 0`, `inCity (+0x340) != 0`, `resetUnloadTime (+0x528) <= g_strategicHours`, `0x140111e27..0x140111e55`.
  - loops ship children; for each where `Node_GetFirstChildOwner` gives a Creature with `shipLoadTime (+0xc80) >= 0` and `m_damageCounter (+0xc94) == 0.0` (`0x140111f03..0x140111f1a`):
    - kills the existing ship node via vtable+0x48;
    - calls `Ship_CloneForFleet(designName, (int)m_alignment)` `0x1401c2e80` -> fresh full design subtree (full health, all parts/equipment/aircraft/missiles present);
    - adds clone to the fleet via vtable+0x50; marks changed; after loop calls `Escadra_RecalculateAggregateStats` `0x14011b450`.
- `Ship_CloneForFleet` sets new clone's `shipLoadTime = -1.0` (`0x1401c30e5`); the next `Escadra_RebuildMembersFromTemplates` (`0x1400f9460`, condition `shipLoadTime < 0`) clones again from design and stamps `g_strategicHours` (`0x1400f970d`). Either way the result is a full fresh design.
- Because `resetUnloadTime` uses `g_strategicHours` and `g_strategicHours` advances `deltaSeconds / 2700.0` (`StrategicMap_Update` `0x14022a5cb..0x14022a5d7`, constant `0x1403605f8` = 2700.0), `+24.0` is **64800 real delta-seconds = 18 h at 1x**. That is a minimum floor after a battle/map-air action; it is equivalent in decay time to 9072 price units (`24*2700*0.14`).
- Only `canBeUnloaded` fleets refresh; player fleet has this flag cleared, so the same decay runs on player ships but does not refresh them. (Player path is the repair queue below.)

## Player repair path (for comparison)

- `Creature_GetEffectiveRepairBonus` `0x14006eeb0`: returns 0 unless `m_escadra.node (+0xa70)` and `escadra.inCity (+0x340)` are non-null; else `m_repair_bonus (+0xb60) * 10.0 * (hardmode ? 1 : 2)` (`Profile+0x165` hardmode). `m_repair_bonus` default/only observed write = 1.0 (`0x3f800000`; init `0x140072cdc`, resets `0x140113250`, `0x1400f943c`, etc.), so no other repair bonus exists in this formula.
- `Squadron_UpdateFuelAndAmmo` `0x14011ae30` (only caller `UpdateStrategicFleet` `0x14011272a`):
  - `lastRepairTime` is Escadra `+0x2b0` double. `dVar21 = g_strategicHours * 60.0` (double constant `0x404e000000000000` = 60.0).
  - only when fleet `inCity (+0x340) != 0` and elapsed `(dVar21 - lastRepairTime) > 1.0`: loops ships and their `listRepairQueue (+0x1558)`, calls `Body_RepairHealthStep(part, &work, &escadra->m_spare_parts (+0x478), bonus)` at `0x14011afc2`.
  - work rate per real delta-second = `60 / 2700 = 1/45` work units/s.
- `Body_RepairHealthStep` `0x14004e4c0`:
  - `DAT_1403c1284` = 10.0 (`0x41200000`), `DAT_1403c1288` = 2.0 (`0x40000000`), `0x14035483c` = 60.0.
  - `step = min(work, 10 * spare_parts)`. With RP: health rate has the extra `2.0` factor and consumes `step/10` RP. With RP = 0: fallback half rate (`Part_RepairRemainingFraction` `0x140047fc0`, `Part_RepairFullTimeFactor` `0x140048bf0`).
  - Full part repair work: `repair_cost * 60 / (2 * bonus)` with RP, `repair_cost * 60 / bonus` without RP; `bonus = 10 * (2 Normal / 1 Hard)`.
  - Real seconds per full part (repair_cost in stats):
    - Normal + RP: `67.5 * repair_cost` s;
    - Normal, 0 RP: `135 * repair_cost` s;
    - Hard + RP: `135 * repair_cost` s;
    - Hard, 0 RP: `270 * repair_cost` s.
- Queue population: `ListStride24_PushBack` `0x140060960` is the only writer of `repairType +0x888` besides load/copy; callers are `RepairStepNewBlock_Apply` `0x1402100f0` (creates a missing part from design at health 0.1 and pushes with id 1; used by player Shipworks auto-repair), `Body_RepairOrQueue` `0x140210450`, editor handlers. `Creature_RebuildRepairQueue` `0x140078930` rebuilds from parts with repairType != 0 on load. So player repair is gradual part healing of explicitly queued parts; Gathering ships never enter this queue.

## Exact formulas

Enemy city refresh gate:
```
T_enemy_seconds = sum(GetValue(part) of lost parts) / 0.14
                = sum_price / 0.14        # 1 price unit = 1/0.14 = 7.142857 s
T_enemy_hours   = sum_price / 504
effective gate  = max(T_enemy_seconds, resetUnloadTime_remaining)
```
Partial HP damage alone does not contribute to `sum_price`; it is restored by the refresh when the gate clears.

Player part repair (per part, Normal, 0 RP):
```
T_player_seconds = 135 * repair_cost   # half with repair parts, double on Hard
```

Ratio (enemy / Normal player 0 RP):
```
ratio = price / (0.14 * 135 * repair_cost) = price / (18.9 * repair_cost)
```
Normal with repair parts: `price / (9.45 * repair_cost)` (2x slower ratio). Hard 0 RP: `price / (37.8 * repair_cost)` (half ratio). Hard with parts: same as Normal 0 RP.

## Numbers for default Longbow

- `Longbow.seria` (`Objects/Designs/Longbow.seria`): 2x `CRAFT_T7` (price 2500, repair_cost 12) + 6x `CRAFT_LA29` (price 2000, repair_cost 12); `m_tele_price=46370`; aircraft total price 17000, total repair_cost 96.
- Single `CRAFT_LA29` lost: enemy 2000/0.14 = 14285.7 s = 3.97 h; Normal 0-RP player 1620 s = 27 min (ratio 8.82x); Normal with parts 13.5 min (17.64x); Hard 0 RP 54 min (4.41x).
- Single `CRAFT_T7` lost: enemy 2500/0.14 = 4.96 h; Normal 0-RP player 27 min (ratio 11.02x).
- 8-aircraft strike: enemy 33.73 h; Normal 0-RP player 3.6 h (9.37x); Normal with parts 1.8 h (18.74x); Hard 0-RP 7.2 h (4.69x).
- Two strikes, 12 h apart (2 h transit + 10 h turnaround), all 8 launched each time: counter after first launch 17000; decay in 12 h = 12*3600*0.14 = 6048; second launch +17000 -> 27952 -> 27952/0.14 = 199657 s = 55.46 h. Third-party's `36.4 - 2 - 10 + 36.4 = 60.8 h` is the same arithmetic with their approximate 36.4 h per strike; exact default design gives 55.46 h.
- If one aircraft fails to return on the second strike, there is no separate per-aircraft timer: both full-strike launches were already charged to the carrier's `m_damageCounter`; the carrier itself is gated ~55.5 h, and the fresh clone restores all 8 aircraft at once. A single `CRAFT_LA29` lost alone would be 3.97 h (plus any remaining 24-unit `resetUnloadTime` floor).

## Check against the third-party message

- "While docked at a city, Gathering ships always try to fully repair all losses, including equipment": **confirmed in effect** via whole-ship design refresh; not gradual part repair. Includes guns/sensors/missiles/aircraft because the whole design is re-cloned.
- "Regardless of difficulty, ~7.7x slower than a Normal difficulty player with no repair bonuses": **enemy timer has no difficulty term** (confirmed); **7.7x is approximate**; exact Longbow aircraft gap vs Normal 0-RP is ~9.4x (ratio depends on part price/repair_cost; ~18.7x with repair parts; ~4.7x vs Hard 0-RP).
- "Do not repair gradually; damage stays until required repair time met, then everything at once": **confirmed** (`m_damageCounter` decay + refresh when `m_damageCounter == 0` and `resetUnloadTime` elapsed; ship replaced by fresh clone).
- "Mounted ordnance such as missiles and aircraft counts as damage": **confirmed for lost/detached parts** via drop in `m_tele_price` (price of removed parts); staying-mounted partial HP damage does not add to the counter. Returning aircraft does not refund the counter.
- "Longbow ~36.4 h per full strike of 8 fighters": **close; exact default design = 33.73 h**; ~36.4 h can come from a different live loadout/part mix.
- "Aircraft turnaround 10 h": not checked here (separate field/timer, not re-read).
- "60.8 h after second strike / one aircraft fails to return takes over 60 h": **direction confirmed, number approximate**; exact default=55.46 h for two full launches 12 h apart, and the timer is **per carrier**, not per aircraft.

## Open / follow-up

- Which script/scene sets player fleet `canBeUnloaded=0` (verify the exact Scene_UpdateLevelScript branch to be sure no player fleet can hit the refresh path).
- Confirm whether any AI ship actually reaches `m_damageCounter == 0` while in a city without a `resetUnloadTime` floor; in practice battle end/map-air actions set the +24 floor, which equals 9072 price of decay. For losses below 9072 price (e.g. one or two aircraft), the 18 h real-time floor may dominate the measured wait.
- Live probe/test: log `Creature+0xc94`, `+0xc80`, `+0x528`, `Escadra+0x52c/+0x340`, and `m_tele_price` for an enemy fleet at a city; compare refresh moment against `max(counter/0.14, (resetUnloadTime - g_strategicHours)*2700)`.
- Not checked in 1.151.
