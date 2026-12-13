# Resolution of the GLM-5.3 review (100 signatures, batch17)

Reviewer report: `glm_signature_review.md` (66 OK / 18 WEAK / 16 WRONG).
Each WRONG claim was checked against disassembly/callers before applying.

## Fixed (16 WRONG)

| addr | corrected prototype |
|---|---|
| 14019d8c0 | `void PointerRange_IntroSortByNameAndPosition(void *outPartition, void *first, void *last, Vec2 referencePoint)` |
| 14019f810 | `void Sort_HeapSiftByNameAndPosition(void *base, longlong firstIndex, ulonglong count, void *value, Vec2 referencePoint)` |
| 1401a8780 | `float Math_RayCircleIntersection(float radius, Vec2 rayOrigin, Vec2 rayDirection)` |
| 1401b5140 | `bool Creature_CreateAndAttachBody(void *map, Body *refA, Body *refB, Body *refC, Body *body, int slotIndex, int parentSlotIndex)` |
| 1401b9650 | `void Escadra_RecomputeDistanceBand(void *entity, float scale)` |
| 1401ba570 | `void Escadra_UpdateRadarContacts(Escadra *escadra)` |
| 1401c05a0 | `bool Roster_CopyIntoVolume(void *roster, CVec<Link> *destination, void *destinationNode)` |
| 1401c3bd0 | `bool Hull_CreateAntennaChain(Body *body)` |
| 1401d9200 | `void Font_SetMaxSize(EscadraName *fontName, void *font, char flag)` |
| 140202e30 | `void Gui_CreateStdChild(void *parent, char *name, float argXmm2, float argXmm3)` |
| 140208660 | `Escadra * Fleet_SpawnTradeConvoy(float unusedScale, float side, Vec2 *position, char *name)` |
| 140209b00 | `Node * Ship_CloneDesignAndInit(char *designName, float alignment, float fuelFraction, bool prize)` |
| 1402130b0 | `bool Gui_BlackoutOverlay_BeginClear(float delay, uint colour, float duration, int zOrder, char flag)` |
| 140213fc0 | `bool Gui_BlackoutOverlay_BeginOpaque(float delay, uint colour, float duration, void *parent, int zOrder, char flag)` |
| 140216650 | `int Math_CircleCircleIntersections(CVec<Vec2> *outPoints, Vec2 centreA, float radiusA, Vec2 *centreB, float radiusB)` |
| 140216bb0 | `float * Gfx_WorldToScreenShaken(float *outPoint, Vec2 worldPoint, float cameraDistance)` |

Direct checks done here: `MOV AL,0x1` / `XOR AL,AL` tails (1401c3bd0, 1401c05a0),
`MOV RAX,RSI` (140209b00), `MOVAPS XMM0,XMM6` (1401a8780), and the
`in_XMM1_Da` body reference (1401b9650).

## Improved (16 WEAK)

`14019aeb0` insertPosition name; `1401a7120` bucket1 -> int;
`1401b5420` ignoreCreature -> `Node *`; `1401b6d10` targetPosition/Velocity -> `Vec2 *`;
`1401b6f50` outRecord -> `void *`; `1401b99a0` -> `Escadra *escadra`;
`1401bf270` third param -> `char *`; `1401c2e80` sideAlignment;
`1401c7060` -> `Escadra *`; `1401cc2a0` background -> `char *`;
`1401d1740` ammoName; `1401ddfb0` progress -> `int`;
`1401e82f0` ship/parentGui; `140213120` bins -> `float *`;
`140215b80` nameCountMap; `140216f00` shipList.

## Left as-is (2)

- `1401ff5a0 Gui_RenderDocks`: reviewer suggests a 32-bit scalar instead of
  `void *`, but there are no direct callers and the single use truncates to
  32 bits; ABI cannot be cross-checked. Kept `void *`.
- `140212850 ShipDesign_EnumerateDesignFiles`: `List *` unverified; needs one
  more focused read of the output-vector use.

## Plate follow-ups (not changed here)

Several plates still say "Parameters: None" or describe stale RAX returns where
the 1.163 bodies read registers (`Battle_UpdateBackgrounds`,
`Shipworks_BuyAndSellShips`, `Gui_ShowCharTraitsTooltip`, `Battle_RetryAfterOutcome`,
`Editor_SaveDesigns`, `Escadra_DetachShips`, `Gui_BuildBottomMenu`,
`Font_SetMaxSize`, `Dialog_GivePlayerTraitMedals`, `Math_RayCircleIntersection`).
Signatures now match the binary; plate prose should be corrected in a later pass.
