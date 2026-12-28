# Ship AA versus aircraft: 1.151 vs 1.163

Status: **read from both Ghidra programs on 2026-12-28 (code only, no in-game test)**. Tags: legend in `../../README.md`.
1.163 is the open program `Highfleet.exe.unpacked.exe`, 1.151 is `Highfleet.exe.unpacked.exe v1.51`, base `0x140000000`.

## Answer in one paragraph

1.163 widened the ship anti-aircraft envelope in several independent places and tightened the target filter.
The largest change is the **weapon-reach table**: every gun class got 1.6-2x more reach (37/57 mm 500 -> 800, 100/130 mm 800 -> 1500,
180 mm+ 1500 -> 3000, 220 mm rocket 1000 -> 6000), and the AI controller's aircraft range gate changed from **2 x reach** to
**max(2 x reach, 3000)** (strategic missiles: unlimited -> 3500). So a 37/57 mm ship opens fire on aircraft at 3000 instead of 1000
wherever the aircraft is the linked target. Target *pickup* caps both scenes (1500 in `Bombers.seria`, ship bounding radius + 500 in
`Combat.seria`), so in the silent-strike / air-raid scene the visible onset for 37/57 mm is 1000 (1.151) -> 1500 (1.163); in
`Combat.seria` both versions pick up at radius + 500. Working the other way, 1.163 adds a per-shell random "dud" gate (57 mm passes
vs aircraft only 48.8 %) and a per-interceptor dud ticket. The AA-interceptor launcher function gained per-target and per-second
limits, and the threat-list aircraft branch gained a not-parked filter and a different side test.

## 1. Weapon reach table raised (`AggregatePartStats` vs `Creature_AccumulatePartStats`) [code]

* 1.151 `AggregatePartStats` `0x14006db30` (switch on `weapon_caliber`, writes `Creature +0x177c` / `+0x1780`):
  37 mm (cal 5) = **500**, 57 mm (cal 10) = **500**, 100/130 mm (cal 15/20) = **800**, 180/203/305 mm (cal 25/30/40) = **1500**,
  cal 52 = 1000 (falls through default), default = 1000.
* 1.163 `Creature_AccumulatePartStats` `0x140071380` (writes `Creature +0x1838` / `+0x183c`):
  37 mm = **800**, 57 mm = **800**, 100/130 mm = **1500**, 180/203/305 mm = **3000**, 220 mm rocket (cal 52) = **6000**, default = 1000.
* Both: if the loaded ammo has `penetrative_power != 0` (AP), the group's reach is forced to **500**.
* Reach is the max over the ship's guns per fire group (`weaponType` 0 -> group 0, else group 1). It also feeds the AI stand-off
  (`0.35 x` reach) and the normal ship-target fire range (x2 under the zoom / out-of-bounds condition), so ship-vs-ship gun ranges rose
  with the same table.

## 2. Aircraft fire-range gate in the AI gun controller [code]

* 1.151 `CreatureTargetTrackingAndFire` `0x140076300` (Ghidra name; 1.163 twin `AiWeaponController` `0x14007a8d0`).
  Shape A ("aircraft/missile target and no ship target"): `+0xae0` target-body non-null (1.163 `+0xb10` link node `+0xb18`) and
  ship target `+0xac8` (1.163 `+0xb00`) == 0.
  Range gate per gun: strategic flag `0x8000000` -> **unlimited (`FLT_MAX`)**; tactical missile `0x4000` -> `0.75 x reach`;
  aircraft `0x400` -> **`reach + reach`**; creature flag (`damageCounter_` 1.151 / `specialFlag` 1.163) -> 700. Distance = root to body.
* 1.163 `AiWeaponController` `0x14007a8d0`: strategic -> **3500**; tactical missile -> `0.75 x reach`;
  aircraft -> **`max(2 x reach, 3000)`**; creature `+0x228` flag -> 700.

Combined opening range against an aircraft target:

