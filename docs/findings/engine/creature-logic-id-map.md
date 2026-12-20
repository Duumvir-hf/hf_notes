# `creatureLogic` (0x140033b90) dispatch: logic id (+0x3c4) to code block (v1.163), ghidra-miner, 2026-10-21

Tag **[V]** (jump and byte tables read from the image). `creatureLogic` is vtable `+0x1e8` of a body; `Part_UpdateDispatch` `0x140054b20` calls it every tick after `Part_Tick` when `+0x3c8` (m_logic_active) is non-zero. Dispatch: `id = [body+0x3c4]`; `id > 400` jumps to `0x140038d27`; `id == 400` to `0x140038767`; otherwise `idx = byte[0x140045170 + (id - 1)]` (ids 1..210, others fall to idx 16) and the target is `0x140000000 + dword[0x14004512c + 4 * idx]`.

| logic id | block | what it does |
|---|---|---|
| 1, 3, 4 | `0x140036024` | missile / rocket logic (ejection `0x140035e3b..`, fuze block `0x140036780`, see flares-and-missiles.md) |
| 2 | `0x14003798d` | not read |
| 10 | `0x140037fb7` | not read |
| 100 | `0x140033d47` | **plain cannon shell**: arming (`+0x3d0 = 20/|v|`, then `+0x38c = 25 * mass`), no spin, align to velocity; see shell-detonation-paths.md |
| 110 | `0x140033ce8` | timed fuse: state 0 `+0x3d0 = +0x3d4`; state 1 `Body_DieExplode` when the timer is spent |
| 120 | `0x140033c5a` | delayed warhead: state 0 `+0x3d0 = +0x3d4`-style delay, then `+0x38c = 10000.0`, `+0x2dc = +0x3d8`, logic id := 0 |
| 130 | `0x1400348be` | **rocket** (ammo 51/52/55): thrust 500*mass for 1.5 s; the cluster burst at the end of the burn is gated on `m_logic_i1 == 2` (never set by vanilla); weapons-index.md s5.2 |
| 132 | `0x140034b78` | **300 mm rocket** (ammo 54): heading lag to launcher angle, closest-approach fuze, 5..50 bomblets; the `m_logic_i1 == 2` airburst arm is data-gated; weapons-index.md s5.3 |
| 135 | `0x140035553` | missile arming: state 0 `+0x3d0 = 0.05`, state 1 when spent `+0x38c = 25 * mass` |
| 137 | `0x1400355c5` | set by `FireShell` on the firing part for the harpoon (ammo 90); not read |
| 140 | `0x14003447b` | **laser-guided shell** (`_LG`): steers to owner's aim line, 0.4 rad/tick cap; weapons-index.md s5.4 |
| 150 | `0x140033e0b` | not read |
| 160 | `0x14003409f` | **proximity shell** (`_PROXY`): 150 range, 36 deg cone, 5..15 fragments; weapons-index.md s5.5 |
| 190 | `0x1400342a1` | **rocket-burst bomblet** (made by `Cluster_SpawnRocketBomblets`); weapons-index.md s5.6 |
| 200 | `0x140035652` | **Hull stabiliser** (`MDL_ENGINE_01`–`05`). Uses `Stats.m_mdl_at` to scale and cap torque; see [engine logic](../physics/hull-stabiliser-engine-logic.md). |
| 210 | `0x1400357d6` | **Escape pod** (`MDL_EVAC`). Attitude/velocity controller; leaving the level bounds triggers teardown. |
| 400 | `0x140038767` | **Landing legs** (`MDL_LEG_01`–`04`). Direct branch at `0x140033c28`; the motor block is gated by the landing/arcade flags. |
| 500 | `0x140038ea4` (via the `500..701` table) | **plane part** (hangar aircraft); its launch state writes `m_logic_i1` |
| 550 | `0x140038d8d` (via the `500..701` table) | **debris fragment** from `Body_DieExplode`; weapons-index.md s5.7 |
| 600 / 610 / 620 / 701 | `0x140039ffc` / `0x14003a92f` / `0x14003aa4b` / `0x14003ab6f` | blocks exist in the `500..701` table dispatch, but no vanilla part carries these ids; not read |
| 700 | `0x14003aaae` (via the `500..701` table) | **sensor part logic**: all 11 vanilla radar/FCR/IRST/SPO/LRRADIO parts use it; gates on `+0x818` (power) and `+0x80c` (enabled), then walks the `+0x8c0` vector |
| 800 | `0x14003ae2b` | self-firing gun: calls `FireGun` `0x140032e60` at `0x14003ae82`, `m_logic_i1` is a six-shot budget |
| all other ids | `0x14004501f` | nothing; ids above 400 have their own chains (702, 750/800/820/1000, 3000/3100/3200, 3300, 3400-3700, >3700, 4100, 4300/5100/10110), mapped in [body-logic-slots.md](body-logic-slots.md) |

## Engine, escape pod and landing-leg cases

`Libraries/parts.seria` supplies the `m_logic` assignments in the table. `Libraries/OL.seria` supplies the separate `m_mdl_at` stat.

* **200:** `GetMdlAt` (`0x140048720`) reads `Stats+0x100`. The case can call `Body_AddTorque` once per engine logic tick, subject to its guards. The angle term is enabled only when both thrust banks are active and the angle gain is nonzero.
* **210:** `Body_IsInsideLevelBounds` (`0x14021ccb0`) is followed by a conditional call to `Creature_OnDestroyed` (`0x140210620`) when outside. Control then falls through to the same controller block as the in-bounds path.
* **400:** when any of `0x147fc6fd4`, `0x147fc6fb7` or `0x147fc6f82` is set and the other guards pass, the case scans the part's joint list at `part+0x230`. It uses the attached joints' angle limits and drives their motors through `Joint_SetMotor` (`0x1401949d0`). The flag checks gate this motor block; the case has a shared tail at `0x140038b71`.
* Earlier 1.151 analysis (2026-11-25) reports case addresses `0x1400342d9`, `0x14003447a` and `0x1400372a6`, respectively.
