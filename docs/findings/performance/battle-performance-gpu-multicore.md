# Battle-frame performance: hot paths, GPU candidates, multicore verdict (1.163)

LLM-only working document for future chats. Scope: Steam 1.163 (`Highfleet.exe.unpacked.exe`, base `0x140000000`), ship battles (combat `IS_IN_ARCADE_BATTLE` / campaign battle). Tags: `[code]` read in Ghidra 2026-12-25 (this session, unless a note says otherwise), `[notes]` repo note/measurement, `[measured]` numbers from a linked capture, `[guess]` inference, `[proposal]` plan. Do not treat a measurement from a modded/Wine capture as a vanilla Windows baseline; always re-measure the current install.

## 0. TL;DR verdicts for future chats

- **GPU offload of gameplay maths: REJECT as a general strategy.** Box2D, `creatureLogic`/`Part_Tick`, AI, stats, contact/damage handlers, scans, thermal pass and HUD marker logic all fail the GPU-suitability test in this engine: pointer-heavy AoS objects with vtables, heap allocations/list mutation, global RNG/state, CPU callbacks in the middle of loops, and results consumed immediately by CPU logic (GPU->CPU readback + sync latency exceeds the work). See §4.
- **One GPU candidate is worth keeping on the table: the visual-only FX particle/trail pipeline** (`FX_UpdateAndRenderParticles 0x140125000`, `FX_SimulateParticles 0x140120470`, `FX_RenderParticles 0x14011f690`, `FX_AdvanceSpriteFrame 0x140127090`; plus `Trail_UpdateGeometry 0x140126560`). It is high-count, per-particle independent, mostly visual-only, and a Linux/Wine perf capture attributed ~11.7% of samples to FX update/render/animation/wrapper [notes]. It is still a substantial D3D11 compute/instancing rewrite with visual-fidelity risk; only start it after a fresh Windows profile confirms FX is a large share. §4.3/§4.4 has the sketch.
- **Conditional GPU candidate: `Hud_DrawIncomingShellWarnings 0x140245180`** — two ray fans of ~12,566 + ~6,283 rays per frame against all live bodies; ideal GPU compute workload *if* global `DAT_147fc6fe0` is ever 1 in play. Exact-address xref search shows only one write, `Level_ResetGlobalState 0x1402cbf71` storing 0, so it is probably dead in vanilla; verify first. A CPU spatial-index path already exists in `highfleet-allies/perf/src/hud_query.rs` (needs in-play validation/benchmark). §4.3.
- **Multicore offload: REJECT for now.** The simulation, GUI and frame loop are single-threaded with no locks; the game creates no threads (only OpenMP `vcomp140` during startup texture precache); the D3D11 immediate context is used on the main thread; fixed 50 Hz sim with 20 ms sleep budget; shared global lists, allocator and RNG. Measured healthy task times are already small (AI ~0.56 ms, physics ~1.1 ms, video ~6.6 ms in the 2026-11-10 capture) and the frame is near the 20 ms budget, so coarse threading buys little and risks slow-motion/corruption. §5.
- **Where the wins actually are:** targeted CPU replacements — kill repeated link bookkeeping, remove mod-side per-field guard storms, add spatial indices/caches to O(N) per-frame scans, stop recomputing stats/panels every frame. §6.
- **First action in any new chat: MEASURE, do not code blind.** Run the existing `hf_perf` profiling build (source `highfleet-allies/perf`, v0.6.2) on the *current* install and read `pre/physics/input/ai/game/sound/video_us`, workload counts and FX counts. §6 step 0.

## 1. Frame model and hard constraints

### 1.1 The seven per-frame tasks

`MainLoop_RunFrame`/`!FrameFunc` `0x1401a8970` calls these unconditionally, in this order [code][notes]:

| # | Task | Address | Body bytes | Notes |
|---|---|---|---|---|
| 1 | `SomethingPreTask` | `0x140286e40` | 1324 | `BreakUpFrame`, `CollectDeadNodes`, `Creature_RecalcStatsPass` (rebuilds body array, HUD markers, stats) |
| 2 | `PhysicTask_RunFrame` | `0x140286380` | 1417 | per-body `Body_PreStepUpdate` -> save old state -> `b2World_Step(...,10,10)` -> per-body `Body_SyncFromB2` -> contact records -> joint motor stop -> deferred damage queue |
| 3 | `SomethingInputTask` | `0x14018dbf0` | 2684 | event drain, mouse/stick aim, `Player_SendThrustCommands` |
| 4 | `AI_FrameTask` | `0x140011180` | 317 | walks AI list, vtable`+0x78` gate, `AiShip_RunDriver 0x1400739c0`; then `AircraftFormation_Update 0x140009250` |
| 5 | `SomethingGameTask` | `0x140127590` | 636 | `World_ThermalPass` -> `Scene_UpdateLevelScript` (unless editor) -> `UpdateShipsAndMapFrame` -> `Sound_PlayNextQueued` -> `AaDefenseList_PruneInactive` -> ship-list/missile-list upkeep |
| 6 | `SoundTask_Update` | `0x1402dd890` | 104 | `Sound_UpdateActiveChannels` |
| 7 | `VideoTask`/`SomethingVideoTask` | `0x140316e20` | 5245 | setup, `Trail_UpdateAll`, `Map_ResolveOverlappingMarkers`, `updateGlobalFloats_1`, `VideoTask_Dispatch 0x140300c20` -> `VideoTask_RenderBattleScene 0x1403050a0` (19,645 bytes) |

Task order matters: physics integrates with current-frame forces on next step; input/AI add forces after physics; `World_ThermalPass`/`Creature_Update` run after them; rendering runs last. Do not reorder anything.

### 1.2 Timing and the 20 ms budget

- Fixed simulation step: `time_related_global_` at `0x1403c126c` = `(1.0 / coreFrameRateFlt_) * coreTimeWrap_`, defaults `1/50 * 1` = **0.02 s per frame, exactly one physics step, no accumulator**. `coreFrameRateFlt_` `0x1403c0de4` = 50.0f; `g_simDeltaTime`/freeze byte `0x143a11909` forces it to 0. Wall dt at `0x1403c1268`; `creatureLogic` reads the wall dt in 120+ places. A long frame makes the next wall dt large; the sim step stays 0.02, so the game effectively slow-motions rather than catching up. [notes: `ref/hot-reload-ds4-reports/ds4-threads.md` §2.4]
- Frame idle sleep: with `CORE_USE_SLEEP` (`0x1403c0df0` = 1) the game calls `Sleep(trunc((20 ms - work_so_far)))` at `0x1401a9030`. Below ~20 ms work, wall rate is 50 Hz; above it, no sleep. [notes same]
- Main loop is **single-threaded** for game state: only `vcomp140` OpenMP workers during `Precache` at startup; BASS and the D3D driver own their own threads; no `CreateThread`/`_beginthreadex` imports in the exe. No game-level mutex protects frame state. [notes `ds4-threads.md` §3]
- `D3D11CreateDeviceAndSwapChain` thunk `0x140333f93`; create flags were not decoded; assume the immediate context must stay on the main thread. [notes `ds4-threads.md` §8.7]
- The game's own per-task profilers exist: `Profiler_InitClock` / `Profiler_RecordFrameTime` are called in every task. `hf_perf` reads the ring nodes (see §2).

### 1.3 What the GPU already does

- D3D11 device/context are reachable: HGE object (`DAT_143a119e0`) -> HGE_Impl `+0x18` = `ID3D11Device`, `+0x20` = `ID3D11DeviceContext`, `+0x28` = swap chain [notes: `ghidra-sweep-2026-10-29-b8-agent8.md`]. `GetClientCursorPos` etc. unrelated.
- The shader layer is at `0x140080000..0x14009ffff` with **29 concrete Effect shader classes** (Background, Bloom, Blur, Clouds, Color, Default, Deferring x7, Depth, Dithering, Glitch, Lighting, LightingMap, MapPostProcessing, Outline, Post, Prebloom, PrebloomAndOutline(LOD), RadialBlur, RainDrops, ShadowMapping, Shockwave, ...) and `ComputeShader`/`CSGlitch` [notes: `structures.md` D3D11 section].
- **Compute shaders already run**: `ComputeShader_Compile 0x140081910` uses `D3DCompileFromFile(..., "cs_5_0", ...)`; `ComputeShader_Dispatch 0x140081880`; `ComputeShader_GatherParamsAndDispatch 0x140094180` dispatches the glitch compute shader 3x1; `VideoTask_RenderBattleScene` calls it via `ComputeShader_GatherParamsAndDispatch` [code][notes]. So SM5 compute is technically available for a mod that gets the device/context; the blocker is not hardware/API, it is data layout and integration.
- Rendering is mostly 2D quad submission through HGE-style sprite/font helpers into the game's own batchers; CPU does scene traversal and builds per-quad data. GPU post-processing/lighting/bloom exists. This matches the user's "CPU-heavy, GPU-light" observation.

### 1.4 Built-in profiler node map (for hf_perf / custom probes)