| gun (calibre key) | 1.151 reach / aircraft gate | 1.163 reach / aircraft gate |
|---|---|---|
| 37 mm (5) | 500 / **1000** | 800 / **3000** |
| 57 mm (10) | 500 / **1000** | 800 / **3000** |
| 100/130 mm (15/20) | 800 / **1600** | 1500 / **3000** |
| 180/203/305 mm (25/30/40) | 1500 / **3000** | 3000 / **6000** |
| 220 mm rocket (52) | 1000 / **2000** | 6000 / **12000** |
| default | 1000 / **2000** | 1000 / **3000** |
| any with AP loaded | 500 / **1000** | 500 / **3000** |

Everything else in that aircraft branch is identical in both versions:

* aim = lead from `Math_SegmentCircleEntryPoint`-style solver (`rep_wrap_0_...sqrtf` 1.151) with target velocity x 0.5
  (`leadVelocityScale` 1.163 `+0xc08`, 1.151 `+0xba0`); every tick every gun gets `-aim + Random_Float(-0.3, +0.3)`
  (constants read from memory: 1.151 `0x140328530` = +0.3, `0x14032879c` = -0.3; 1.163 `0x1403546b0` / `0x140354920`).
* group 0 guns are only tested and fired when group 1 is empty (both).
* no latch, no magazine test, no aim-tolerance test; `Gun_TryFire` / `FireGuns` every tick the gate passes.
* friendly-fire segment test with radius factor 2.0 (group 0) / 3.0 (group 1).
* The 1.163-only `0.025 rad` aim tolerance and 30-unit close-range cutoff exist only in the ship-target shape, not vs aircraft.

## 3. Target pickup caps (identical code, different scene flags) [code]

Both selection functions are **instruction-identical** (162 instructions each):
1.151 `AI_SelectBestTargetFromQueue` `0x140068980` and 1.163 `Creature_SelectJointFacingDirection` `0x14006c100`.

* One global chooses the mode: 1.151 `SCRIPTED_SCENARIO` `0x147eed9b5`, 1.163 `BOOL_147fc6fdb` `0x147fc6fdb`.
  Set to 1 only in `SCR_BOMBERS` setup (1.151 `0x1402a34b6` in `0x1402a3440`; 1.163 `0x1402ca326` in `0x1402ca2b0`);
  cleared in `MapCraft_ReturnChildrenToParent` and `Level_ResetGlobalState` / `Level_ResetBattleState`. Not set by `SCR_COMBAT`.
