# Ghidra changes, 2026-12-17 (GIGAGHIDRAFIX: mod-used functions, types and globals)

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`), image base
`0x140000000`. The program was saved after every stage; final `save_program` confirmed
`currentProgram.isChanged() == false`.

## Scope and workflow

- Phase 1: five investigators audited **188 unique native functions + 30 globals** referenced
  by `hf_ai`, `hf_events`, `hf_ciws`, `hf_ally`, `hf_hee`, and `highfleet-allies` (CCU +
  non-CCU), plus bounded callers/callees/structs.
- Phase 2: five strict verifiers independently re-checked every proposal row against live 1.163.
- Phase 3 step 1: verifier reports were returned to the original investigators for
  re-verification; all produced final manifests with zero open disputes (except the
  orchestrator-resolved `saveEventsToProfile?` naming conflict).
- Phase 3 step 2: manifests applied in five sequential stages (Argus/agent1 → Hermes/agent2 →
  Odysseus/agent3 → Daedalus/agent4 → Hades/agent5), parent saving after each stage.
  Pre-edit project backup: `/tmp/opencode/gigaghidrafix/ghidra_backup_hf_server_shared_2026-12-17`.

## Application results

| Stage | Applied | Notes |
|---|---|---|
| Agent1 Argus | 56/56 accepted rows | 2 new types, 8 struct split/field rows, 4 renames, 24 prototypes, 7 variable rows, 14 plates, 11 global/data edits |
| Agent2 Hermes | 37/37 rows + 2 name-check overrides | 29 prototypes, 9 renames, 21 plates, 7 globals; `LIB_SHIPS` and `PLAYER_ESCADRA` applied with `strict_mode:"off"` |
| Agent3 Odysseus | 3 new types, 2 struct groups, 1 rename, 35 prototypes, 18 plates, 5 float globals | `AircraftLogic` 432 B, `Aircraft_InterceptSolution_tp` 72 B; 3 code addresses left untouched |
| Agent4 Daedalus | 1 new struct, 1 rename, 28 prototypes, 12 plates, 6 globals | `HudRenderItem` 0x28 B; `0x14039115c/0x140391160` left alone (1.151-only) |
| Agent5 Hades | 67 manifest entries + `Profile_ResetForNewGame` = 68 | 1 new struct `b2Profile` 0x20 B, `b2Island_tp` renames, 6 renames, 43 prototypes, 23 plates, `g_sceneState`; Body 0x860 split skipped (already applied by Argus) |

## New data types

- `ThreatCandidate` (0x20): `type`, `unknown_04`, `treeCount`, `distance`, `body *`, `flag_18`, padding.
- `CVec<ThreatCandidate>` (0x18) — used by `Creature.threats` (`Creature+0xca0`) and `AiShip_BuildThreatList`.
- `SentinelList<int>` (16 B), `BlastPart` (0x20), `StrategicBlastContext` (0x28).
- `HudRenderItem` (0x28).
- `b2Profile` (0x20, 8 floats).

## Function renames

- `0x1400d6f70` `displayinShipworks?` → `Shipworks_DrawStatsOverlay`
- `0x14026f880` `ammoSelectButtonPress?` → `Precombat_RebuildAmmoSelector`
- `0x1402d5910` `PlayRadioSounds?` → `PlayRadioSounds`
- `0x14006c440` `Creature_PopFirstVecCA0` → `Creature_RebuildThreatsGetFirstBody`
- Hermes stage renames: `VectorString32_DestroyVector`, `VectorString32_Clear`, `Math_Vec2Distance`,
  `Ship_GetDesignCombatValue`, `Endgame_PickTarkhanShipName`, `ShipDesign_SaveFromEditor`,
  `Endgame_SpawnShips`, `Node_Constructor`, `Get_Profile_`
- `0x140xxxxxx` `handlePause?` → `Gui_BuildPausePanel`
- `0x1401186a0` `MapShip_FollowRoute` plate corrected heading offset `+0x9c` → `+0x98`
- Hades stage: `Gfx_WorldToScreenShaken` → `Gfx_ScreenShakeOffset`, `setSpriteFields` →
  `Gfx_QuadSetColour`, `salvageMiniGame?` → `Terminal_BuildScreen`, `CopyNameIntoMedia?` →
  `ResManager_FindRecord`, `Screen_UpdateLevelSeria` → **`Scene_UpdateLevelScript`**,
  `saveEventsToProfile?` → **`Profile_ResetForNewGame`**
- `bodySecondaryInit` → `DeserializeHeaderProperty`

## Struct/field corrections

- `Body`: `+0x490` `targetLink`, `+0x4a8` `ownerLink`, `+0x80c` `m_enabled`,
  `+0x818` `m_power`, and merged `+0x860..0x876` split (`m_loadedRounds`, `m_reloadTimer`,
  `m_reloadRounds`, `m_rateTimer`, `m_aiBlockTimer`, `m_fireLatch`, `m_aiBurstLatch`, `pad`).
- `Creature`: `+0xbc4` `m_engine_spool`, `+0xbd4` `m_ai_flag`, `+0xbf0/+0xbf4` `waypointX/Y`,
  `+0x1408` `flareLaunchers`, `+0xca0` `CVec<ThreatCandidate> threats`.
- `AircraftLogic` and `Aircraft_InterceptSolution_tp` field/type corrections; `b2Island_tp`
  count/capacity renames.

## Globals / data

- `0x147fc6fc4` → `g_sceneState` (`int`, shared scene/state selector).
- Bounds `0x1403c2bc0`/`0x1403c2bc8` → `g_levelHighX`/`g_levelLowX`; `0x1403c2bcc` `g_levelLowY`.
- `LIB_SHIPS` (`0x143a13a70`), `PLAYER_ESCADRA` (`0x143a13eb0`), `HGE` (`0x143a119e0`) types/plates.
- `.rdata` float constants renamed `FLOAT_14035282c` (200.0f), `FLOAT_140352848` (3750.0f),
  `FLOAT_140354758` (1.2f, former `SCREENSHAKE`); `MAX_ZOOM_LEVEL` → `int`; `IsInEditor` → `bool`.
- `0x14039115c`/`0x140391160` left untouched (1.151-only). `0x140038410`, `0x140038426`,
  `0x1402bcd49` confirmed as code instructions, not globals. `0x1403c0dc0`/`0x1403c0dc4` deferred (0 xrefs).

## `Scene_UpdateLevelScript` body repair (the giant function)

- Entry `0x1402ac970`; prior `getBody()` had 18 disjoint chunks totaling 29,456 B over a
  109,658-byte span (`0x1402ac970..0x1402c75c9`, `0x1ac5a`), leaving 17 gaps (80,202 B).
- All 17 gaps verified with `getFunctionsOverlapping`: **0 overlapping functions**; all gap
  bytes are instructions (`gapLen=80202`, `insBytes=80202`, residual 0).
- Unioned body+gaps via `Function.setBody` in a `try/finally` transaction. Live result: body =
  **1 contiguous range, 109,658 bytes**, 22,513 instructions, 3,750 CALLs, 277 call-ref targets,
  `missingCaller=0`; function count unchanged (5,719). Program saved.
- Note: the cached 11,166-line decompile already included gap code (Ghidra decompiler follows
  control flow outside `getBody()`), so this fixes `getCallingFunctions` / stray
  `UndefinedFunction_` artifacts, not decompile size.

## Notes corrections applied

- `docs/ghidra/2026-12-13/seria/README.md` and `docs/findings/strategy/level-seria-dispatcher.md`:
  corrected `SetLevelSeriaToLoad_` → `Scene_RequestLevelLoad`, 30 SCR arms / 27 calls / 13 `.seria`
  names, early return `0x1402aca1d`, `g_sceneState` / `INC` at `0x1402c755c`, span 109,658 B,
  gap/body stats, second-opinion decompile-coverage correction and body repair.
- `docs/open-questions.md` item 13(b): `0x147fc6fc4` resolved as `g_sceneState`.
- `docs/findings/ships/battle-ally.md`: `SentinelList<Link>`/`CVec<Link>` types,
  `deployFromReserve` return `Get_Profile()->nPlayers > 0`, corrected deploy signature,
  `Battle_DeployFromReserve` two-arg signature with ignored R8.
- `docs/findings/gui-render/native/n7-map-marker-projection.md`: `MapShip.curs` heading offset `+0x98`.

## Explicitly not applied / caveats

- `UpdateShipsAndMapFrame` kept its name; prototype `void __fastcall UpdateShipsAndMapFrame(Profile *profile)` applied.
- `AddProperty` return left as-is (returns 1); `Gfx_DrawWorldLine param_5` kept `undefined4`;
  `DefinePart` parameter types deferred (kept `void *`); `0x14039115c/160` no symbols; Body split applied once.
- Mod-side caveat recorded: `qol/src/shake.rs` overwrites shared 1.2f `.rdata` constant
  `0x140354758` with 1.0f in 1.163 (affects ~50 unrelated readers).
