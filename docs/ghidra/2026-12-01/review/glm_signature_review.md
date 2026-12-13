# Independent review: 100 function signatures applied in Ghidra (batch17)

- Reviewer: GLM-5.3 (read-only subagent review; no Ghidra mutations performed)
- Program: `Highfleet.exe.unpacked.exe`, path `/Highfleet.exe.unpacked.exe v1.163` (verified at connect; never switched)
- Date: 2026-12-01
- Inputs: `worklist100.tsv`, `results/signatures_batch17.tsv`, `plates/<addr>.txt`
- `!ClickFunc` (0x14012f120) was not decompiled, disassembled or otherwise touched.

## Summary

| Verdict | Count |
|---------|-------|
| OK      | 66    |
| WEAK    | 18    |
| WRONG   | 16    |

All 100 stored prototypes in the live program match `signatures_batch17.tsv` exactly (verified via `Function.getPrototypeString`/`getParameters` for every address). The 16 WRONG entries are real ABI/semantic errors; 8 of them are return-type errors (bool/pointer returns stored as `void`/`void *`), 4 are the same packed-`Vec2`-in-register modeling error, and 4 are spurious/missing/misdeclared parameters proven by caller evidence.

## Full table (100 rows)

| addr | name | verdict | confidence | one-line reason |
|------|------|---------|------------|-----------------|
| 140199e10 | VectorStride72_InsertMove | OK | high | 3 ptr params used per plate; returns iterator (new element). |
| 14019a0f0 | VectorStride72_InsertCopy | OK | high | Copy-constructs from `value` via helper; returns iterator. |
| 14019aeb0 | VectorStride8_InsertMapValueRange | WEAK | high | Param_2 named `map` but body uses it as the insertion position inside the vector. |
| 14019d8c0 | PointerRange_IntroSortByNameAndPosition | WRONG | high | `base` is the out {first,last} pair (written through); `referencePoint` is a by-value packed 2-float, not a pointer. |
| 14019f810 | Sort_HeapSiftByNameAndPosition | WRONG | high | Param_5 stored as `void *` but caller pushes packed floats (`MOVSD [rsp+0x20],XMM6`); body reads halves. |
| 1401a02a0 | String_GrowReplaceRange | OK | high | 7 params verified vs plate; returns `string`. |
| 1401a1710 | Sort_NameRecordRangeFlagged | OK | high | first/last/count/flag all used as documented. |
| 1401a25b0 | RbTreeStride64_ConstructNodeAlt | OK | high | Header walk, out pair, int key, 0x18 value; returns `outNodeInserted`. |
| 1401a2bd0 | RbTreeStride64_ConstructNodeEscadraKey | OK | high | EscadraName key moved; returns `outNodeInserted`. |
| 1401a2d20 | RbTreeStride64_ConstructNodeEscadraKeyAlt | OK | high | Copying variant (CopyEscadraName) verified; returns `outNodeInserted`. |
| 1401a30a0 | Collections_HaveEqualElements | OK | high | `return bVar5` bool; 4 params forwarded as comparator context. |
| 1401a34f0 | Collections_HaveEqualElementsAlt | OK | high | Same pattern, vector variant. |
| 1401a5140 | Pair_Destructor_A | OK | medium | ~pair dtor, `this` derefs +0x10/+0x20 vector fields; no callers (virtual). |
| 1401a62b0 | Pair_Destructor_B | OK | medium | Same; no callers (virtual). |
| 1401a7120 | Fleet_CreateRandomEscadra | WEAK | high | `bucket1` typed `longlong` but body uses 32-bit (`TEST EDX,EDX`, `MOVD XMM1,EDX`); should be `int`. |
| 1401a8780 | Math_RayCircleIntersection | WRONG | high | Returns float in XMM0 (stored `ulonglong`); rayOrigin/rayDirection are by-value packed floats in RDX/R8, not `Vec2 *`. |
| 1401ad5a0 | PrepareMainLoop | OK | medium | Single param forwarded to `initGame`; void return. |
| 1401aedd0 | HashMap_RehashBuckets | OK | high | map/bucket-count used per plate. |
| 1401b11f0 | MapDecal_Constructor | OK | high | position/decalId/refresh stored per plate. |
| 1401b1ed0 | Body_AccumulateOidCount | OK | high | `this->oid` deref; records vector walk. |
| 1401b24b0 | Gui_UpdateRamMoral | OK | high | All 5 params used exactly per plate. |
| 1401b2910 | Gui_UpdateSquadMorale | OK | high | Calls Gui_UpdateRamMoral(morale, gui, styleA, styleB, 0); showMessage gates panel. |
| 1401b4670 | Array_AllocateStride48 | OK | high | Callers set RCX (tag) + EDX count; returns allocated block or 0. |
| 1401b4890 | MapMarkers_ProjectAndSeparate | OK | high | No params; pure globals walk. |
| 1401b5140 | Creature_CreateAndAttachBody | WRONG | high | Returns bool in AL (`MOVZX EAX,R12B`/`XOR AL,AL`); stored `void` hides the 1/0 result. |
| 1401b5420 | Ballistics_PredictHit | WEAK | high | Params verified; `out` under-typed ({hit,missDist} record), `ignoreCreature` longlong where pointers are compared. |
| 1401b67c0 | Gui_DrawMediaLabelFitted | OK | high | widget/caption/maxWidth/boxHeight/mediaName all used per plate. |
| 1401b6d10 | ComputeInterceptTime | WEAK | high | Verified; targetPosition/targetVelocity could be `Vec2 *` (forwarded to ComputeInterceptPoint). |
| 1401b6f50 | Shipyard_RepairShipAndPriceParts | WEAK | high | `outRecord` typed `int *` but body reads a record struct (name vector at +0x10). |
| 1401b90e0 | SelectPlayerStrikeGroups | OK | medium | No params, void; plate matches (no direct callers). |
| 1401b9650 | Escadra_RecomputeDistanceBand | WRONG | high | Missing float param in XMM1: body gates on undeclared `in_XMM1_Da != 0.0`; caller passes XMM1. |
| 1401b99a0 | Escadra_LinkDetectedContacts | WEAK | medium | Param real and verified; name `contacts` contradicts role (the detecting escadra). |
| 1401ba570 | Escadra_UpdateRadarContacts | WRONG | high | Params 2–4 spurious: only caller sets RCX; body never uses target/contacts; arg4 "use" is a forced-signature artifact. |
| 1401bc6b0 | Battle_ApplySurvivorState | OK | high | No params, void; walks PRESELECT_DECK. |
| 1401bdc20 | Battle_ChooseDeployShip | OK | high | Thresholds/filters used; returns Node* or NULL. |
| 1401be250 | CollectDeadNodes | OK | high | No params; global dead-node lists. |
| 1401bf270 | File_CopyMatchingFiles | WEAK | medium | All 3 params are strings (param_3 should be `char *`); names destination/filter don't match plate roles. |
| 1401bfd00 | CopyObject | OK | high | `src->code` dispatch; returns clone; 24 callers, 1 param. |
| 1401c05a0 | Roster_CopyIntoVolume | WRONG | high | Returns AL bool (`MOV AL,0x1`), stored `void *`; param_3 named `source` but is the destination node. |
| 1401c0be0 | Precombat_BuildStatRows | OK | high | All 9 params forwarded per row; count verified. |
| 1401c2e80 | Ship_CloneForFleet | WEAK | high | Param_2 named `fleetIndex` but body sets `m_alignment=(float)fleetIndex`; caller passes `(int)side`. |
| 1401c3bd0 | Hull_CreateAntennaChain | WRONG | high | Returns bool in AL (`MOV AL,0x1`/`XOR AL,AL`); stored `void *` (decompiler `in_RAX` artifact). |
| 1401c7060 | Fleet_CreateEscadraFromShips | WEAK | high | 6 params verified; return `void *` could be `Escadra *` (datatype used by sibling 14020e180). |
| 1401ca120 | Gui_CreateBlackOverlay | OK | high | All 7 params land in the documented fields; returns the new node. |
| 1401cc2a0 | Gui_BuildBuyAmmoPanel | WEAK | medium | `context` char* verified; `background` typed `void *` but plate says sprite-name string. |
| 1401cf890 | Battle_UpdateBackgrounds | OK | high | 2 params genuinely used (state+0x13b0; arg2→logicI1, ==0x14); plate's "none" is wrong. |
| 1401d10c0 | Gui_SpawnBigTextLabel | OK | high | unused/unused2 verified unused; zOrder→stage; extraField→guiI1. |
| 1401d13d0 | Sprite_SetupHoverVariant | OK | medium | All 5 params used; newSpriteName null-gated string. |
| 1401d1740 | Shipworks_BuyAndSellShips | WEAK | high | Param real (used with FindAmmoIndex) but named `arg1`; plate's "none" wrong. |
| 1401d5ce0 | Input_SetPlayerControls | OK | high | No params. |
| 1401d6cc0 | Dialog_Render | OK | high | No params. |
| 1401d9200 | Font_SetMaxSize | WRONG | high | `fontName` typed `char *` but body reads SSO struct fields (+0x10 size, +0x18 cap, `*(char **)fontName`) → EscadraName. |
| 1401dd500 | Landing_BuildFrame | OK | medium | No params; one-shot builder per plate. |
| 1401dda20 | Gui_ShowRepairMerchantCity | OK | high | No params. |
| 1401ddfb0 | Dialog_GivePlayerTraitMedals | WEAK | high | 3 params real (callers set ECX/EDX/R8D) but `profile` void* unused in body; callers pass a 32-bit value. |
| 1401e1750 | Map_RenderSky | OK | medium | No params. |
| 1401e82f0 | Order_Select1 | WEAK | high | Both params used; names context/out vs plate roles (ship, parent GUI). |
| 1401e8da0 | Precombat_BuildMapLayout | OK | high | No params. |
| 1401ecb10 | Gui_BuildQuitMenu | OK | high | `arg1` mode 1/2 branches match plate. |
| 1401ed460 | Gui_CreateRadarBackground | OK | high | No params. |
| 1401f0b20 | Gui_CreateRadioPanel | OK | medium | Returns the created panel (`return gui`); Panel* plausible. |
| 1401f2330 | Gui_ShowCharTraitsTooltip | OK | high | Param used (parent-style receiver, vtable+0x50); plate's "none" wrong. |
| 1401f3b00 | Battle_RetryAfterOutcome | OK | high | 4 EscadraName* verified (`arg4->buffer` deref) + flag; plate's "none" wrong. |
| 1401f4770 | PickSlot | OK | high | No params. |
| 1401f6620 | Editor_SaveDesigns | OK | high | context (SetLink) and flag (guiI1) both used; plate's "none" wrong. |
| 1401f7d50 | Gui_BuildSkirmishSlotScreen | OK | high | No params. |
| 1401fc770 | Gui_BuildSecondaryPrecombatButtons | OK | high | No params. |
| 1401fe460 | Gui_ShowVictoryBadges | OK | high | No params. |
| 1401ff5a0 | Gui_RenderDocks | WEAK | low | Param used once truncated to 32 bits in an HGE vtable call → likely a scalar, not `void *`; no callers to confirm. |
| 1402017a0 | Escadra_DetachShips | OK | high | creature/list(+8 deref)/flag all used; plate's "none" wrong. |
| 140202e30 | Gui_CreateStdChild | WRONG | high | Real ABI: RCX parent, RDX name string, XMM2/XMM3 floats; R8D/R9D never set by the 12 callers. |
| 140203580 | Radio_BuildContactMessage | OK | high | out/flag/arg3 used per plate (arg3<4 highlight stride). |
| 140203b80 | Fleet_SpawnRandomShips | OK | high | All 6 params verified incl. register/stack positions. |
| 140206950 | Shipworks_BuildTestFightShips | OK | high | outNames/budget + 4 checkbox flags verified. |
| 1402077c0 | Endgame_BuildEscadra | OK | medium | budget/slotType/position/name/addTyphon verified; slotType forwarded to CreateEscadraFromShips. |
| 140208660 | Fleet_SpawnTradeConvoy | WRONG | high | Param_1 (RCX) spurious; "budget" is the side value; returns Escadra* (callers deref RAX). |
| 140209b00 | Ship_CloneDesignAndInit | WRONG | high | Returns Node* (`MOV RAX,RSI`), stored void; param_1 is the design-name string; x/y misnamed. |
| 14020c010 | Editor_GenerateSlots | OK | high | part/category/width/height per plate. |
| 14020c650 | Gui_DisplayTraitsByLevel | OK | high | out/chooser/arg3(-1/-2)/arg4(1/2) all used; plate was under-descriptive. |
| 14020d820 | Gui_BuildBottomMenu | OK | high | parent + arg2 (deref +0x190) used; plate's "none" wrong. |
| 14020e180 | Escadra_SplitDetachmentByFuelRange | OK | high | Escadra* return; fuelRange/minSpeed both compared. |
| 14020ea60 | Level_RetireHouse | OK | high | house pushed to dead list per plate. |
| 14020eba0 | Creature_ResetToDesign | OK | high | Creature* null-gated reset. |
| 14020ef30 | Ship_ExtractFromBattle | OK | high | Creature*/flag used; genuine pointer returns ((void*)0 / plVar8). |
| 14020f9a0 | Math_ValidateVec2Pair | OK | high | `NAN(first->x)` Vec2* derefs; 2 params; 32 callers. |
| 14020fb80 | Math_CreatureBodyDistance | OK | high | Float return incl. 999999.0 null path; vtable+0xe8 positions. |
| 14020fda0 | MapObject_DistanceToSweptPath | OK | high | Float return incl. -1.0; target+0x150; timeStep in threshold. |
| 140210790 | Text_ExpandSignedDigitRuns | OK | high | 7 params: out/in strings, 4 counts into table, negate flag; void sret-style. |
| 1402114a0 | Scene_FitLevelBounds | OK | high | No params. |
| 140211e60 | Grid2D_MergeAdjacentCells | OK | high | `return bVar21` bool per plate 1/0. |
| 140212850 | ShipDesign_EnumerateDesignFiles | WEAK | low | Param real (null-checked) but `List *` unverified; plate says output string vector. |
| 1402130b0 | Gui_BlackoutOverlay_BeginClear | WRONG | high | Returns bool in AL (`MOV AL,0x1`/`XOR AL,AL`); stored `void`; params verified. |
| 140213120 | Radar_BuildContactBearingHistogram | WEAK | high | histogram proven float bins (`memset count<<2`, `*(float*)(hist+i*4)`) → `float *`. |
| 140213fc0 | Gui_BlackoutOverlay_BeginOpaque | WRONG | high | Returns bool in AL; stored `void`; params verified (forwards to overlay ctor). |
| 140214030 | Profile_DeleteAndSave | OK | high | flag1/index(-1)/flag2 all used per plate. |
| 140215430 | FX_SpawnDustJet | OK | high | Vec2 by value in RCX/RDX (correct modeling); floats used. |
| 140215b80 | Fleet_TallyPartNameCounts | WEAK | high | `counts` typed `longlong *` but body derefs it as a map header (`*counts`); flags verified. |
| 140216650 | Math_CircleCircleIntersections | WRONG | high | `centreA` stored `Vec2 *` but passed by value (caller `MOV RDX,[R13]`; body `SUB84(centreA,0)`); centreB is correct. |
| 140216bb0 | Gfx_WorldToScreenShaken | WRONG | high | `packedWorldPoint` typed `void *` but callers pass packed floats by value (UNPCKLPS+`MOVQ RDX,XMM0`, `MOV RDX,[RBX]`); body reads halves. |
| 140216f00 | Fleet_RebuildShipListByValue | WEAK | high | Param real but named `fleet`; plate+body show it is the caller's list container (begin/end at +0/+8) to fill. |