`hf_perf` `profile_memory.rs` validated this order [notes]:

| CSV field | Profiler ring global |
|---|---|
| `frame_native_us` | `0x147fc6a88` |
| `pre_us` | `0x143a33c88` |
| `physics_us` | `0x143a33c20` |
| `input_us` | `0x1439e92b0` |
| `ai_us` | `0x1403c63c0` |
| `game_us` | `0x1439e6028` |
| `sound_us` | `0x147fc7658` |
| `video_us` | `0x147fc76b8` |

Workload counters read by `hf_perf`: body count `0x143a51150` (`somethingBodyArray_ 0x143a33c90`, cap 15000); Box2D world `0x143a119f0` with contacts `+0x19300`, physics bodies `+0x19330`, joints `+0x19334`; AI vector `0x143faa608..610` (stride `0x18`); 20-entry work-time ring `0x143a1c450/458` [notes].

## 2. Existing measurement evidence (use with caveats)

- **Tool**: `highfleet-allies/perf` is `hf_perf` v0.6.2: frame/task profiler + CSV asynchronously written on a worker thread (`hf-perf-csv`). Config in `perf/config/hf_perf.json` (`enabled` master for legacy optimizations; `profiling` and `profile_output_dir` work with `enabled:false`; `ai_spans` optional). Docs referenced by its README (`docs/frame-profiling.md`, `docs/kaz-fast-scan.md`, `docs/hud-spatial-queries.md`, `docs/vanilla-performance.md`) live in the `highfleet-benchmark` worktree, **not in this workspace copy**. [notes]
- **Measured 2026-11-10 heavy battle, 4 AI-list entries, `ally_panels:false`** (`hf_perf_v0.6.1_...csv`, 101 unpaused rows; includes installed mods) [measured in `highfleet-allies/docs/native-ai-attribution-2026-11-10.md`]:

| Timer | median | p95 |
|---|---:|---:|
| Native frame call | 36.471 ms | 55.525 ms |
| Inclusive AI task (`ai_us`) | 18.778 ms | 41.572 ms |
| Video task (`video_us`) | 6.569 ms | 7.165 ms |
| Physics task (`physics_us`) | 1.097 ms | 2.130 ms |

  - Odd/even frame split with the test build: even frames had `ai_us` 40.274 ms median / frame 53.844 ms; odd frames (allied AI `aiShipDriver` skipped by an hf_ai hook) had `ai_us` 0.144 ms / frame 19.603 ms.
- **The AI spike in those captures was a mod bug, not native AI**: `highfleet-allies/docs/bomber-loop-bug-2026-11-10.md` [measured] — with `ally_bombers:true` vs `false` (3 AI entries, same scenario):

| Metric (p50/p95) | `ally_bombers:true` | `ally_bombers:false` |
|---|---:|---:|
| frame | 36.66 / 40.30 ms | 19.54 / 20.01 ms |
| whole AI task | 17.42 / 19.81 ms | 0.56 / 0.89 ms |
| `aiShipDriver` | 17.37 / 19.80 ms | 0.54 / 0.87 ms |
| native obstacle scan (`AiShip_ScanObstacles`, 2 CALL sites) | 0.040 / 0.105 ms | 0.023 / 0.033 ms |
| `hf_ally` `VirtualQuery` calls (whole capture) | 45,497,419 | 10,064 |

  Lesson: **attribute before optimizing**; mod hooks inside hot loops (per-field `VirtualQuery` guards, per-part callback placement) can dominate and are easy to mistake for native engine cost. Native obstacle scan itself was only 0.02–0.04 ms median here.
- **Linux/Wine perf capture (2026-11-10, 89514 samples, mods present; main thread 83141 samples)** [measured, `native-ai-attribution-2026-11-10.md`] sampled execution shares:
  - `FX_SimulateParticles 0x140120470`: 3666 / **4.095%**
  - `FX_RenderParticles 0x14011f690`: 3063 / **3.422%**
  - `FX_AdvanceSpriteFrame 0x140127090`: 2698 / **3.014%**
  - `FX_UpdateAndRenderParticles 0x140125000`: 1088 / **1.215%**
  - (FX group ~**11.75%** of all samples)
  - native media search `0x140178950` 0.258%; native relink search `0x140280080` 0.448%; original link-removal range 0.057%; `hf_native` mapped image range 4.061%.
  - Wine `get_vprot_range_size` 4.72%, `get_basic_memory_info` 2.41%, libc post-syscall 13.07% (mod guard overhead).
  - Nov 10 baseline doc quote: "Native reverse-link removal accounts for **12.14%** of sampled user CPU. Wine memory query routines account for 9.78%."
  - These are sample shares, not wall-time savings; FX functions are in the CPU video task (particles are CPU-simulated and CPU-quad-submitted).
- **Guard-call note**: in the same 2026-11-10 session, the old `hf_mc_v0.1.0.dll` ("multicore") made 5,348,069 covered `VirtualQuery` calls (7.97% of covered calls); ally 1.0.4 made 61M (90.98%); AI 1.1.0 703,941 (1.05%). Calls, not duration. `hf_mc` source is not in this workspace copy; treat it as prior art/caution, not a base.
- **Other prior perf work** (`highfleet-allies/perf`): `kaz_fast_scan` (KAZ first-target loop prefilter, native semantics preserved), `hud_spatial_queries` (spatial index for HUD warning fans), `frame_skip` (honours the game's computed render-skip bool by setting `DAT_143a11963`), `font_color` batching. `highfleet-allies/native` (`hf_native`) has link/relink/media lookup accelerators and contact pool; current config `enabled:false`.

## 3. Battle per-frame hot-path catalogue

Address/size table is from live Ghidra 2026-12-25. "Cadence" = every frame unless stated. **GPU/multicore verdict** columns point to §4/§5; "CPU lead" is the cheaper thing to try first.

### 3.1 Frame drivers, global scans, stats

| Function | Addr (bytes) | Per-frame work | GPU | Multicore | CPU lead / notes |
|---|---|---|---|---|---|
| `Creature_RecalcStatsPass` | `0x140287370` (951) | Resets HUD marker counts; walks `Level_m_world->children` rebuilding `somethingBodyArray_` (cap 15000, drops dead / GUI etc.); then **for every body** calls vtable `+0xa0(dt)` and `+0xb0(0)` (`Body_UpdateHudMarkers`); then `Creature_CalculateStats` per creature | no | no | Cache/dirty-pass; marker rebuild each frame is expensive |
| `Body_UpdateHudMarkers` | `0x14002d7b0` (1506) | Per body: walks body sprites and appends type-1/2/4 marker records into `g_pHudMarkerTable 0x143faa680` (counts at `0x143a51160`, max 40000 per layer, layers 0..0x45); recurses children; special/focus body lists | no (maybe instancing much later) | no | Skip unchanged bodies / batch; count markers |
| `Creature_CalculateStats` | `0x14007fcf0` (4497) | 12 phases, multiple loops over parts: links, repair malus, movement ranges, velocity history ring, missile tags, mass, normalization, derived physics, weapon/sensor activation, creature ID, finalize; runs per creature every frame in `RecalcStatsPass`, **plus twice per frame from `DrawBattleShipPanel`** (own + target ships), plus 3 `Scene_UpdateLevelScript` sites | no | risky (mutates many fields; global stats access) | Dirty flag / split topology vs dynamic stats; at minimum stop panel recompute |
| `PhysicTask_RunFrame` | `0x140286380` (1417) | If body count >500: scan body array and park low-speed non-frame bodies (to trade world) until N-500 remain; loop 1 all active bodies vtable`+0x168` (`Body_PreStepUpdate`); loop 2 save prev pos/vel; `b2World_Step(dt=1/50, 10, 10)`; loop 3 all active bodies vtable`+0x160` (`Body_SyncFromB2`); walk contact-record list `DAT_143a33c48` calling `Physics_ProcessContactRecord`, then unlink/free each record; stop all joint motors (`ShipLink_StopJointMotor`); build damage queue from bodies with `+0x2bc != 0` (for Frame roots walks children) and apply vtable`+0x210` damage, zero it | no | no | Avoid per-contact heap record churn? `hf_native` contact pool; profile first |
| `Body_PreStepUpdate` | `0x14001d440` (1638) | TTL/opacity kill; Frame bodies: quadratic air drag (sin/cos/sqrt, `Body_AddForceAtPoint`); **player's root Frame also formats `"DRAG: <x>"` via `FormatFloatRoundedToString` + `String_ConcatCStrIntoResult` and pushes into global `g_watchNames` vector every frame while moving**; non-frame: `dragLinear`*|v|² force, gravity, steering force via `Body_AddForceAtCenter` | no | no | Kill the DRAG string/alloc in a mod (verify first; looks unconditional for player's first creature) |
| `Body_SyncFromB2` | `0x140054bf0` (413) | Per active body: read b2 body pos/angle/vel, divide by 0.05, store; build rotation matrix (sin/cos); copy velocities; clear force sums; compute dv/time | no | no | tiny |
| `World_ThermalPass` | `0x140127810` (5126) | `n = ceil(dt/0.2)` (1 at 50 Hz); pass over all bodies: active -> vtable`+0x1f0` `Body_ThermalStep` (math + up to 100 joined slots conduction); pass: zero dose `+0x2f0` for all active bodies; pass: active bodies -> vtable`+0xa8` (per-creature update: **`Creature_Update`**); collects hot/flame bodies; rest is fire/smoke particle upkeep, thermal sync at distance <30, FX spawning | no | narrow only (cell hazard) | Thermal math per body is branch-light but not worth GPU readback; measure `game_us` first |
| `Body_ThermalStep` | `0x140055870` (358) | `T += (k*5.95e-5 + 1/120)*(ambient-T)*dt + heat*dose`; walks `slots` vector (cap 100 entries) finding cooler joined parts, heat flow `(T-Tn)/10*dt`; `Body_BurnUpdate` | no | possible per-body except conduction slots touch neighbours | tiny; keep CPU |
| `UpdateShipsAndMapFrame` | `0x1402a9940` (3785) | Per-frame battle update when `DAT_147fc6fd4 \|\| IS_IN_ARCADE_BATTLE \|\| DAT_147fc6f82`: `ShipStatusCheck`/`RemoveLostAIShip` for every ship, target links, camera/zoom, `List_MergeSortByDistanceToPoint`, `Part_HandleCommand`, map sky/things | no | no | Check sorts/scans with profiler |
| `Scene_UpdateLevelScript` | `0x1402ac970` (**117,849**) | 117 KB state machine. In combat the relevant per-frame paths are `SCR_COMBAT_TickWaveSpawner 0x1402cd1f0` / `battleManagerTick 0x1402cc260` (roster scans, retreat/ship-clamp checks, wave timers) plus whatever `SomethingWithLevelSerias` dispatch runs; 3 call sites to `Creature_CalculateStats` (`0x1402c23c8`, `0x1402c39bd`, `0x1402c3a3d`) — whether each fires per combat frame is unverified | no | no | Verify active branch with a probe/counter |
| `SoundTask_Update` -> `Sound_UpdateActiveChannels` | `0x1402dd890` (104) -> `0x1402e4dc0` (572) | Walk live sounds; each -> `Sound_CommitChannelPosition 0x1402e5000` (290): `Sound_IsPlaying`, `SFX_ComputeMixParams` (3D pan/volume/pitch), 3 HGE/BASS channel setters | no | no | `sound_us` likely small; measure |

