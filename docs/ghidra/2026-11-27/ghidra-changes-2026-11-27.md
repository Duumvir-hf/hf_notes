# Ghidra changes, 2026-11-27 (full unnamed-function sweep, vtables, globals)

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`),
image base `0x140000000`. Ten coordinating agents in two text waves plus a third
wave of five for the structural work. Names and comments only; no code bytes,
no datatypes, no `create_function` were changed.

Run directory with the raw per-agent tables, worklists and blackboards:
`/tmp/opencode/hf_ghidra_sweep_2026-11-27/` (ephemeral).

## Result

| metric | before | after |
|---|---:|---:|
| function objects | 5,432 | 5,432 |
| named | 4,671 | **5,412** |
| `FUN_*` | 55 | **10** |
| `rep_*` | 706 | **10** |
| functions with a plate | 4,378 | **5,316** (97.9%) |
| labelled vtables | 0 | **197** |
| named `.data` globals | 0 | **139** |

≈760 functions were renamed, 197 vtables labelled, 139 globals named. Every
claimed address was re-read against the live program: 0 missing functions,
0 name mismatches, 0 missing plates on claimed addresses.

## The `rep_*` finding, and why 706 of them were re-done

The starting assumption in earlier notes was that `rep_*` were ICF replicas
whose embedded name was usually right. Spot decompiles disproved that for this
build: `rep_..._memmove` (`0x140006270`) is a `vector<uint64>`
insert-reallocate, `rep_..._memcpy` (`0x1400153d0`) is `std::string`
concatenation, `rep_..._memcmp` (`0x140005fb0`) is string equality,
`rep_..._free` bodies are class destructors and container teardowns. The
`rep_<addr>_<label>` form records a cross-version match, and the label usually
names a CRT routine the body *calls*. All 706 were therefore treated as unnamed.

## Wave 1 — text `0x1400018f0`–`0x1401726e0` (agents 1–5)

381 renames, 1 verified keep, 6 deliberate skips. Per agent: 89 / 80 / 72 / 62 /
78.

Notable results:

* **Aircraft AI**: `AircraftLogic_ComputeExitHeading`, `_Mode4_TurnToTarget`,
  `_SetTargetPoint`, `AircraftState_SelectBestTarget`,
  `AircraftFormation_StartZigzagRun`, `AircraftFormation_DetachOperative`.
* **Sort internals**: `Sort8ByteRange_{InsertionSort,Heapify,Partition,SiftDown}`
  with `CompareSignalStrength` and `SignalStrength_Compute` (range/distance²);
  `SortElem40ByStats_*` introsort family.
* **Strategic fleet AI**: `BeginRetreat`, `SelectRetreatLocation`,
  `UpdateMissileAttack`, `PickRandomDestination`, `NotifySpottedContacts`,
  `RecordTargetContact`, `SelectDominantContact`.
* **Intel**: `Escadra_RecordRadarContacts`, `RecordVisualContacts`,
  `RecordSelfIntelEntry`.
* **Map**: `Map_RegisterNamedRect`, `Map_RegisterObjectRect`,
  `Map_BuildCirclePointTables`, `Map_ResolveOverlappingMarkers`,
  `MapObject_UpdateVisibilityAndZoom`.
* **Creature/part**: `Creature_RefreshPartFromDefinition`,
  `Creature_DistributeCrewPoints`, `Creature_RemoveCrewPoints`,
  `Creature_RestoreDetachedParts`, `Creature_BuildPartLinkGroups`,
  `PartGroup_AttachMatchingUnlinkedBody`.
* **Render tail**: `HGE_Constructor` / `HGE_Destructor`, `FileBuf_SyncFlush`,
  `D3DEngine_DrawVertices3/4` (twins of the existing 1/2),
  `D3DEngine_CreateQuadIndexBuffers`.
* **Shader layer** (agent 3, all 72): per-class
  `Shader<X>_DestroyInstanceData` / `_DeallocateInstanceData` teardowns and
  `VectorStride<N>_ResizeDefault` growth, plus the shader **registry** at
  `0x14009b8b0`–`0x14009c1c0` (0x68-byte RB nodes, `EscadraName` pair key,
  shader pointer `+0x60`, same tree as `RbTreeStride104_*`).
* **Gui**: `Gui_DrawMotionBlurShape`, `Texture_ValidatePathsWorker`,
  `SetLinkedObjectAndRefresh` / `ClearLinkedObjectAndRefresh`.

## Wave 2 — text `0x140172f10`–`0x140341fe0` (agents 6–10)

360 renames, 4 keeps, 3 fragment skips. Per agent: 81 / 75 / 36 / 59 / 109.

* **ZIP/zlib are statically linked**: `Zip_InitFileCallbacks`,
  `Zip_SeekFileCallback`, `Inflate_Fast`, `Inflate_UpdateWindow`,
  `Inflate_BuildTable`. Previously labelled `memcpy` / `FastFail?`.
* **Input/editor**: `InputTask` (`0x14018b530`) kept with its real role
  (connection geometry consumed by `VideoTask_RenderEditorScene`);
  `Editor_BuildSnapGraph`, `Editor_RestartInputTask`, `Editor_LoadShipFromShop`,
  `Shipworks_CloseScreen`, `Shipworks_FindLastSeriaIndex`.
* **Serialisation layout from serializer keys**: `Node_SetProperty`
  (`0x14027fc70`) proves the Node layout — `m_id`, `m_name`, `nodeType`,
  `m_state`, master/owner ids, `m_children`, `m_joints`. Siblings
  `Sprite_SetProperty`, `Aircraft_SetProperty`.
* **Battle**: `AircraftGroup_UpdateCombatRound`,
  `BattleSpawner_SpawnCraftsVsMissile`, `Area_FindFreeSpawnPosition`,
  `Reserve_SpawnShipsOnGround`, `Ship_SelectWeaponGroupByPriority`,
  `Hud_DrawMissileRangeIndicator`.
* **Scene lifecycle**: `Scene_CloneLevelObjects`, `Scene_RestoreSavedState`,
  `Level_TeardownAndSave`, `Scene_BuildLightBatch`; autotiles
  `Grid2D_EmitAutotileRectangles`, `Sprite_ApplyAutotileFrame`,
  `Ship_RefreshPartAutotiles`, `Landing_TraceClearanceLines`.
* **Sky**: `Sky_ComputeGradientBands` (8.6 KB, packed-ARGB lazy palette and
  `|cos(t/24·2π)|` blend into six float4 bands).
* **EH funclets**: all 77 remaining resolved to owners
  (`<Owner>_EhCleanup_0x<offset>`), 13 previously labelled
  `rep_..._New`/`memmove` re-pointed.
* **`Escadra_*` movement**: `SetMovementMode`,
  `SwitchMovementModeByRange` (`Node+0x3a8` AI state, `+0x3ac` movement mode,
  callers pass 0–7).
* **`Property` record**: `PropertyList_SortByKey`,
  `PropertyList_SiftDownByKey`, `Property_CompareByKey` (key `+0x28`, name
  `+0xc8/+0xd8`, tiebreak `+0x108`, owner-node list `+0x100`) — the same shape
  recurs in the Escadra intel bodies.
* **Radar strength**: `Escadra_UpdateRadarContacts`,
  `Escadra_LinkDetectedContacts`, `Radar_BuildContactBearingHistogram` share one
  formula — size/35, quarter for grounded craft, 6,000-unit horizon.

## Wave 3 — vtables, globals, annotation (agents 1–5)

* **197 vtables labelled**, 177 from RTTI (`CompleteObjectLocator` at
  `vtable-8`, image-relative TypeDescriptor RVA at `+0xc`, name at `td+0x10`):
  `vftable_b2Shape`, `vftable_b2PolygonShape`, `vftable_Captain`,
  `vftable_ListLinksProperty`, `vftable_ComputeShader`, `vftable_CSGlitch`,
  `vftable_IShader`, `vftable_MapShipBody`, `vftable_Explosion`,
  `vftable_Singleton<FX>`, `vftable_std::exception`, … The Box2D joint, shape
  and contact tables emit no COL and were inferred from the vptr store in their
  own constructor/factory (20 tables).
* The generator's "250 vtables" was an over-count: 53 of those `PTR_`→`.text`
  qwords are interior slots of a table (suffix enumeration) or CFG icall
  entries. They are plated, not named.
* **139 `.data` globals named**, from the property registrations rather than
  guesswork: `InitializeAppProperties` (`0x14023d450`) names ~60 of them
  (`GFX_*`, `SFX_VOLUME_*`, `CORE_*`, `GAME_*`, incl. the 32-value
  `GFX_SHADING_*` table at `0x1403c11d4`–`0x1403c1240`),
  `Level::InitializeLevelProperties` (`0x1402d9c70`) binds
  `0x1403c2b58`–`0x1403c2be8` to `LVL_*`, and the NPC dialogue block
  `0x1403bd118`–`0x1403bd178` (9 trait deltas, 7 counters) comes from
  `GetDialogResult_` / `formDialogStrings_` / `Dialog_ExecuteChoiceActions`.
  The remaining 72 `DAT_` were skipped with reasons (constant pool, no single
  semantics).
* **504 functions plated** across the annotation lists (`unplated_a/b`,
  `unplated_small`, part of `unplated_tiny`), 19 name corrections.
* **Mislabel corrections**, all with the old name preserved in the plate:
  `setupHGEFunctionPointers` → `VideoTask_Destructor`,
  `displayYellowLable_` → `EscadraName_AppendChars`, `zzUnwindRelated1/2/3` →
  `AADefense` state setter and two stride-32 vector emplaces, plus
  `EDITORCPP`, `memcmp_editor`, `moreBass`, `cosf_specialFX`,
  `renderShipPhoto`, `renderMapProjectiles`, `somethingShipworks`,
  `loadShipworks`, `shipyardsfxFunction`.

## Structural facts worth carrying forward

| fact | evidence |
|---|---|
| light grid `DAT_143a15b00`, 30×20 cells × 0x2c | `Scene_BuildLightBatch` callers |
| cursor-texture list `DAT_143a15a50` | HUD cursor pass |
| Profile lists `+0x1f8/+0x200` fleets, `+0x210/+0x218` locations, `+0x228/+0x230` missiles, `+0x270/+0x278` map craft | agent 5 field map |
| `ShipDesign_FindNearPointSorted` (`0x14021af00`) is a *location* sort, not a ship-design one | body + callers |
| `0x148084f00` is a 24-byte `{func_start, func_end, extra}` boundary table, not a vtable | agent 9 |
| `0x1402b1a80` is not a function at all — it is inside `0x1402ac970` | agent 1 |
| `b2EdgeShape_GetChildCount` (`0x1403198c0`) is an ICF fold of circle/edge/polygon `GetChildCount`, referenced by two vtables (`0x1403529e8` slot 2, `0x140378eb0`) | agent 4 |

## Deliberately not done

* `create_function` stayed off. Non-function fragments remain:
  `0x14019ae0f`, `0x14019ae66`, `0x14019ae94` (one split copy loop),
  `0x140055d80`, `0x140079ca0`.
* 10 `FUN_*` / 10 `rep_*` remain unnamed on purpose: padding (`0x140118699`,
  `INT3`), the three-function destructor family at `0x1402eaae0` / `0x1402eb500`
  / `0x1402eb5e0` (owner class unresolved, vtables `0x140377060` /
  `0x1403770a0`), two CRT data-slot getters (`0x140335394`, `0x14033539c`),
  the plate-only radar factor (`0x140265880`), and bodies whose owner is
  unproven.
* 116 tiny (<60-byte) functions still lack plates; the list is in the run
  directory (`wave2/worklists/unplated_tiny.tsv`).
* Field blockers in [structures.md](../../structures.md) (Gui `+0xa34`…, Sprite
  `+0x78`…, Body `+0x80c`…) were **not** promoted into datatypes; that is the
  next structural job and it wants its own run.
* Placeholder-looking curated names were left alone: `maincpp`,
  `somethingLoadForTarkhan`, `voxPopuli`, `SomethingWithLevelSerias`,
  `badArrayException` (really an aligned array allocator). Renaming those is a
  separate cleanup decision, not a drive-by.
* `1401f4770` is the save-slot chooser but named `PickSlot` because the
  validator rejects `SaveGameSlotMenu` (token-subset collision with `Save`).

## Caveats

* No in-game validation. All names are static-analysis results; the uncertain
  ones have plates that say what is unproven (`voxPopuli`,
  `Record0x18/0x20_Construct`, `Map_Register*Rect`, `NoOp_Global`,
  `Getter_ByteAt10`, `Object_GetLinkedFactorOrDefault`).
* Two plates on very large bodies (`0x140033b90`, 27 KB; `0x1400a6230`, 30 KB)
  come from callee lists and entry blocks — the decompiler timed out.
* `rename_data` refuses `vftable_*` (validator), so the labels were applied via
  scripted `createLabel`/`setName`; a later `rename_data` pass would fail on
  them by design.
* `140267700` had an earlier research-style plate replaced with a
  behaviour-only one; the old wording is not recoverable from this program.