(Counts: OK 66, WEAK 18, WRONG 16 — see Summary above.)

## WRONG entries — evidence and corrected prototypes

### 14019d8c0 PointerRange_IntroSortByNameAndPosition
Stored: `void PointerRange_IntroSortByNameAndPosition(void * base, void * first, void * last, void * referencePoint)`
Evidence:
- Body writes the partition bounds through param_1: `*(longlong **)base = plVar17;` and `*(longlong **)((longlong)base + 8) = plVar13;` — param_1 is the **out {first,last} pair** the plate documents, not the table base. The name `base` asserts the wrong role.
- Param_4 is a by-value packed point, not a pointer: the only caller (`Sort_IntrosortGeneric8` at 0x1401a10e9) receives R9 and preserves it as raw bits (`MOVQ XMM6,R9` … `MOVQ R9,XMM6`), then pushes it as two floats to 14019f810 (`MOVSD qword ptr [RSP+0x20],XMM6`). The plate says "projection origin packed as two floats".
Suggested: `void PointerRange_IntroSortByNameAndPosition(void *outPartition, void *first, void *last, Vec2 referencePoint)`

### 14019f810 Sort_HeapSiftByNameAndPosition
Stored: `void Sort_HeapSiftByNameAndPosition(void * base, longlong firstIndex, ulonglong count, void * value, void * referencePoint)`
Evidence: param_1/2/3/4 verified against the body (0x10-stride table, indices, sifted element pointer at R9). Param_5 is **by-value packed floats on the stack**: both call sites in `Sort_IntrosortGeneric8` (0x1401a11c1, 0x1401a1208) do `MOVSD qword ptr [RSP+0x20],XMM6`, and the body consumes the halves (`fVar6 = referencePoint._4_4_; fVar5 = referencePoint._0_4_;`). `void *` misdescribes the ABI.
Suggested: `void Sort_HeapSiftByNameAndPosition(void *base, longlong firstIndex, ulonglong count, void *value, Vec2 referencePoint)`