### 3.2 Per-part / per-creature logic chain (the big one)

Called from `World_ThermalPass`'s per-body `+0xa8` pass, for each active creature, every frame:

| Function | Addr (bytes) | Per-frame work | GPU | Multicore | CPU lead / notes |
|---|---|---|---|---|---|
| `Creature_Update` | `0x14007eb50` (4505) | Gate/profile/spool; **flare/launch/sound cues**; `Gun_TryFire` loops for groups 0/1; bomb/flare triggers; **for every part in creature `+0x1420` list: `Weapon_FlakInterceptScan`**; thrust smoke; `Creature_SetOuterGunLight`; **player ship only: nested O(L²) light loop over `+0xd28` list**, each pair uses `Node_GetScreenPosition` + distance <100 to zero lights; `Part_UpdateDispatch(creature, dt)` | no | no | Hoist light-pair loop if L large; measure |
| `Part_UpdateDispatch` | `0x140054b20` (84) | If vtable`+0x78` active: vtable`+0x1e0` = `Part_Tick`; if `part+0x3c8` (logic active) != 0: vtable`+0x1e8` = `creatureLogic`; then `Node_UpdateChildren(node, dt)` | no | no | recursion root of all part cost |
| `Node_UpdateChildren` | `0x1402813c0` (199) | If active and has children: appends child pointers (cap 3000 scratch) and calls child vtable`+0xa8(child, dt)` for each | no | no | — |
| `Part_Tick` | `0x140054fb0` (2235) | Per active part: `Link_ConstructFromBody`/`Link_CopyConstructor` + `Link_UnlinkFromNode` **just to fetch owner**; harpoon/lockout timers; pump/fuel burn; life support/temp; reload timers (ammo one at a time, player x1.75); ammo swap; rate/ai block timers; `activePower`/fire dose; `Body_BurnUpdate`; light fade; **`updateEffectTimers` vtable call**; engine flame/engine fuel-burn; engine visuals | no | no | **Avoid Link construct/copy + unlink per part per frame** if semantics allow; link bookkeeping was 12.14% of sampled CPU |
| `creatureLogic` | `0x140033b90` (**71,064**) | Giant switch on `body+0x3c4` logic id: projectile cases 1/3/4 missiles, 100 plain shell (arm/align/zero spin), 110 timed fuse, 120 delayed warhead, 130/132 rockets (thrust/cluster/proximity), 135 missile arming, 140 laser-guided steering, 160 proximity shell, 190 bomblet, 200 engine hull stabiliser, 210 escape pod, 400 landing legs (joint motor scan), 550 debris; unknown ids no-op | no | no | Do not GPU/touch blindly; 71 KB branchy switch with vtables/lists |
| `Weapon_FlakInterceptScan` | `0x14002f480` (2773) | Per ready KAZ/launcher part in `creature+0x1420`: **scan 1** over all bodies (`somethingBodyArray_`, cap 15000) for active fast explosive body within 60 units and ±45° heading at gun; on hit: set rate timer, **scan 2** all bodies for every explosive body within 120 units ±45°, call vtable`+0x200` (`Body_DieExplode`), spawn KAZ burst shell/FX/sound | no (scan semantics/CPU side effects) | no | CPU spatial index / prefilter before virtual+stats calls; `hf_perf/src/kaz_scan.rs` already fast-paths scan 1; scan 2 untouched |

### 3.3 AI task

| Function | Addr (bytes) | Per-frame work | GPU | Multicore | CPU lead / notes |
|---|---|---|---|---|---|
| `AI_FrameTask` | `0x140011180` (317) | AI-list loop (vtable`+0x78`, `AiShip_RunDriver`); then `AircraftFormation_Update` | no | only snapshot idea | measured `ai_us` was 0.56 ms healthy |
| `AiShip_RunDriver` | `0x1400739c0` (1632) | Kind 2 returns; kind 3 missile/aircraft path (`ChooseTarget`, `AiWeaponController`); kind 1 ship: **`AiShip_BuildThreatList` every tick**, `ShipStatusCheck`, `ChooseTarget` (timer-gated ~3 s), `Creature_SelectJointFacingDirection`, `SetLink`, then driver state switch -> `AiShipTick` or `AiShip_SteerController` | no | no | — |
| `AiShip_BuildThreatList` | `0x1400625a0` (2147) | Every tick per ship: prune tracked target list; build RB tree (alloc per node); if candidate vector empty walk world creature list for other-side live creatures + their targets, plus body array for non-parked aircraft; sort 0x20-byte records (introsort by distance or collinearity) | no | read-only candidate, but allocations/shared lists | Cache per-frame creature snapshot; avoid per-tick full rebuild where possible |
| `AiShipTick` | `0x140062f90` (12,297) | 12 KB: steering vectors (stand-off 0.35x reach, orbit, ally separation, cohesion, waypoint, bounds), 4 global creature scans, `Ballistics_PredictHit 0x1401b5420` (500 trajectory steps × K circles with sqrt), **`AiShip_ScanObstacles` at `0x140064e6f`**, missile/AA launcher list updates, launch rolls, `AiWeaponController` | no | no | Profile per-candidate; predicted ballistic rollout could be cheaper if reduced |
| `AiShip_ScanObstacles` | `0x14024cc20` | Called at `0x140064e6f` (AiShipTick) and `0x14006cf83` (SteerController): walk all bodies; filter active, not own root/creature, mass threshold (static/explosive>=500 override), etc.; append obstacles via `AiShip_AddObstacleNode` (allocs per node, recursive children for compound frames, O(n²) shadow cone walk) | no | no | Spatial grid/candidate snapshot; measured 0.023–0.040 ms median healthy, but can grow with parts/allies |
| `AiShip_SteerController` | `0x14006cb30` (3535) | Per-state: attitude P controller, translation, `AiShip_ScanObstacles` call, per-obstacle weights (10-r)²/10², bank clamp, 5-slot smoothing rings, `Part_HandleCommand` to engine parts | no | no | — |
| `AiWeaponController` | `0x14007a8d0` (5857) | Per AI ship with target: lead/intercept solver (`0x1402333c0`, quadratic root), missile accel-bisection solver (`0x140233490`, 100 iters), aim commands to all guns in 2 groups, ammo selection, per-gun range/angle/ally checks, `AnyFriendlyCreatureWithinRadiusMul 0x14021c790` **inside per-gun loop** (identical args per gun), `Gun_TryFire` | no | no | Hoist friendly-fire scan out of gun loop; cache solver for guns sharing aim |
| `AircraftFormation_Update` | `0x140009250` (1735) | Formation state machine, target selection, launch/attack updates, allocations | no | no | — |