* Flag = 1 (Bombers scene): among all entries with **distance <= 1500**, pick the smallest `count*10000 + distance`
  (`count` = this ship's own missiles already tracking that body). The target link is therefore only set inside 1500.
* Flag = 0 (Combat scene): walk entries in order; skip an entry unless **distance <= ship bounding radius + 500** (kind 0 strategic is
  exempt) or the body is heading at the ship (angle test < 90 deg); kind 1 (aircraft) is returned immediately if its `flag_18` byte is
  set (plane targets this ship), otherwise kept as fallback.

Consequence for the aircraft opening range:

* `Bombers.seria` (`flag = 1`): effective onset = min(gate, 1500) -> 37/57 mm **1000 (1.151) vs 1500 (1.163)**; 100 mm and up 1500 in both.
  The 1.163 3000 floor never shows its full effect there because pickup stops at 1500.
* `Combat.seria` (`flag = 0`): pickup at bounding radius + 500 in both. For 37/57 mm that is <= 1000 on small/medium hulls (same onset);
  on a hull with bounding radius > 500 (pickup > 1000) 1.151 still waits for 1000 while 1.163 fires at pickup.
* Any body that is already linked (e.g. kind 0 strategic missile, exempt from the radius cut) uses the full gate.

## 4. Threat-list aircraft branch differences [code]

1.151 `PopulateEngagementQueue` `0x1400601a0` vs 1.163 `AiShip_BuildThreatList` `0x1400625a0`. Pass 1 (SCR_MISSILE strategic list) and
pass 2 (other-side creatures' target lists) are the same. Pass 3 (aircraft, `logic == 500`):

| test | 1.151 | 1.163 |
|---|---|---|
| side | `(float)(int)aircraftLogic+0xc8 * ship.m_alignment < 0.0` (strict opposite sign; side 0 never a target) | `!SideIdsSameOrParent((int)(float)aircraftLogic->side, (int)ship->m_alignment)` (`0x140220120`: both non-zero and `a==b` or one `/100` equals the other; neutral 0 counts as hostile) |
| state | no filter | `Aircraft_IsStateNotParked` `0x14000b360`: state `+0x190` not 6 or 7 |
| entry fields | type 1, distance, body, `flag_18 = 1` | same |

So 1.163 can only **acquire more** aircraft than 1.151 (neutral-side planes and planes in any state except 6/7), not fewer.

## 5. Anti-air interceptor (Sprint-class) launchers [code]

* 1.151 `AuthorizeAndBind` `0x14002ef50` (called from `TacticalAI_MasterUpdate` `0x140060b50`):
  launcher cooldown `+0x834` == 0, owner non-null, in-flight count check vs owner `+0x16f8`, then counts existing missiles (owner list)
  whose target link `+0x488` equals this body and refuses only when **> 1** already target it (so up to 2 per target, any target type).
  Sets target link `+0x480`, owner link `+0x498`, byte `+0x3b8 = 1`, pushes the link into the owner's active-missile list.
  **No** per-second rule, **no** per-target type caps, **no** launcher random ticket, **no** ship AA cooldown.
* 1.163 `AirDefense_LaunchInterceptor` `0x14002e3a0`:
  launcher cooldown `+0x848` == 0, owner and target non-null; AI-side owners (`side <= 0` and `!= 0`): at most **1 launch per second per
  target** (`target+0x8b0` last time, `g_gameClockSec`), in-flight count vs owner `+0x17b0`; per-target in-flight caps **10** (default),
  **2** (flag `0x4000` tactical missile), **1** (flag `0x400` aircraft) minus those already tracking the target (`+0x498`).
  Then sets links `+0x490` / `+0x4a8`, byte `+0x3c8 = 1`, **launcher `+0x3c0` = `Math_MaxOfRandomSamples(8)` (6 when `Profile+0x164`)**,
  pushes the link and stamps `target+0x8b0`.
* Ship tick: 1.151 `TacticalAI_MasterUpdate` `0x140060b50` branch B caps launches per ship at **3 strategic / 1 aircraft** (counter
  `+0xc30`); 1.163 `AiShipTick` `0x140062f90` same caps on `aaLaunchCount` `+0xc98`, plus sets `antiAirMissileCooldown` `+0xd64 = 0.5`
  after a launch and skips the AA branch while `+0xd64 != 0` (the condition is folded into the outer `if`, so during the cooldown the
  carrier-launch branch runs instead). 1.151 has no 0.5 s AA cooldown.
* The `+0x3c0` value is the per-interceptor collision dud roll (see the AA shell collision roll note): in 1.163 an interceptor only
  collides with an aircraft when roll >= 0.8 -> 1 - 0.8^8 = **83.2 %** pass.

## 6. Shell collision dud roll vs aircraft (already measured, restated) [code]

From `b2CFilter_ShouldCollide` 1.163 `0x1402858c0` vs 1.151 `EvaluateHostilityPair` `0x140263300`
(details in the separate AA-shell-collision-roll note, branch `findings/aa-shell-collision-roll-1163`):

| shell vs aircraft | 1.151 | 1.163 |
|---|---|---|
| 37 mm (n=5) | 100 % | 1 - 0.8^5 = **67.2 %** |
| 57 mm (n=3) | 100 % | 1 - 0.8^3 = **48.8 %** (ai easy n=2: 36.0 %) |
| 100..305 mm | 100 % | 100 % (roll default -1.0) |
| AA interceptor (n=8) | 100 % | **83.2 %** |
| K-13 (n=4) | 100 % | 59.0 % (vs aircraft/AAM rules) |

1.151's `+0x3b0` roll only gates strategic missiles (57 mm p = 0.8, others 0.5); every 1.151 shell can hit aircraft.

## 7. Bombers-scene setup details that changed [code]

* Initial gun reload timers for the spawned defenders: 1.151 `rep_140070690` `0x140070690` is called from the `SCR_BOMBERS` setup
  `0x1402a3440` with `Random_Float(0.5, 1.0)` (or `(0.8, 1.5)`) x `load_time`; 1.163 `Creature_ResetWeaponReloadTimers` `0x140074220`
  is called from `SCR_BOMBERS` `0x1402ca2b0` with `(0.0, 1.0)` (or `(1.5, 3.0)`) x `load_time`. The branch conditions also differ:
  1.151 checks `escadra == 0 || *(float*)(escadra+0x188) == 0.0`; 1.163 checks `escadra == 0 || node[1] <= 0 || node[1].field6_0x68 != 0`
  (same escadra link fields, one extra clause). For player-side ships (`side > 0`): 1.151 uses `Random_Float(0, 0.3) x load_time`,
  1.163 uses `(0, 0)` (zero delay).
* `Reserve_SpawnShipsOnGround` (1.151 `0x1402a8fc0`, 1.163 `0x1402d2d00`) is otherwise the same: plane-strike defenders are spawned as
  ground objects at `-1400..1400` x with `400` spacing, `Creature_SpawnFromTemplate(template, &pos, 0, 0)` (the `800.0` in the 1.151
  decompile is a decompiler artifact; the assembly is `XOR R8D,R8D / XOR R9D,R9D` in both).
  The "spawn airborne (engine spool 1, `ShipLink_SnapAllBodies`) vs landed (command 19A = 3, gear deployed)" boolean:
  1.151 = false only when `*(float*)(escadra+0x168) == 0.0 && *(float*)(escadra+0x188) != 0.0`, else true;
  1.163 = `*(float*)(escadra+0x168) != 0.0` (the `+0x188` clause was dropped).
* Plane spawn in `SCR_BOMBERS` is identical in both: distance from the target `3000.0 + i * 2500.0`, random `-100..+100`, random
  angle `0.1745..0.6981 rad`, 50 % sign flip; 3 planes per formation.

## 8. What matches the in-game report

Report: a ship fleet struck by planes stays silent much longer in 1.151 than in 1.163.
Code match, in order of likely effect:

1. The reach table + `max(2R, 3000)` aircraft gate (sections 1-2): 1.163 AA guns have 1.6-2x the reach and fire at the 1500 pickup
   instead of at 1000 (37/57 mm in the Bombers scene), and at up to 3000 where the target stays linked.
2. 1.163 target filter is wider (neutral-side aircraft, not-parked clause removed -> more candidates; section 4).
3. Against that, 1.163 37/57 mm shells and interceptors are duds vs aircraft for 32.8 % / 51.2 % / 16.8 % of shots (section 6).

Not yet verified in play: which of 1-3 dominates the observed difference. A one-session probe that settles it: in the Bombers
scene, for every defender ship log the tick `+0xb18`/`+0xae0` becomes non-null (with distance, target flags, `reach0/reach1`) and the
first `FireGuns` tick per gun; run the same DLL on 1.151 and 1.163.

## Open / not checked

* Whether the `Bombers.seria` AI defenders really sit at flag = 1 for the whole battle (only the writer sites were checked).
* 1.151 `AuthorizeAndBind`'s owner-side field at `+0x16f8` vs 1.163 `+0x17b0` (role inferred from the code shape, not paired).
* Aircraft-side functions (`AircraftLogic_Mode3_Bomber`, `Mode6_Default`, `UpdateAttackRun`, `State3/6_SelectTarget`) were only
  checked by callee-set similarity (`matched.tsv`: `prop0 callee` matches); no instruction-level diff of the attack-run parameters.