### 1401a8780 Math_RayCircleIntersection
Stored: `ulonglong Math_RayCircleIntersection(float radius, Vec2 * rayOrigin, Vec2 * rayDirection)`
Evidence:
- Return: the tail computes a scalar in XMM6 (`ADDSS/DIVSS/MAXSS`) and returns it in **XMM0** (`MOVAPS XMM0,XMM6`, else `XORPS XMM0,XMM0`). The stored `ulonglong` claims RAX; the decompiler even emitted `return in_RAX;` because the value does not fit the prototype. (The plate's "low dword + high dword sign flag" RAX description does not match this 1.163 code.)
- Params: caller `Math_ComputeInterceptPoint` packs floats into the registers: `UNPCKLPS XMM1,XMM0; MOVQ RDX,XMM1` and `UNPCKLPS XMM2,XMM3; MOVQ R8,XMM2` (site 0x14023354c), i.e. two floats per register, by value. The body reads them as halves (`SUB84(rayOrigin,0)`, `(float)((ulonglong)rayOrigin >> 0x20)`), never dereferences.
Suggested: `float Math_RayCircleIntersection(float radius, Vec2 rayOrigin, Vec2 rayDirection)` (by-value Vec2 in RDX/R8, as already modeled for FX_SpawnDustJet).

### 1401b5140 Creature_CreateAndAttachBody
Stored: `void Creature_CreateAndAttachBody(void * map, Body * refA, Body * refB, Body * refC, Body * body, int slotIndex, int parentSlotIndex)`
Evidence: all 7 parameters verified against the body (map registration, three reference bodies via vtable+0x3 deserialize, slot indices). But the tail sets the result in **AL**: `MOVZX EAX,R12B` (success) and `XOR AL,AL` (failure) before `RET` — the plate's "Returns: 1 on success, 0 on failure" is correct and the stored `void` suppresses it.
Suggested: `bool Creature_CreateAndAttachBody(void *map, Body *refA, Body *refB, Body *refC, Body *body, int slotIndex, int parentSlotIndex)`

### 1401b9650 Escadra_RecomputeDistanceBand
Stored: `void Escadra_RecomputeDistanceBand(void * entity)`
Evidence: the decompiled body begins `if (((in_XMM1_Da != 0.0) && (entity != (void *)0x0)) &&` — an undeclared XMM1 register parameter that the signature **omits**. The plate documents it ("param_2 - scale factor; 0 disables the update"), and the only caller (`renderStuffToMap?` at 0x14022a391) loads it: `MOVAPS XMM1,XMM6` before `CALL`.
Suggested: `void Escadra_RecomputeDistanceBand(void *entity, float scale)`

### 1401ba570 Escadra_UpdateRadarContacts
Stored: `void Escadra_UpdateRadarContacts(Escadra * escadra, void * target, void * contacts, int arg4)`
Evidence:
- Body uses only `escadra` (teleRadar/radarSector/radarOn derefs) and renders "arg4" once in an 11-arg intel-entry call; `target` and `contacts` have **zero** body uses.
- The only call site (0x14022a3aa in `renderStuffToMap?`) sets **only RCX**: `MOV RCX,RBX; CALL`. RDX/R8/R9D are never loaded. The apparent `arg4` use is the decompiler conflating a local R9 read with the forced parameter storage (forced-signature artifact).
Suggested: `void Escadra_UpdateRadarContacts(Escadra *escadra)` (at most; if a fourth value is truly read from R9D it is stale garbage at the only call site and should not be declared).

### 1401c05a0 Roster_CopyIntoVolume
Stored: `void * Roster_CopyIntoVolume(void * roster, CVec<Link> * destination, void * source)`
Evidence:
- Return: the tail does `MOV AL,0x1` before the epilogue (and the empty path returns 0) — an **AL bool**, matching the plate ("Returns: 1 on copy, 0 when the selection is empty"). `void *` reads the full RAX, which the callee never sets.
- Param_3: the body calls the add-child slot on it, `(**(code **)(*(longlong *)source + 0x50))(source, pNVar3, 0, 0)` — it **receives** the cloned nodes, so it is the destination node (plate: "param_3 - destination node"), not a "source".
Suggested: `bool Roster_CopyIntoVolume(void *roster, CVec<Link> *destination, void *destinationNode)`

### 1401c3bd0 Hull_CreateAntennaChain
Stored: `void * Hull_CreateAntennaChain(Body * body)`
Evidence: the tail returns a flag in **AL**: `MOV AL,0x1` after the 4-link build loop, `XOR AL,AL` on the "already has antenna" skip path. `RAX` as a pointer is never set; the decompiler's `in_RAX`/`CONCAT71(...)` return rendering is a forced-`void *` artifact. Param `Body *body` verified (`(body->base).joints`, world position).
Suggested: `bool Hull_CreateAntennaChain(Body *body)`

### 1401d9200 Font_SetMaxSize
Stored: `void Font_SetMaxSize(char * fontName, void * font, char flag)`
Evidence: the body treats param_1 as the 0x20-byte game string struct, not a C string: `if (0xf < *(ulonglong *)(fontName + 0x18))` (SSO capacity check), `pcVar8 = *(char **)fontName;` (heap buffer pointer), `_Size = *(size_t *)(fontName + 0x10);` (length field). This is the EscadraName layout; `char *` contradicts the body. Params 2/3 verified (null-gated font, flag stored).
Suggested: `void Font_SetMaxSize(EscadraName *fontName, void *font, char flag)`

### 140202e30 Gui_CreateStdChild
Stored: `void Gui_CreateStdChild(void * parent, void * config, int arg3, int arg4)`
Evidence: the 12 call sites (e.g. `mainDialogWithChoices` 0x1400b0159/0x1400b0178/0x1400b0197) pass:
- `MOV RCX,RDI` — parent;
- `LEA RDX,[0x14035a5b0]` (and sibling string constants) — a **name/key string**;
- `MOVSS XMM2,[0x14035b8fc]; MOVSS XMM3,[0x14035b970]` — **two floats**.
R8D/R9D are never set, so the stored `int arg3, arg4` are spurious, and `config` should be `char *`. (Plate said the args are "geometry/state".)
Suggested: `void Gui_CreateStdChild(void *parent, char *name, float argXmm2, float argXmm3)` — float names provisional (likely position/size); verify against the vtable+0x2c0 initializer.

### 140208660 Fleet_SpawnTradeConvoy
Stored: `void Fleet_SpawnTradeConvoy(void * arg1, float budget, Vec2 * position, char * name)`
Evidence:
- Param_1: the body never uses it, and neither caller sets RCX for this call (both set XMM0/XMM1/R8/R9; any earlier RCX setup belongs to preceding calls). The plate says param_1 is an **unused float in XMM0** — consistent with `MOVSD XMM0,[RAX]` / `MOVAPS XMM0,XMM7` at the call sites.
- Param_2: the body forwards it as the **side** argument: `Fleet_CreateEscadraFromShips(&local_e8, budget, 1, local_f8, local_100, 0)` whose param_2 is verified as side/alignment (→ `Ship_CloneForFleet(ship,(int)side)` → `m_alignment`). The name `budget` asserts the wrong role.
- Return: both callers consume RAX — `MOV RBX,RAX; MOV dword ptr [RAX+0x410],0x5; MOVSD XMM1,[RAX+0x4a0]` (mainDialogWithChoices 0x1400a961c) and `MOV RBX,RAX` (Prologue_SpawnTradeConvoys 0x1402900c8) — so the function returns the created escadra, matching the plate ("Created Escadra*, or NULL").
Suggested: `Escadra * Fleet_SpawnTradeConvoy(float unusedScale, float side, Vec2 *position, char *name)`

### 140209b00 Ship_CloneDesignAndInit
Stored: `void Ship_CloneDesignAndInit(void * design, float x, float y, bool flag)`
Evidence:
- Return: the tail sets `MOV RAX,RSI` (the cloned creature/node) before jumping to the shared epilogue at 0x140209b7e (canary, pops, `RET`); the failure paths `JZ 0x140209b7c` zero the return. The plate ("Cloned design root Node*, or NULL") is right; stored `void` is wrong.
- Param_1: moved straight into the lookup key — `MOV RDX,RCX; ... MOV RCX,[0x143a13a70]; MOV RAX,[RCX]; CALL [RAX+0xb8]` — i.e. the LIB_SHIPS **name string** (plate: C-string design name); should be `char *`.
- Names: `y` is compared against 1.0 (`if (y != FLOAT_1403524d8)`) and adjusts fuel (plate: fuel fraction); `x` lands in `m_alignment`; `flag` lands in `m_prize` (verified).
Suggested: `Node * Ship_CloneDesignAndInit(char *designName, float alignment, float fuelFraction, bool prize)`

### 1402130b0 Gui_BlackoutOverlay_BeginClear
Stored: `void Gui_BlackoutOverlay_BeginClear(float delay, uint colour, float duration, int zOrder, char flag)`
Evidence: all five parameters verified — the body forwards everything to `Gui_CreateBlackOverlay('\x01',delay,colour,duration,(void *)0x0,zOrder,flag)`. But the tail returns a state flag in **AL**: `CMP dword ptr [RAX+0x3cc],0x1; ... JNZ 0x1402130e7; MOV AL,0x1` / `XOR AL,AL` on the other paths. The plate documents exactly this ("Returns: 1 when the element was already in state 1, else 0").
Suggested: `bool Gui_BlackoutOverlay_BeginClear(float delay, uint colour, float duration, int zOrder, char flag)`

### 140213fc0 Gui_BlackoutOverlay_BeginOpaque
Stored: `void Gui_BlackoutOverlay_BeginOpaque(float delay, uint colour, float duration, void * parent, int zOrder, char flag)`
Evidence: params verified — forwards `Gui_CreateBlackOverlay('\0',delay,colour,duration,parent,zOrder,flag)`. Tail: `CMP ECX,0x3; JNZ 0x140213ff6` (→`XOR AL,AL`) / `MOV AL,0x1` — bool return, matching the plate ("1 when the state was already 3").
Suggested: `bool Gui_BlackoutOverlay_BeginOpaque(float delay, uint colour, float duration, void *parent, int zOrder, char flag)`

### 140216650 Math_CircleCircleIntersections
Stored: `int Math_CircleCircleIntersections(CVec<Vec2> * outPoints, Vec2 * centreA, float radiusA, Vec2 * centreB, float radiusB)`
Evidence: return `int` verified (`return -1 / return 0 / return (radiusA <= radiusB) + 1`), outPoints CVec<Vec2> derefs verified, centreB correctly `Vec2 *` (caller passes `R9 = base + index*0x10`). But **centreA is by value**: the caller (`CircleSet_DrawVisibleArcs` 0x1402f6c59) does `MOV RDX,qword ptr [R13]` — an 8-byte load of the packed pair — and the body consumes register halves (`local_res20.x = SUB84(centreA,0); local_res20.y = (float)((ulonglong)centreA >> 0x20);`). Stored `Vec2 *` contradicts both.
Suggested: `int Math_CircleCircleIntersections(CVec<Vec2> *outPoints, Vec2 centreA, float radiusA, Vec2 *centreB, float radiusB)`

### 140216bb0 Gfx_WorldToScreenShaken
Stored: `float * Gfx_WorldToScreenShaken(float * outPoint, void * packedWorldPoint, float shakeScale)`
Evidence: `outPoint` writes and the `float *` return verified (`outPoint[1] = ...; return outPoint;`). Param_2 is **by-value packed floats**: caller `FX_RenderParticles` (0x14011fc79) does `MOVAPS XMM0,XMM10; UNPCKLPS XMM0,XMM9; MOVQ RDX,XMM0`; caller `VideoTask_RenderMapScene` (0x14030d3e8) does `MOV RDX,qword ptr [RBX]` (8-byte load). The body reads halves (`SUB84(packedWorldPoint,0)`, `(float)((ulonglong)packedWorldPoint >> 0x20)`). The param name is honest but the type is not; `Vec2` by value is representable (see FX_SpawnDustJet). Also `shakeScale` is used for the near-fade distance (`DAT_1403c1274 - shakeScale`) — plate calls it camera distance.
Suggested: `float * Gfx_WorldToScreenShaken(float *outPoint, Vec2 worldPoint, float cameraDistance)`

## WEAK entries — what is confirmed and what would improve them

- **14019aeb0 VectorStride8_InsertMapValueRange** — Confirmed: vector out-param, map-node range walk. Improve: rename param_2 (`map` → `insertPosition`); the body uses it as the insertion position inside the vector's data (`sVar6 = pvVar11 - map`, `_Dst_00 - map >> 3`), exactly as the plate says ("param_2 = insertion position").
- **1401a7120 Fleet_CreateRandomEscadra** — Confirmed: budget deref, five bucket tests. Improve: `longlong bucket1` → `int bucket1`; the body only uses 32 bits (`TEST EDX,EDX`, `MOVD XMM1,EDX`) and the other four buckets are `int`. (The 64-bit forward to Fleet_GenerateShipNames in the decompile is a stitched-register artifact worth one follow-up.)
- **1401b5420 Ballistics_PredictHit** — Confirmed: out/firing creature/Vec2*/faction. Improve: type `out` as a small record (`{int hitFlag; float missDistance;}`) and `ignoreCreature` as `Node *`/`Creature *` (it is compared against creature pointers, `lVar2 != ignoreCreature`).
- **1401b6d10 ComputeInterceptTime** — Confirmed: `currentPosition->x` deref, float speed, float return. Improve: `targetPosition`/`targetVelocity` → `Vec2 *` (they are forwarded to ComputeInterceptPoint as 2-float positions/velocities per plate).
- **1401b6f50 Shipyard_RepairShipAndPriceParts** — Confirmed: ship/creature used. Improve: `outRecord` `int *` → a record struct (or documented `void *`): the body reads `*(EscadraName **)(outRecord + 4)` / `+6`, i.e. price at +0 and a name vector at +0x10; `int *` invites wrong pointer arithmetic.
- **1401b99a0 Escadra_LinkDetectedContacts** — Confirmed: one param, used. Improve: rename `contacts` → `escadra` (the plate and body agree it is the escadra performing detection: `pIVar2 != contacts` walks the profile lists against it); consider `Escadra *` instead of `ISerializable *`.
- **1401bf270 File_CopyMatchingFiles** — Confirmed: all three params are C-strings (source/destination walked char-by-char, `filter` memcpy'd). Improve: param_3 `void *` → `char *`; reconcile names with the plate (param_2 = file pattern, param_3 = second path prefix appended to param_1) — current names `destination`/`filter` don't obviously match either reading; one more body pass on the FindFirstFileA call would settle the roles.
- **1401c2e80 Ship_CloneForFleet** — Confirmed: ship clone, 2 params. Improve: rename `fleetIndex` → `sideAlignment`; body sets `m_alignment = (float)fleetIndex` and the verified caller passes `(int)side`.
- **1401c7060 Fleet_CreateEscadraFromShips** — Confirmed: all 6 params (shipPairs begin/end, side via Ship_CloneForFleet, role, position, name, logicValue). Improve: return `void *` → `Escadra *` (plate: "the new Escadra, or null"; the datatype is already applied to 14020e180).
- **1401cc2a0 Gui_BuildBuyAmmoPanel** — Confirmed: context char* iterated as string, position/anchor/scale/parent used. Improve: `background` `void *` → `char *` (plate: "background sprite name").
- **1401d1740 Shipworks_BuyAndSellShips** — Confirmed: param_1 is real and a string (`FindAmmoIndex(arg1)`, `Ship_GetAmmoCount(CURRENT_LOCATION,arg1)`); the plate's "Parameters: None" is wrong. Improve: name `arg1` → e.g. `ammoName`/`contextName`.
- **1401ddfb0 Dialog_GivePlayerTraitMedals** — Confirmed: 3 params real — both callers set `ECX/EDX/R8D` (Dialog_ChangeCharacterTraits 0x1400bafe5-8: `MOV ECX,R12D; MOV EDX,[RDI]; MOV R8D,R14D`; Profile_AddMedalProgress: `MOV ECX,EDI; MOV EDX,[RAX]; MOV R8D,ESI`); `traitIndex` switches and `count` is compared. Improve: param_2 typed `void *` (named `profile`) is never used by the body and callers pass a **32-bit value loaded from memory** — suggest `int progress` (or drop if a wider caller sweep confirms it dead).
- **1401e82f0 Order_Select1** — Confirmed: both params used; `out` receives the menu via vtable+0x50 add-child. Improve: names per plate: `ship` / `parentGui` instead of `context` / `out`.
- **1401ff5a0 Gui_RenderDocks** — Confirmed: param_1 is read once: `(**(code **)(*HGE + 0x100))(HGE, (ulonglong)arg1 & 0xffffffff)`. Improve: the single use truncates to 32 bits and never dereferences — `void *` is likely wrong; a 32-bit scalar (`int`/`uint`) fits better. Low confidence: no direct callers (called indirectly, ncall=0), so the ABI cannot be cross-checked; the use could even be a stale-register artifact.
- **140212850 ShipDesign_EnumerateDesignFiles** — Confirmed: param real (`if (list != (List *)0x0) { local_500 = list; }`). Improve: `List *` is unverified — the plate describes "output string vector receiving accepted design names"; confirm what `local_500` is passed to (vector-append vs list-insert) and retype accordingly.
- **140213120 Radar_BuildContactBearingHistogram** — Confirmed: `memset(histogram,0,count<<2)` and `*(float *)(histogram + i*4)` — float bins, int count. Improve: `void * histogram` → `float *bins`.
- **140215b80 Fleet_TallyPartNameCounts** — Confirmed: fleet walk, flag1/flag2 filters used. Improve: param_2 `longlong * counts` is a **map/tree header** (`puVar10 = (undefined8 *)*counts;` — first qword is a node pointer; plate: "destination map header"), not a counts array; suggest a tree-header type or at least rename `nameCountMap`.
- **140216f00 Fleet_RebuildShipListByValue** — Confirmed: param real; body passes `(*(undefined8 *)fleet, *(undefined8 *)(fleet + 8), ...)` (begin/end) into the sort. Improve: rename `fleet` → `shipList`/`list`; the plate is explicit that it is the caller's list triple to fill, not a fleet object.

## Methods and limits

- **Stored-prototype check:** one read-only script fetched name, prototype string, per-parameter name/type/storage and caller count/list for all 100 addresses. All 100 match the TSV's `new_signature`; parameter storage (register/stack slots) is internally consistent.
- **Body verification:** all 100 functions were decompiled (read-only `DecompInterface`, 90 s cap each, 4 bounded chunks of 25; no failures, no hangs). For each function I extracted the signature, all return statements, and the first non-comment uses of every parameter.
- **Return types:** the decompiler honors the stored signature, so a forced `void`/`void *` hides or fabricates return values (seen as `in_RAX`/`CONCAT71` artifacts). For every return-type question I therefore disassembled the function tail (7 functions) and, where ambiguous, the caller's use of RAX/AL after the call (Fleet_SpawnTradeConvoy: both callers deref RAX).
- **Parameter ABI:** call sites were disassembled (via the reference manager, ≤2 sites per target) for: 1401a8780 (2 sites), 140216650, 140216bb0, 140208660, 140202e30, 14019f810, 14019d8c0, 1401b4670, 1401c3bd0, 1401c05a0, 1401ddfb0, 1401ba570 — this is what proves the spurious params, the by-value packed Vec2s, and the float in XMM1 for 1401b9650.
- **Not verified / open items:** (1) functions with zero direct callers (Pair destructors, SelectPlayerStrikeGroups, Landing_BuildFrame, Map_RenderSky, Precombat_BuildMapLayout, Gui_ShowVictoryBadges, Gui_RenderDocks) could not be caller-checked — their 0/1-param forms rest on body evidence alone; (2) File_CopyMatchingFiles param roles and ShipDesign_EnumerateDesignFiles' `List *` need one more focused read; (3) `Math_RayCircleIntersection`'s plate return description (RAX low/high dwords) contradicts the 1.163 binary (float in XMM0) — the plate is stale for this build; (4) several plates claim "Parameters: None" where registers are genuinely read (Battle_UpdateBackgrounds, Shipworks_BuyAndSellShips, Gui_ShowCharTraitsTooltip, Battle_RetryAfterOutcome, Editor_SaveDesigns, Escadra_DetachShips, Gui_BuildBottomMenu, Font_SetMaxSize, Dialog_GivePlayerTraitMedals) — in those cases the applied signatures agree with the body/callers and the plates are the stale side; (5) the 64-bit forwarding of `bucket1` to Fleet_GenerateShipNames was not fully traced.
- **Read-only compliance:** no mutating Ghidra tool was called; no program switch occurred (program lock stayed on `Highfleet.exe.unpacked.exe` v1.163, re-confirmed by `get_current_program_info` at connect); no repo/worklist files were edited. The only file written is this report and a combined plates scratch file under the review directory.