### 3.4 Physics / contacts (Box2D 2.3-era embedded) [notes `findings/physics/*`]

| Function | Addr | Per-frame work | GPU | Multicore | CPU lead |
|---|---|---|---|---|---|
| `b2World_Step` | `0x14031bc90` | Calls `b2ContactManager_FindNewContacts 0x140322210` (broadphase `UpdatePairs`, dynamic tree), `b2ContactManager_Collide 0x140321f60` (per-contact AABB/`b2Contact_Update`, destroy lost contacts), `b2World_Solve 0x14031ada0` (island solver: 10 velocity + 10 position iterations), `b2World_SolveTOI 0x14031b130` (continuous/bullets) | **no** | **no** (sequential, global world, allocs) | `hf_native` contact pool; profile; do not replace |
| `b2CFilter_ShouldCollide` | `0x1402858c0` | ~25 game rules per candidate pair (layer masks, ownership, sides, projectile random 50%, launch grace, class 0x10, etc.); random inside filter | no | no | tiny per pair but branchy |
| `b2CListener_PostSolve` | `0x140284340` | Per solved contact: builds **0x48-byte heap record** (links, world manifold, max normal/tangent impulse), appends to global list at `0x143a33c48`; persistent contacts produce a new record every step | no | no | pool/reuse records; `hf_native` contact pool idea |
| `Physics_ProcessContactRecord` | `0x1402849a0` | Per record: compute `I = rec+0x40/0.05^4` (=160000x), damage `0.8*impulse` to both bodies via vtable`+0x210`, tear-off checks, `Projectile_DetonateOnImpulse 0x14001d1e0` if `0<=body+0x38c<I`, sound/queues, etc.; then free record | no | no | — |
| `Body_ScanSectors` | `0x140052340` (1740) | 360 rays (one per degree) via `World_RaycastBodies 0x140239f30` (its only caller), fills `+0x508` sectors; then `Body_UpdateEngineCovered 0x14001c4a0` computes blocked fraction in cone | no | no | **event-driven, not per-frame** (vtable calls only; verify cadence if profiling flags it) |

Note: the global physics step measured ~1.1 ms median p95 2.1 ms in the Nov 10 heavy capture — not the first target.

### 3.5 Explosion / blast / projectile event chains (bursty, per shot/hit)

| Function | Addr (bytes) | Work | GPU | Multicore | CPU lead |
|---|---|---|---|---|---|
| `Body_DieExplode` | `0x140023ac0` | Death slot: if explosive -> `Body_Explode 0x140029b60`; debris spawn, messages, sounds; `KillAndQueueDead` deaths children | no | no | — |
| `Body_Explode` | `0x140029b60` | Reads stats/extents, applies area damage and blast force to nearby bodies (calls `Body_AreaDamageFromBlast 0x14002cdc0` at 4 sites), nuke check, raycasts nearby polygons, spawns airblast/fire FX (`FX_LoadParticle`/`FX_Create...`), records names | no | no | spatial index for victims |
| `Body_AreaDamageFromBlast` | `0x14002cdc0` (813) | Per victim: distance/radius falloff, floor damage, `Body_ApplyDamage`, incendiary dose; cheap per victim but caller scans | no | no | spatial index |
| `Projectile_DetonateOnImpulse` | `0x14001d1e0` | Contact detonation guard: `explosive != 0 && 0<=+0x38c<I` -> `Body_DieExplode`; logic 0x87 sticks | no | no | — |
| `Projectile_ExplodeAndCluster` | `0x140032fb0` | Cluster/mine spawn: creates bomblets with TTL etc. | no | no | — |
| `Body_UpdateShellTrajectory` | `0x140167610` (1707) | **Not physics** — a replica GUI draw/tick for a body-bound label (used with shell-ish names); project/measure text/draw each frame while alive | no | no | not flight code; don't mistake for shell sim |

### 3.6 Rendering / Video / HUD / FX (CPU side)

`VideoTask_RenderBattleScene 0x1403050a0` callees include: `World_Render 0x140309d70`, `Scene_RenderView 0x1402fa610`, `DrawBattleShipPanel 0x1402fde80` (×2), `Hud_MarkerRenderLayers 0x1402fd1a0`, `combatEvents 0x14029a7d0` (calls `BattleHud_DrawCombatMarkers 0x14029c5c0`, `Hud_DrawMapSignLabels 0x14029b3e0`), `Bloom_RenderChainBattle 0x1402f5f20` (GPU), `ComputeShader_GatherParamsAndDispatch` (GPU), `Trail_DrawAndUpdateLayer 0x1401260d0`, `Trail_DrawLayer 0x140124eb0`, `ExplosionDebrisLink_Update 0x140316d00`, `FrameLimiter_Update 0x140316ba0` [code].

