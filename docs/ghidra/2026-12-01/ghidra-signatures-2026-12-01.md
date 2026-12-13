# Ghidra signature completion, 2026-12-01 (100 functions)

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`), image base `0x140000000`.

Continuation of the 2026-12-01 plate-audit pipeline (`/tmp/opencode/plate_audit/`, 120 audited).
This pass takes the next 100 pending functions and, per reviewer feedback, fills in parameter
names/types and return types instead of only auditing name/plate.

## Result

| metric | count |
|---|---:|
| functions processed | 340 |
| signatures changed | 323 |
| renames | 61 |
| remaining `undefined` in these signatures | 0 |
| remaining `param_` in these signatures | 0 |

## Renames

| address | old | new |
|---|---|---|
| 140073560 | battleSfx? | Creature_UpdateAmbientSound |
| 1400739c0 | aiShipDriver | AiShip_RunDriver |
| 140074080 | somethingEvacPods | Node_IsEvacPod |
| 14007eb50 | CreatureUpdate | Creature_Update |
| 14007fcf0 | CalculateStats | Creature_CalculateStats |
| 140083ed0 | InitD3DEngine? | D3DEngine_Initialize |
| 1400856a0 | ShaderCompiler? | Shader_ReportCompileError |
| 140099970 | ShaderPrebloomAndOutlineLOD? | ShaderPrebloomAndOutlineLOD_EmitVertices |
| 1400a1c70 | formDialogStrings? | Dialog_FormStrings |
| 1400a2c90 | continueMultipleEvents? | Dialog_ContinueMultipleEvents |
| 1400b9030 | variousEvents? | Dialog_HandleVariousEvents |
| 1400ba440 | changeCharacterTraits? | Dialog_ChangeCharacterTraits |
| 1400db130 | displayAmountFromShop? | Shipworks_BuildShortageText |
| 1400e47e0 | Missile | Missile_Constructor |

Every rename keeps the old name at the top of the plate as `(was <old>)`.

## Batches

- batch 0007: 20 functions
- batch 0008: 20 functions
- batch 0009: 20 functions
- batch 0010: 20 functions
- batch 0011: 20 functions
- batch 0012: 20 functions (follow-up)
- batch 0013: 20 functions (follow-up)
- batch 0014: 20 functions
- batch 0015: 20 functions
- batch 0016: 10 functions
- batch 0017: 20 functions
- batch 0018: 20 functions
- batch 0019: 10 functions
- batches 0020-0029: 100 functions (GLM-5.3 reviewed)

## Signature highlights

- `Creature_CalculateStats` / `Creature_Update` / `Creature_AccumulatePartStats`: `void` returns;
  `CreatureUpdate` gained its real `float deltaTime` argument and was renamed.
- `Body_ComputeSubtreeExtent`: stored zero parameters; now `Vec2 * Body_ComputeSubtreeExtent(Body *, Vec2 *)`,
  matching all three callers (`CalculateStats`, `Gui_BuildVesselCard`, `displayShipCards`).
- `AiShip_RunDriver`: stored zero parameters; caller `AI_FrameTask` passes one creature. The two extra
  decompiler-only arguments were dropped.
- `Creature_DistributeFuel`: stored `this` was wrongly typed `Escadra *`; corrected to `Creature *`.
- `Escadra_GetOrCreateIntelEntry`: 11 parameters named from the plate (`observed`, `count`, `kind`,
  `polygonList`, `name`, `firstSeen`, `lastSeen`, `intelId`, `flagA`, `flagB`).
- The 12 shader `ConstantBuffer<...>_ScalarDeletingDestructor` bodies now all read
  `ShaderData * (ShaderData *this, uint deleteFlag)`; the shader emit/init bodies got `void` and
  `void *descriptor` parameters.
- `D3DEngine_SubmitVertices` / `DrawVertices1/2`: no `D3DEngine` datatype exists, so the engine/target/
  stream arguments are typed `void *`; counts, viewport sizes and flags are typed.

## Lower-confidence decisions

- `Text_BuildStyledFloatLabel` first parameter typed `Creature *` from the caller (`Precombat_FormatStatRowText`
  reads `+0x1a20` and `+0xac0` on it); the plate still calls it a generic context object.
- `AiShip_RunDriver` return typed `bool` because the body only returns 0/1 and `uVar8` from two still-untyped
  callees; callers ignore the result.
- `Creature_UpdateAmbientSound` plate still says "body"; the argument is a `Creature *` (fields `+0x1840/+0xbc4`).
- `GameEnd_RegisterFreeItem` dwords/pointer arguments are named `arg2..arg4`; no datatype evidence.
- `Node_IsEvacPod` was renamed from `somethingEvacPods`; the plate already described the predicate.

## Validation

- Re-read every one of the 100 stored prototypes from the live program: 0 `undefined`, 0 `param_`.
- Program saved after each 20-function batch (5 saves); `!ClickFunc` (0x14012f120) not touched.
- No in-game validation; all changes are static-analysis types.

## Follow-up batch 0012 (20 functions)

- `Missile_HandleImpact` (was `handleMissileIntercepts`), `Sound_UpdateRefuelingLoop`
  (was `handleRefuelingNoises?`), `Map_DrawContactStatus` (was `checkJammed?`) renamed;
  old names preserved at the top of their plates.
- `StrategicFleet_SelectPursuitTarget` stored three parameters but its only caller passes one;
  reduced to `void (Escadra *)`.
- `Editor_BuyPartFromLibraries` returns a pointer (callers store it); typed `void *` with
  `editorContext, partId, count, flag`.
- `StrategicFleet_FindNearestHostileEscadra` now returns `Escadra *`,
  `Escadra_FindLandingShipNode` returns `Node *`.
- `Escadra_MergeAdjacentFleet` / `Escadra_OnElementRemoved` typed `bool` from their 0/1 returns.
- Batch verified live: 0 `undefined`, 0 `param_`; program saved.

## Follow-up batch 0013 (20 functions)

- `LoadParticle?` renamed `FX_LoadParticle`; old name preserved in the plate.
- FX family typed: `FX_LoadParticle`, `FX_CreateWithFrameSets`,
  `FX_CreateRegisteredWithFrameSets`, `FX_CreateFromMediaFile` now return `FX *`;
  `FX_RenderParticles` / `FX_SimulateParticles` / `FX_SetupParticleEmission`
  got concrete parameter lists from their plates.
- `CreateMapAircraftGroup` and `CreateFrameFragments` typed `bool` (0/1 returns).
- `AddAmmoToLocation` returns `int` (items actually added).
- `Trail_CreateForBody` returns `void *`, `CreateFrameFragments` / `BreakUpFrame`
  got `Frame *` receivers, `Escadra_PlanRouteToPoint` / `Escadra_PredictPosition`
  take `Vec2 *` out/destination points.
- Batch verified live: 0 `undefined`, 0 `param_`; program saved.

## Follow-up batches 0014-0016 (50 functions)

- Renames: `loadFxParticle?` -> `FX_LoadDefinition`, `radioBandNoises` ->
  `Sound_UpdateRadioBandNoises`, `makeSoundsForMapInstruments` ->
  `Sound_UpdateMapInstruments`, `?SellPartToShop` -> `SellPartToShop`,
  `copyVariousEscadraBulk` -> `Body_ConfigureGuiShell`, `displayLableRotation?` ->
  `Text_DrawRotatedLabel`; old names preserved at the top of the plates.
- Gui virtuals typed `bool` from their 0/1 returns (`Gui_StartElementDrag`,
  `Gui_ActivateElement`, `Gui_OnHoverEnter`, `Gui_DeactivateElement`,
  `Gui_DragValueByDelta`, `Slider_DragValueToCursor`, ...).
- FX/Gfx: `FX_LoadDefinition` and the frame-set creators return `FX *`;
  `GfxQuad_Constructor` / quad setters already had concrete `GfxQuad *` layouts.
- Resource layer: `Resource_ParseNextToken` returns `int`; `HGE_RandFloat` /
  `HGE_RandInt` / `HGE_RandSeed` got `min/max` and `seed` parameters;
  `TextGrid_ParseResourceBlock` / `URFont_ParseResourceBlock` got
  `parser/state/name/value` parameters.
- **Reload incident:** the program was reloaded at the check-in boundary while
  the first 20 of these 50 were being applied, silently reverting them. They
  were re-applied and the whole 50 re-verified live afterwards (0 `undefined`,
  0 `param_`), then saved.

## Follow-up batches 0017-0019 (50 functions)

- Renames: `uncompressFile?` -> `Zip_UncompressCurrentFile`,
  `FID_conflict:~vector<...>` -> `VectorStride8_Destructor`; old names preserved
  at the top of the plates.
- Zip/zlib: `Music_Load`/`Stream_Load` return `int`, `Zip_ReadLocalFileHeader`
  and `Zip_ReadCentralDirectoryEntry` got their out-pointer sets typed
  (`nameLength/dataOffset/extraLength`, header/disk/name/extra/comment buffers),
  `Zip_OpenCurrentFile` got `method/level/raw/password`, and `Inflate_BuildTable`
  got `tableType/codeLengths/codeCount/table/tableCount/workOffsets`.
- Input: `Input_PushEvent`, `Input_KeyDown`, `Input_UpdateMouseAim`,
  `Input_UpdateStickAim`, `Input_DispatchPadDirectionKey`,
  `Input_InitRawInputDevices` got concrete HGE/state/key/flag parameters.
- Serialization: `HashMap_InsertStringKey` was already typed;
  `HashMap_InsertStringPairKeyAlt` and `IStream_ExtractStringToken` got
  map/out/key and stream/out parameters; `lProperty_WriteField` returns `bool`.
- Vectors/Joints: `VectorStride32_InsertCopy`, `VectorStride40_InsertMove(_2)`,
  `VectorStride3_Insert`, `VectorStride272_InsertCopy`, `VectorLinkPair_InsertCopy`
  got vector/position/value parameters and element-pointer returns.
- Batches were saved after each 20; the whole 50 was re-verified after the final
  save (0 `undefined`, 0 `param_`).

## Follow-up batches 0020-0029 (100 functions)

- Container/sort helpers: `VectorStride72_InsertMove/InsertCopy`,
  `VectorStride8_InsertMapValueRange`, `VectorStride40_InsertMove(_2)`,
  `VectorStride3_Insert`, `VectorStride272_InsertCopy`,
  `PointerRange_IntroSortByNameAndPosition`,
  `Sort_HeapSiftByNameAndPosition`, `Sort_NameRecordRangeFlagged`,
  `Collections_HaveEqualElements(_Alt)`, `String_GrowReplaceRange`.
- RbTree constructors: `RbTreeStride64_ConstructNodeAlt`,
  `_EscadraKey`, `_EscadraKeyAlt` return `void *` and take
  `treeHeader/out/key/value`.
- Zip/input/GUI: zip out-pointers, input key/state parameters, and a large GUI
  batch (`Gui_*`, `Dialog_*`, `Font_*`, `Landing_*`, `Order_*`, `Map_RenderSky`,
  `Gui_CreateRadioPanel`, `Gui_BuildQuitMenu`, ...) got concrete receivers and
  `void`/`bool` returns.
- Math/physics: `Math_RayCircleIntersection` (packed `ulonglong` result),
  `Math_CircleCircleIntersections` (returns 0/1/2), `Math_ValidateVec2Pair`,
  `Math_CreatureBodyDistance`, `MapObject_DistanceToSweptPath`,
  `Gfx_WorldToScreenShaken`, `Grid2D_MergeAdjacentCells`.
- Review: the 100 signatures were then handed to a READ-ONLY GLM-5.3 reviewer.
  Verdicts: 66 OK / 18 WEAK / 16 WRONG. All 16 WRONG and 16 WEAK entries were
  corrected from the reviewer evidence and re-verified; see
  `review/glm_signature_review.md` and `review/glm_signature_review_resolution.md`.
- Reliability note: two partial program reloads during this run reverted the
  first group twice; it was re-applied and the full 100 re-verified after the
  final save (0 `undefined`, 0 `param_`).