| Function | Addr (bytes) | Per-frame work | GPU | Multicore | Notes / CPU lead |
|---|---|---|---|---|---|
| `SomethingVideoTask` | `0x140316e20` (5245) | D3D state setup, matrix/proj, **`Trail_UpdateAll 0x140124280`**, `Map_ResolveOverlappingMarkers`, `Vec2_WorldToScreen`/floor, particle bucketing, HUD/radio floats, `Profiler_RecordFrameTime`, `VideoTask_Dispatch` | renderer rewrite only | no | `Trail_UpdateAll`: walks FX/trail list, computes world position/shadow/alpha for each FX, frees dead, inserts into 70 layer buckets (`DAT_14395d1d0` counts, `DAT_1403f53d0` array, cap 100000/layer) |
| `World_Render` | `0x140309d70` | Fullscreen background, layer buckets: HUD marker layers 0x3c..0x45 (`Hud_MarkerType4Render`, `Hud_DrawChildMarkerFiltered`, `Hud_DrawQueuedSprite`, `Hud_MarkerType1Render`, `Hud_DrawQueuedSprite`/`Hud_MarkerSetLayerShaderFade`), layers 0x3b..0x28: per-body `Body_UpdateRenderTransform`, active predicate, draw slot; `D3DEngine_FlushAndRestoreDefaultShader` etc. | instancing/renderer rewrite | no | per-body virtual draws; stamp `+0x958` caches transform once per frame |
| `Scene_RenderView` | `0x1402fa610` | Sky rect, per-creature body sprites, HUD marker layers 1/2/4, trails, progress bars, effect quads, vertex batches; camera restore | renderer rewrite | no | `Body_UpdateRenderTransform` per body, `Body_ProjectPointToScreen` |
| `Body_UpdateRenderTransform` | `0x14004dd50` | Per body once per frame (stamp `+0x958`): master-chain sum, rotation matrix, `Body_ProjectPointToScreen`, scale/z/opacity; called from world/scene/HUD/panels | no | no | maybe cache hierarchy results; fine |
| `Body_ProjectPointToScreen` | `0x14004ec80` | Walks Body master chain, applies z product, camera target/zoom/shake, panel centre; called for every body/marker/part each frame | no | no | — |
| `DrawBattleShipPanel` | `0x1402fde80` | Up to 2 panels (own ship `mode=2`, target `mode=3`) per frame: `Creature_CalculateStats` at `0x1402fe109`, clear 350x300 RT, render every part of the ship via `Body_UpdateRenderTransform`/project/draw into RT, text/counters, `DrawNoiseHudOverlay` | panel bake / caching | no | **`Creature_CalculateStats` twice per frame from here**; cache panel render/stats |
| `Hud_MarkerRenderLayers` | `0x1402fd1a0` | For layers 1..39 (or 6..39 campaign): set layer shader fade, iterate marker table (counts from `g_nHudMarkerCounts`, max 40000/layer), skip owner/vector filter, render type 4/2/1 markers, trails | instancing | no | marker table built every frame in `Body_UpdateHudMarkers`; cull/mark dirty |
| `BattleHud_DrawCombatMarkers` | `0x14029c5c0` (16,940) | Player-slot tactical markers: target frames, spawn frame, aim arrows, aim rays (`Hud_DrawRaycastStrip`), weapon-state gates; calls `Hud_DrawIncomingShellWarnings` at `0x14029c668`, `BattleHud_DrawBodyMarkers`, `TadsDamage_DrawPopups` | no | no | many `Gfx_QuadRenderEx`/text calls |
| `BattleHud_DrawBodyMarkers` | `0x14029ae40` | Walk global body array, active + marker byte, screen project, draw class icon sprite | instancing | no | per-body marker draw |
| `Hud_DrawIncomingShellWarnings` | `0x140245180` (5749) | **Gated by `DAT_147fc6fe0`** (read at `0x1402451f9`), `ZOOM_LEVEL>3`, only when threatened creature exists. Fan 1: ray sweep 0..2π with **0.0005 rad steps (~12,566 rays)** against live non-pod bodies via polygon ray casts; Fan 2: player creature with **0.001 rad steps (~6,283 rays)**; stores hit points, draws sign sprites/rects/text. `hf_perf` hooks both loops for spatial queries (`0x1402454e0`, `0x140245baf`) | **GPU candidate if flag active** | no | Verify `DAT_147fc6fe0` in play first; exact-address xrefs show only `Level_ResetGlobalState 0x1402cbf71` writing 0 |
| `Hud_DrawMapSignLabels` | `0x14029b3e0` | Calls `BattleHud_DrawBodyMarkers`; 16 `Text_DrawRotatedLabel 0x14016eb40` sites + `Text_DrawSingleLineFormat 0x14016f290`; signs/labels | no | no | text CPU cost |
| `Gfx_QuadRenderEx` / `Gfx_QuadPositionFromExtents` | `0x140172aa0` / `0x1401725c0` | Per sprite quad: builds four 0x58-byte corner records (`0x1401720e0`: angle, cos/sin, rotated extents, hotspot/flip), submits via HGE vtable`+0x2e0` = `Gfx_RenderQuad 0x14016cc80` (bumps quad count `0x1403ef304`, area `0x1403ef30c`) | batching/instancing renderer rewrite | no | called heavily by FX, markers, text, UI |
| `Text_DrawRotatedLabel` (hgeFont::Render) | `0x14016eb40` | Per line: glyph loop -> `Gfx_QuadRenderEx` per glyph, width/height outputs, `@`/newline breaks | no | no | font colour loop 256 glyphs (`Font_SetColor 0x14016f120`) — `hf_perf/font_color` batches this |
| `Text_DrawSingleLineFormat` (hgeFont::printf) | `0x14016f290` | `vsprintf` into global `0x1439e8240` buffer then `Render` | no | no | formatting cost |
| `Trail_UpdateGeometry` | `0x140126560` | Per trail per frame: push point from linked body world/screen position, trim history ring, update alpha/width | ribbon GPU candidate (low) | no | per-trail small |
| `Trail_DrawLayer` / `Trail_DrawAndUpdateLayer` | `0x140124eb0` / `0x1401260d0` | Per layer: walk bucket, for each FX call `FX_UpdateAndRenderParticles` (plus `Trail_Render` etc.) | see FX | no | FX entry point |
| `Trail_UpdateLayerTransforms` / `TimeFade` / `ZoomFade` | `0x140124990` / `0x140125e60` / `0x140125bb0` | Layer passes calling `FX_UpdateAndRenderParticles` too (with time/fade variants) | see FX | no | same FX functions in multiple passes |
| **`FX_UpdateAndRenderParticles`** | `0x140125000` (1295) | Per FX per pass: computes emission/speed multipliers, lifetime, owner half-extents, world->screen offset/shake, renderScale, direction; maybe calls `FX_SimulateParticles`; calls `FX_RenderParticles`; restores fields | **GPU candidate G1** | maybe per-FX worker (later) | wrapper |
| **`FX_SimulateParticles`** | `0x140120470` (3993) | Per FX: advances effect age/clock; **if `fx+0x208 > 0`: scans all active bodies** checking owner id/child owner to set `particle+0xfc=1`; then **per particle instance in linked list `fx+0x260`**: age, velocity integration with emitter direction/drag/gravity, drag, position, trail/size/colour scalars, **optional `Bodies_FindFirstHitOnSegment` for projectile particles -> `Body_SpawnBurningParticles`** (gameplay-ish side effect); emits trail quads through second list | **GPU candidate G1** | maybe worker per FX list | per-particle math + linked-list traversal; `Bodies_FindFirstHitOnSegment` path needs CPU fallback/event buffer |
| **`FX_RenderParticles`** | `0x14011f690` (2112) | Per FX: walks particle list `+0x260`; chooses sprite set (+0x178/+0x180), `FX_AdvanceSpriteFrame` for animation frame from effect clock; for each set bit in quad mask builds quad from position/scale/colour/offsets, applies fade/alpha + per-quad shader floats, emits through sprite batch (`Gfx_QuadRenderEx` at `0x14011fd7e`) | **GPU candidate G1** | no (GPU) | per-particle up to 4 quads CPU |
| **`FX_AdvanceSpriteFrame`** | `0x140127090` (834) | Called from `FX_RenderParticles` (per particle render) and `FX_EmitParticles 0x14011fee0`; picks animation frame based on time; 3.014% samples in Wine capture | **GPU candidate G1** | no | move frame lookup to shader time |
| `ExplosionDebrisLink_Update` | `0x140316d00` (273) | Per debris link each frame in RenderBattleScene | no | no | check count |
| `Bloom_RenderChainBattle` | `0x1402f5f20` | GPU postprocess chain (CPU submits passes) | already GPU | no | — |
| `ComputeShader_GatherParamsAndDispatch` | `0x140094180` | Gathers 9 floats, dispatches CSGlitch 3x1 (GPU glitch postprocess) | already GPU | no | proof compute works |

### 3.7 Sound

`Sound_UpdateActiveChannels 0x1402e4dc0` -> `Sound_CommitChannelPosition 0x1402e5000` per live channel: `SFX_ComputeMixParams` + HGE `channelSetPan/SetVolume/ChannelScaleFrequency`. Small, all CPU/BASS. No GPU/multicore plan. [code]

## 4. GPU offload: feasibility analysis

### 4.1 GPU-suitability test (use this before proposing anything)

A per-frame function is a plausible GPU compute/instancing candidate only if **all** hold:
1. Large, uniform, independent work items (thousands of parallel items or big regular grids) — not a handful per call.
2. Flat/SoA data in contiguous buffers (no pointer chasing, no per-item vtables, no heap allocation, no linked lists).
3. No CPU callbacks/observers/allocations/sound/UI mutations inside the loop.
4. Output is either consumed by GPU rendering directly, or small enough that one readback per frame is clearly cheaper than the CPU work. Anything where CPU game logic needs every element's result *same frame* needs a readback/stall that usually erases the gain at these scales.
5. Deterministic, branch-light arithmetic; RNG either absent or reproducible on GPU.
6. Integrable with the game's D3D11 renderer without breaking state/layering/blending; a mod would own the compute pipeline via the HGE device/context (`DAT_143a119e0` -> `+0x18` device, `+0x20` context), compiling HLSL `cs_5_0` (`D3DCompileFromFile` exists in the binary at `0x140081910`).
7. Evidence (fresh profile) says the function is actually a significant share of frame time.

### 4.2 Why most battle functions fail the test

- **Data layout**: `Body` is a 0xa40-byte AoS object with a vtable, owner/master/child IDs, links, vectors, etc. Gameplay loops call virtual methods (`vtable+0x78`, `+0x160`, `+0x168`, `+0x1a8` etc.) and `GetStats`, manipulate linked lists and heap nodes. GPU compute has no pointer chasing/vtables/heap.
- **Immediate CPU consumption**: every scan (KAZ, obstacle, blast, AI target) feeds CPU decisions/mutations (commands, damage, detonations, SetLink, sound, FX) in the same frame. Packing SoA + dispatch + readback + unpack on the CPU would cost more than the original tiny scan (typically ~0.02–0.1 ms) and stall the pipeline.
- **N is small**: active bodies in normal battles are hundreds, not the 15000 array cap; the cap is worst-case storage. At 50 Hz and a 20 ms budget, per-frame compute dispatch overhead + sync is material.
- **Physics is sequential and mutating**: Box2D creates/destroys contacts/bodies, runs 10+10 iterations, invokes game callbacks (`ShouldCollide` with RNG, PostSolve allocating records, contact processing destroying bodies). Replacing it is a rewrite of the physics library + game integration, not a hook.
- **Renderer integration**: only GPU postprocess shaders are currently isolated; sprite/FX/text draws go through the CPU batching layer and layer buckets. Added compute work needs the game's device/context, own buffers/shaders/RTVs, state save/restore, and layering; doable, but only worth it for visual-only work.

### 4.3 Candidate list with verdicts

| ID | Function(s) | Why it could be GPU work | Verdict | Prerequisite / notes |
|---|---|---|---|---|
| **G1** | `FX_UpdateAndRenderParticles 0x140125000`, `FX_SimulateParticles 0x140120470`, `FX_RenderParticles 0x14011f690`, `FX_AdvanceSpriteFrame 0x140127090`; optionally `Trail_UpdateGeometry 0x140126560` / `Trail_DrawLayer 0x140124eb0` | High-count independent particles; mostly visual; per-particle integration + animation frame + quad build all CPU; Wine capture ~11.75% samples across FX functions | **CONDITIONAL GO — only after Windows profile confirms FX share; largest/only real GPU project.** | Needs RE of FX/particle structs, FX flags, sprite sets; prototype with CPU fallback; see §4.4 |
| **G2** | `Hud_DrawIncomingShellWarnings 0x140245180` | Two fan sweeps ~12.6k + ~6.3k rays/frame against all live body polygons; ideal batch compute ray test | **CONDITIONAL — verify `DAT_147fc6fe0` first; probably dead flag.** CPU spatial index (`hf_perf/hud_query`) already exists; validate/benchmark before considering GPU | Read/write `DAT_147fc6fe0` in a probe for a battle; if always 0, drop. If 1, compare CPU spatial index vs GPU compute (upload fixtures/transforms once/frame, dispatch rays, read back only nearest-hit list for drawing) |
| G3 | `World_Render 0x140309d70`, `Scene_RenderView 0x1402fa610`, `Hud_MarkerRenderLayers 0x1402fd1a0`, `BattleHud_DrawBodyMarkers 0x14029ae40`, `Gfx_QuadRenderEx 0x140172aa0`, `Text_DrawRotatedLabel 0x14016eb40` | Per-sprite/per-glyph CPU transform + quad submission; could be instanced/drawn with GPU-driven buffers | **REJECT for a mod / long-shot renderer rewrite** | Requires replacing the HGE/sprite batcher and layer ordering; not a bounded change; CPU batching is already high-throughput. Try CPU caches (marker dirty, panel bake, font batching) first |
| G4 | `Body_ThermalStep 0x140055870` + `World_ThermalPass` loops; `Body_PreStepUpdate 0x14001d440`; `Body_SyncFromB2 0x140054bf0`; `Part_Tick 0x140054fb0` | Per-body simple math | **REJECT** | AoS + vtables + per-part fields; MSVC does 10+ repeated `Body_ApplyDamage` effects etc.; results needed for CPU logic; readback overhead; thermal slots touch neighbours (race); not large N in real battle |
| G5 | `Weapon_FlakInterceptScan 0x14002f480`, `AiShip_ScanObstacles 0x14024cc20`, `Body_Explode 0x140029b60`/`Body_AreaDamageFromBlast 0x14002cdc0`, `Body_ScanSectors 0x140052340`/`World_RaycastBodies 0x140239f30`, `AiShip_BuildThreatList 0x1400625a0` | O(N) or ray/scan-like loops | **REJECT for GPU** | CPU spatial index / prefilter / candidate cache gives most of the win; results drive CPU logic immediately; also RNG/vtable calls inside |
| G6 | `b2World_Step 0x14031bc90` (FindNewContacts/Collide/Solve/SolveTOI), filter/listener/process-contact | Physics solver is parallel-friendly in theory | **REJECT** | Deep CPU callbacks, heap churn, body create/destroy, filter RNG, fixed 10+10; would require rewriting Box2D + game integration; readback latency fatal |
| G7 | `creatureLogic 0x140033b90`, `Part_Tick`, `Creature_Update`, `Creature_CalculateStats 0x14007fcf0`, `AiShip_RunDriver/AiShipTick/AiWeaponController`, HUD/GUI logic | Large per-frame CPU code | **REJECT** | 71 KB branchy switch; virtual calls; heap/links; RNG; same-frame output; not GPU-shaped |
| G8 | `Scene_BuildLightBatch 0x140224480` (20x30 light grid sort) | Parallel-friendly small sort | **REJECT** | 600 cells; GPU setup overhead > work |
| G9 | `FX_EmitParticles 0x14011fee0` / per-FX body scan at start of `FX_SimulateParticles` (`fx+0x208>0`) | O(bodies) scan inside FX | **CPU fix, not GPU** | Could become dirty flag/spatial query; check frequency of such FX first |

### 4.4 G1 FX prototype design notes (if a later chat picks it up)

Goal: offload CPU particle simulation + per-particle frame/quad generation for visual FX to a compute shader + GPU instanced/indirect draw, keeping the native game unchanged except at well-defined FX entry/exit seams.

What must be researched first (RE list):
- Exact FX object layout (`FX` fields seen: particle list head `+0x260`, second/trail list, `+0x208` projectile-hit count, `+0x218` age/clock, `+0x18c` wrap, `+0x234/+0x238` emitter direction, `+0x16c` flag, `+0x25c`, `+0x180`/`+0x178` sprite sets, `+0xbc` layer, `+0x100` shared channel, `+0xb4` inherited shadow, `+0xa4` direction base, `+0x268` live count, `useSimDelta`, renderOffset/position/spawnOffset, `field31_0x118`, etc. — verify with Ghidra field access / struct layout, not guesses).
- Particle instance layout (`plVar10` in `FX_SimulateParticles`): offsets `+0x84` age, `+0x11` life, `+0x24/+0x1c` pos, `+0x3/+0x4` etc.; `+0xa4` hits left, `+0xad` stuck flag, `+0x94?` colour/size/trail; `FX_RenderParticles` quad masks and sprite-set selection; `FX_AdvanceSpriteFrame` frame timing math; blending mode per quad / layer.
- Which FX have gameplay side effects: `+0x208>0` body-tag scan; projectile particles with `+0xa4>0` doing segment raycast + `Body_SpawnBurningParticles` (burning damage/heat path) — must keep on CPU or return events to CPU next frame (changes timing; avoid if possible).
- FX passes: `FX_UpdateAndRenderParticles` called from `Trail_DrawLayer`, `Trail_DrawAndUpdateLayer`, `Trail_UpdateLayerTransforms`, `Trail_UpdateLayerTimeFade`, `Trail_UpdateLayerZoomFade` — understand why multiple calls (fade passes likely `frameTime=0` / no simulate) before replacing.
- Sprite/texture sources and atlas UVs per FX (HGE `Animation` resources; likely sprite pointer arrays/vertices).

Possible architecture:
1. Hook `FX_UpdateAndRenderParticles` (or `Trail_DrawLayer` per FX before it) and partition FX into:
   - CPU fallback: FX with gameplay-affecting projectile hit logic or unsupported modes.
   - GPU: pure visual particle systems.
2. Keep the native FX object/list for ownership/emission scheduling; mirror active FX params and particle state in persistent GPU buffers (SoA: position, velocity, age/life, colour/size/rotation, sprite/animation index, quad flags). CPU only computes new emission records per frame (count from FX emission * dt; initial pos/vel/colour/size), or a small compute emission kernel.
3. Compute shader: integrate live particles (same formulas as `FX_SimulateParticles`), age, kill/compact; second compute or VS/GS builds up to N quads per particle; sample the same sprite atlas; use the game's existing blend/rasterizer states; preserve layer order by issuing draws per FX layer bucket at the same place native FX would draw.
4. **No per-frame readback** for pure visual particles. For any particle that hits a body and must spawn burning particles, either keep that FX CPU-side or write event counter/buffer and read it at a safe point (prefer avoid).
5. Fallback: if pipeline creation or verification fails, run native CPU path untouched. Use `PatchSession::detour_trampoline` at a call seam (respect stack alignment; entry is 8 mod 16; mid-call is 0 mod 16; see `docs/hooks.md`). Get device/context from `DAT_143a119e0` (HGE) `+0x18/+0x20`, or from renderer object; create own shaders via `D3DCompileFromFile` (available at `0x140081910` in game) or precompiled DXBC blob embedded in DLL; own buffers/SRVs/UAVs; save/restore pipeline state.
6. Verification: A/B screenshots/video in heavy battle; particle counts from FX list; no gameplay difference (damage, heat, performance); frame-time comparison on Windows with same save/config; measure CPU `video_us` drop and GPU frame cost; assert no D3D debug layer errors (if available).

Risks: visual mismatch; layering/blending/glow differences; atlas/animation indexing; effects with gameplay hooks; C++ object/allocator ownership; future game updates (1.151 twin has different addresses; guard version and bytes); D3D11 immediate context/slot state; GPU vendor differences; effort likely days-to-weeks of RE, not a small patch.

## 5. Multicore (CPU thread) feasibility analysis

### 5.1 Why it is hard here

- **No game-level threading/locks**: exe imports no thread creation; the frame state is single-threaded; global lists (body array, contacts, creatures, AI list, HUD marker tables, FX/trail lists, GUI lists, sound list), allocators, HGE resource manager, `hge` RNG, and Box2D world are all unsynchronized. Calling native code on a worker thread races with the main thread's frame.
- **D3D11**: immediate context (`HGE+0x20`) is used by `SomethingVideoTask`/`VideoTask_RenderBattleScene`; create flags unknown (assume not safe). Renderer reads live game objects during draw, so you cannot move render submission to another thread without snapshotting/double-buffering the whole scene.
- **Tight task chain**: physics -> input (forces) -> AI (forces/commands) -> game (thermal + per-part logic + creature update) -> video. Each task reads/writes the same objects the next one consumes; splitting inside a task needs explicit snapshots and barriers. The fixed 50 Hz/20 ms loop leaves little slack; a worker overrun stalls the main thread and triggers slow-motion (and changes wall-clock-dependent logic).
- **Fine-grained work is small**: healthy measured `ai_us` 0.56 ms, `physics_us` ~1.1–2.1 ms, `video_us` ~6.6 ms; the frame was ~19.5 ms even on the healthy mod run. Amdahl: parallelizing 1 ms of physics saves at most 1 ms minus sync; a barrier/wakeup at 50 Hz can cost hundreds of microseconds.
- **Determinism/equivalence**: parallel execution changes ordering, RNG consumption and timing; same-frame results must match known behavior (`Link` lists, target choices, event order). Accepting one-frame latency is a gameplay change, not a pure optimization.
- **Prior art**: `hf_mc_v0.1.0` ("multicore") was installed in 2026-11 captures and made millions of guarded `VirtualQuery` calls; source is absent from this workspace copy. No demonstrated wall-time win here. Do not revive/assume it works.

### 5.2 Split candidates and verdicts

| Candidate | Split idea | Hazards | Verdict |
|---|---|---|---|
| `b2World_Step` (broadphase / island solve) | Parallel trees/islands | Box2D internals allocate/destroy contacts/bodies, invoke game filter/listener callbacks, global RNG, shared world; would require rewriting Box2D and callers | **REJECT** |
| AI: `AiShip_ScanObstacles` / `AiShip_BuildThreatList` / per-ship driver | Snapshot read-only world/creature arrays at frame boundary; worker pool computes per-ship candidate lists; main thread applies in original order | Allocates Lists/RB trees; `GetStats`/virtual calls read global state; ship drivers mutate `SetLink`, timers, commands, RNG, sounds; must serialize ordering; snapshot copy cost; measured native obstacle scan only 0.02–0.04 ms healthy | **REJECT (general); only if profiling later shows a huge specific AI phase** |
| `World_ThermalPass` body math | Parallel loop over bodies | `Body_ThermalStep` reads/writes neighbour `temperature` via `slots` (data race between adjacent bodies), plus `Body_BurnUpdate`, fire list, and later per-creature update is sequential; vtables | **REJECT** (or a careful two-phase parallel colouring not worth it) |
| FX particle simulation (`FX_SimulateParticles`) | Update independent FX systems on worker pool, render on main thread | FX lists mutable/free during `Trail_UpdateAll`; particles can call `Body_SpawnBurningParticles`; shared time globals; heap lists; GPU (G1) or CPU micro-opt is better | **Not recommended**; if CPU-only, only per-FX after fixing list ownership; GPU candidate is better |
| Renderer (sprite/text/FX quad building) | Build quads on workers, submit on main | Renderer reads live game objects through vtables/virtual draw slots and layer buckets; D3D11 immediate context + global state; huge rewrite | **REJECT** |
| Mod-owned work (logging, config parsing, diagnostics, CSV) | Worker threads already used (`hf_probe` log thread, `hf_perf` CSV writer, elevation poll when `window` mode) | Keep all game object access on main thread; commit/modify state only at frame boundary (`SomethingPreTask` site S1 in `ds4-threads.md` §4) | **SAFE / already the pattern** |

### 5.3 When to revisit multicore

Only after (a) fresh profiles on the target Windows install show a single coarse self-contained phase consuming >50% of the frame consistently, (b) that phase can be reimplemented behind a byte-checked seam with read-only snapshots and deferred main-thread commit, and (c) A/B runs show actual p50/p95 frame improvement with unchanged gameplay. Until then, reject.

## 6. Recommended plan for future chats

### Step 0 — Measure the current install (do this first)

- Build/install `hf_perf` v0.6.2 from `highfleet-allies/perf` with profiling only: `enabled:false`, `profiling:true`, `profile_output_dir:"<absolute Windows path>"`, `ai_spans:false` unless you control conflicts (`hf_ai` tick-skip can occupy `0x14001123a`); it needs an absolute path and writes CSV + JSON sidecar. No gameplay changes, no engine optimizations active.
- Play the target scenario (heavy battle, same save/ships/mod set; ideally also a no-mods/only-current-mod run), quit normally so CSV flushes.
- Read from CSV: `pre_us`, `physics_us`, `input_us`, `ai_us`, `game_us`, `sound_us`, `video_us`, workload `bodies/physics_bodies/contacts/joints/ai_list_entries`, `simulation_delta_s`, `paused`, `dropped_rows_total`, and `heuristic_p25/p50`. Compare p50/p95, stratified by workload and paused state. Note `hf_perf` was measured under Wine earlier; confirm native Windows numbers and that `VirtualQuery`/guard overhead is absent from the current mod set.
- Add a small read-only probe (or temporary logging hook) for open questions before any implementation:
  - Is `DAT_147fc6fe0` ever nonzero in battle? (read at `Hud_DrawIncomingShellWarnings` entry or per-frame log; if always 0, G2 is dead.)
  - Count FX/trails/particles per frame: `FX_LIST_COUNT`, buckets, per-FX particle list lengths (need FX list head symbol; `Trail_UpdateAll` walks `FX_LIST_HEAD`), and time `FX_UpdateAndRenderParticles`/`FX_SimulateParticles`/`FX_RenderParticles` around five calls (entry-exit QPC; guard stack alignment per `docs/hooks.md`).
  - Time subphases of video: `World_Render`, `Scene_RenderView`, `DrawBattleShipPanel` ×2, `Hud_MarkerRenderLayers`, `combatEvents`/`BattleHud_DrawCombatMarkers`, `Trail_DrawAndUpdateLayer`/`Trail_DrawLayer`, `Bloom_RenderChainBattle`.
  - Time `Creature_CalculateStats` calls and count per frame (from `RecalcStatsPass`, panels, Scene_UpdateLevelScript); count `Body_UpdateHudMarkers` markers/layer; count `Part_Tick` active parts; count `Weapon_FlakInterceptScan` calls and per-call body-count scanned; count `AiShip_ScanObstacles` calls; count `Physics_ProcessContactRecord` records; check `Body_PreStepUpdate` DRAG string pushes (`g_watchNames`).
- Decide G1 on evidence: e.g. if FX work is ≥ ~10–15% of `video_us` (or of frame) on Windows in the target heavy battle, a GPU prototype is justified; otherwise do not start it.

### Step 1 — CPU wins first (likely much better ROI than GPU/multicore)

Ranked by evidence/effort; always A/B measure on same scenario:
1. **Kill repeated link bookkeeping on hot paths**: `Part_Tick` constructs/unlinks Links per part per frame just to read the owner; `Link_UnlinkFromNode`/`RemoveNodeLink` reverse-reference removal was **12.14%** of sampled user CPU in the Nov 10 capture. `hf_native` (`highfleet-allies/native`, config currently `enabled:false`) already contains an indexed registration plane; evaluate enabling/porting it on the current install and profile. Be careful: link order/lifetime notifications are semantic (`native-engine-dll-architecture.md` validation rules).
2. **Remove/sidestep mod-side per-field guard storms**: `ally_bombers` hooks caused 45.5M VirtualQuery calls and ~18 ms AI spikes (fixed in hf_ally v1.0.5); keep current mods free of per-part/per-gun `VirtualQuery` guards inside hot loops; `hf_native` host-query observer can count them.
3. **Cache per-frame recalculation**: `Creature_CalculateStats` is run every frame per creature + twice per frame in `DrawBattleShipPanel` + possibly in `Scene_UpdateLevelScript`; panels re-render all parts every frame. Dirty-flag or split topology vs dynamic stats; bake panel schematic / reuse stats from RecalcStatsPass (avoid the panel call). Must preserve semantics (thrust sums, gate, dynamic fields) — verify which fields truly need per-frame recompute.
4. **Spatial indices / prefilters for the O(N) scans**:
   - `Weapon_FlakInterceptScan` scan 1 already has `hf_perf/kaz_scan.rs`; extend the prefilter/spatial grid to scan 2 (the detonation pass) and avoid repeated `GetStats` calls. Remember results/detonation order must match native.
   - `AiShip_ScanObstacles`: candidate snapshot per frame/shared grid; keep exact ordering/precision contract (`Sqrt_Cache`/atan2/wrap/shadow rules in `ai-deep-dive-2026-11-10.md`).
   - `Body_Explode`/`Body_AreaDamageFromBlast`: spatial grid for victims.
   - `Hud_DrawIncomingShellWarnings`: if flag ever active, use `hf_perf/hud_query` spatial index (already built).
5. **Hoist repeated per-gun work**: `AnyFriendlyCreatureWithinRadiusMul` inside `AiWeaponController` per-gun loop uses identical args; compute once per target; cache intercept results for guns sharing aim.
6. **Avoid per-frame allocation/formatting**: `Body_PreStepUpdate` DRAG string + vector push per frame for player root Frame; `Part_Tick` links; contact record alloc/free per contact per step (pool via `hf_native` contact pool); `FX` body-array scan when `fx+0x208>0`; `Trail_UpdateAll` bucket arrays.
7. **HUD / text / panels**: `Body_UpdateHudMarkers` marker rebuild for unchanged bodies; `Hud_MarkerRenderLayers` marker counts; `DrawBattleShipPanel` caching; `Font_SetColor` batching (`hf_perf/font_color` exists); `Hud_DrawMapSignLabels` text formatting/measure.
8. **FX CPU micro-opts** (if not going GPU): only simulate FX when emission/lifetime active; skip empty/inactive list passes; avoid per-quad work equal to native only; `Trail_UpdateLayer*` passes that call `FX_UpdateAndRenderParticles` with zero dt.

### Step 2 — GPU project (only if Step 0 says yes)

Start with a throwaway probe: log per-frame FX counts, particle counts, sprite-set IDs, and timings; then a separate chat implements the GPU particle path behind a config toggle with CPU fallback, per §4.4. Keep it isolated from CPU perf work; measure both. Do not combine GPU + multicore + engine renderer rewrite in one step.

### Step 3 — Multicore

Only reconsider if Steps 0–1 leave a coarse hotspot >10 ms. Otherwise close it as rejected.

## 7. Quick reference (addresses, globals, files)

- Frame: `_FrameFunc 0x1401a8970`; tasks table §1.1. `time_related_global_ 0x1403c126c` (0.02 s); wall dt `0x1403c1268`; `coreFrameRateFlt_ 0x1403c0de4` (50.0); `CORE_USE_SLEEP 0x1403c0df0`; freeze byte `0x143a11909`; frame sleep `0x1401a9030`; frame-skip flag `0x143a11963`; `SomethingVideoTask` render bool passed in ECX from `_FrameFunc` (currently unread by native).
- Bodies: `somethingBodyArray_ 0x143a33c90`, count `0x143a51150` (cap 15000); Box2D world `0x143a119f0` (`contacts +0x19300`, `physics bodies +0x19330`, `joints +0x19334`); contact record list `0x143a33c48` / count `+0x50`; HUD markers `g_pHudMarkerTable 0x143faa680`, counts `0x143a51160` (0x46 ints), caps 40000/layer; AI list `0x143faa608..610`.
- Physics: `b2World_Step 0x14031bc90`, `b2ContactManager_FindNewContacts 0x140322210`, `_Collide 0x140321f60`, `b2World_Solve 0x14031ada0`, `SolveTOI 0x14031b130`, `b2CFilter_ShouldCollide 0x1402858c0`, `b2CListener_PreSolve 0x140284730`, `PostSolve 0x140284340`, `Physics_ProcessContactRecord 0x1402849a0`, `b2ContactManager_AddPair 0x140321d90`. dt = 1/50; 10 velocity + 10 position iterations; gravity 9.82 game units (0.05 b2), damping 0.05, fixed 50 Hz.
- AI: `AI_FrameTask 0x140011180`, `AiShip_RunDriver 0x1400739c0`, `AiShip_BuildThreatList 0x1400625a0`, `AiShipTick 0x140062f90`, `AiShip_ScanObstacles 0x14024cc20` (sites `0x140064e6f`, `0x14006cf83`), `AiShip_SteerController 0x14006cb30`, `AiWeaponController 0x14007a8d0`, `AnyFriendlyCreatureWithinRadiusMul 0x14021c790`, `Ballistics_PredictHit 0x1401b5420`, `AircraftFormation_Update 0x140009250`, `AircraftLogic_Tick 0x14000f7a0` (aircraft update path).
- Per-part: `Creature_Update 0x14007eb50` (vtable +0xa8), `Part_UpdateDispatch 0x140054b20`, `Node_UpdateChildren 0x1402813c0`, `Part_Tick 0x140054fb0`, `creatureLogic 0x140033b90`, `World_ThermalPass 0x140127810`, `Body_ThermalStep 0x140055870`, `Body_BurnUpdate 0x140054850`, `Creature_CalculateStats 0x14007fcf0`, `Creature_RecalcStatsPass 0x140287370`, `Body_UpdateHudMarkers 0x14002d7b0`, `Gun_TryFire 0x1400559e0`, `FireGun`/`FireShell 0x1400300d0`, `Weapon_FlakInterceptScan 0x14002f480`.
- Rendering/GPU: HGE `DAT_143a119e0`, device `+0x18`, context `+0x20`, swapchain `+0x28`; `ComputeShader_Compile 0x140081910` (`cs_5_0`), `ComputeShader_Dispatch 0x140081880`, `ComputeShader_GatherParamsAndDispatch 0x140094180`; shader layer classes `0x140080000..0x14009ffff`; battle renderer `VideoTask_RenderBattleScene 0x1403050a0`; `SomethingVideoTask 0x140316e20`; `VideoTask_Dispatch 0x140300c20`; `World_Render 0x140309d70`; `Scene_RenderView 0x1402fa610`; `DrawBattleShipPanel 0x1402fde80` (stats call `0x1402fe109`); `Hud_MarkerRenderLayers 0x1402fd1a0`; `combatEvents 0x14029a7d0`; `BattleHud_DrawCombatMarkers 0x14029c5c0`; `BattleHud_DrawBodyMarkers 0x14029ae40`; `Hud_DrawMapSignLabels 0x14029b3e0`; `Hud_DrawIncomingShellWarnings 0x140245180` (callsite `0x14029c668`, loops `0x1402454e0`, `0x140245baf`, flag `DAT_147fc6fe0` read `0x1402451f9`); `Trail_UpdateAll 0x140124280`; `Trail_DrawLayer 0x140124eb0`; `Trail_DrawAndUpdateLayer 0x1401260d0`; `Trail_UpdateGeometry 0x140126560`; `FX_UpdateAndRenderParticles 0x140125000`; `FX_SimulateParticles 0x140120470`; `FX_RenderParticles 0x14011f690`; `FX_AdvanceSpriteFrame 0x140127090`; `FX_EmitParticles 0x14011fee0`; `Gfx_QuadRenderEx 0x140172aa0`; quad builder `0x1401720e0`; `Gfx_RenderQuad 0x14016cc80`; `Text_DrawRotatedLabel 0x14016eb40`; `Text_DrawSingleLineFormat 0x14016f290`; `Font_SetColor 0x14016f120`.
- FX globals: `FX_LIST_HEAD`, `FX_LIST_COUNT`, bucket counts `DAT_14395d1d0`, bucket array `DAT_1403f53d0` (70 layers × 100000 ptr slots), cap layer 0..0x46.
- Profilers (see §1.4): `0x147fc6a88`, `0x143a33c88`, `0x143a33c20`, `0x1439e92b0`, `0x1403c63c0`, `0x1439e6028`, `0x147fc7658`, `0x147fc76b8`; 20-entry work-time ring `0x143a1c450/458`.
- Files: `highfleet-allies/docs/native-ai-attribution-2026-11-10.md` (Nov 10 measured table + perf samples), `highfleet-allies/docs/bomber-loop-bug-2026-11-10.md` (mod AI spike), `highfleet-allies/docs/ai-deep-dive-2026-11-10.md` (AI hotspots), `highfleet-allies/perf/` (profiler/KAZ/HUD spatial code), `highfleet-allies/native/` (link/media/contact accelerators), `hf_notes/ref/hot-reload-ds4-reports/ds4-threads.md` (frame loop/thread safety), `hf_notes/docs/findings/physics/*` (Box2D), `hf_notes/docs/findings/engine/creature-logic-id-map.md`, `hf_notes/docs/findings/combat/*`, `hf_notes/hf_graphics/render-pipeline.md`, `hf_notes/docs/structures.md` (D3D11 shader layer).

## 8. Open questions / verify before acting

1. `DAT_147fc6fe0`: is it ever nonzero in a real battle? Exact-address xrefs only show `Level_ResetGlobalState` writing 0; other writes may be wider stores or init/data. Probe read at `0x1402451f9`/per frame.
2. Fresh native Windows `hf_perf` profile (current mod set, `enabled:false, profiling:true`): task split, workload counts, whether `video_us`/`game_us` are the real budget eaters once mod-side `VirtualQuery` overhead is gone.
3. FX cost on Windows: `FX_UpdateAndRenderParticles`, `FX_SimulateParticles`, `FX_RenderParticles`, `FX_AdvanceSpriteFrame`, plus FX/trail/particle counts and number of calls per frame (multiple layer/fade passes); is the Wine ~11.7% sample share reproducible on Windows?
4. Subphase split of `video_us`: `World_Render` vs `Scene_RenderView` vs panels vs HUD markers vs trails/FX vs bloom; and of `game_us`: `World_ThermalPass`/`Creature_Update` vs `Scene_UpdateLevelScript` vs `UpdateShipsAndMapFrame`.
5. `Creature_CalculateStats` call counts/positions per frame (RecalcStatsPass + 2 panels + which of the 3 `Scene_UpdateLevelScript` sites fire in combat); `Body_UpdateHudMarkers` marker counts; number of active parts per ship; `Part_Tick` link-churn cost on current build.
6. Does `Scene_UpdateLevelScript` combat tick call `Creature_CalculateStats` every frame? Disassemble around `0x1402c23c8`, `0x1402c39bd`, `0x1402c3a3d` or log the calls.
7. Does `Body_PreStepUpdate` really append a DRAG string every frame for the player ship? Log `g_watchNames`/hook `FormatFloatRoundedToString`.
8. Exact `FX`/particle struct layout and `FX_EmitParticles` address if G1 is pursued; check `+0x208`/`+0xa4` gameplay paths.
9. Is the game's D3D11 device created with single-threaded flag? (decode flags arg at `D3D11CreateDeviceAndSwapChain` caller `0x140083ed0` region) — needed only if renderer threading is ever considered.
10. Check `highfleet-benchmark` worktree for `docs/vanilla-performance.md`, `docs/frame-profiling.md`, `docs/kaz-fast-scan.md`, `docs/hud-spatial-queries.md`, `docs/perf-heavy-battle-2026-11-10.md`; not in this workspace copy but referenced.
