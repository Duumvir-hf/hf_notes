# GUI_ClickFunc analysis workspace (1.163): corrections and what was verified

Status: **archived review record (2026-10-26).** The local GUI_ClickFunc analysis workspace (written 2026-10-22, read-only from Ghidra, 8,599 decompiled lines cached as `clickfunc_1.163.c`) was reviewed by the ghidra-curator; the current reference is [click-func.md](click-func.md). The items marked [code] below were re-read in Ghidra; everything else is the workspace's claim [analysis] and is not re-checked. Tags: legend in `../README.md`. Companion pages: [click-func.md](click-func.md) (the branch catalogue and hook), [gui-elements.md](gui-elements.md), [precombat-screen.md](precombat-screen.md). The workspace README lists about 40 topic pages (economy, shipworks, map modes, radio and dialog, profile and save, intel, planes and loadouts, editor flags, ...) with a full branch index (`branch-index.md`, 256 compares) and per-branch call and global-write tables; read those for any single button.

## Corrections to the older notes [code]
* **Name:** the 1.163 function is `GUI_ClickFunc` at `0x14012f120` (the `!` is part of the stored name; use it in MCP calls). It does decompile (about 49 s, payload limit 1000 MB); the older "decompile fails" remark applies only to the default tool settings.
* **4th argument is a float in XMM3, not R9:** `0x14012d157 MOVSS XMM3,[RBX+0xa80]`, `MOV R8D,ESI`, `MOV RDX,RBX`, `MOV RCX,RDI`, `CALL 0x14012f120`. So the signature is `GUI_ClickFunc(ctx, gui, int button, float value)` with `value = gui+0xa80`, used as a list index. R9 is not an argument (a probe that logs R9 sees its own trampoline value).
* **The element name is a `std::string`, not a C string:** pointer at `gui+0xa40`, length `+0xa50`, capacity `+0xa58`; text is inline only while capacity is at most 15. For longer names `+0xa40` holds a heap pointer, which explains the garbage names in older probe logs.
* **`HELLO_OMAR_1` is not an element name:** the compare at `0x140136b47` is for `"OMAR"` (an NPC class); `HELLO_OMAR_1` is a dialog string loaded at `0x140136b5e` for `formDialogStrings` [analysis]. The element catalogue [clickfunc-elements.tsv](../docs/data/rendering/clickfunc-elements.tsv) took the nearest preceding literal instead of the `RDX` argument; the workspace's `clickfunc_1.163.strings.tsv` is the corrected catalogue.
* **Counts:** 256 compares, 251 unique literals; 297 distinct direct callees; the two `.pdata` data references at `0x14807f3c0/c8` are not callers [analysis].
* **One click can reach GUI_ClickFunc twice for a code reason too:** the `GL_LIST_BUTTON` prologue branch (`0x14012f238`) writes the child index and calls GUI_ClickFunc recursively on the child [analysis].

## "Editor array" helpers are STL [code]
`diffArrayDivBy24` (`0x1400530e0`) is `(end - begin) / 0x18` and `multElementsBy24` (`0x1400188e0`) is `begin + index * 0x18`: `std::vector::size()` / `operator[]` for **0x18-byte elements** (Link, and also the 0x18-byte battle creature list records), not editor-specific. Renamed `Vec24_Size` / `Vec24_At`. `FUN_14012a4b0` is the `vector<Link>` copy constructor, `FUN_140129f40` a bidirectional iterator advance, and the three `push_back` helpers are `0x140165a00` (8-byte elements), `0x1401659c0` (Link) and `0x140165940` (0x58-byte deck entries, `DAT_143a15930`). The `0x140129f70..0x14012a590` family is `std::map`/`_Tree` insert machinery [analysis].

## Functions identified and renamed (old names are in the Ghidra plate comments)
| Address | Name | What it does |
|---|---|---|
| `0x1402d8ee0` | `hotseatPrecombatOk` [code] | the hot-seat/PvP `PRECOMBAT_OK` twin (`DAT_147fc6f81 != 0`): four player slots, no enemy scan, no `Map.seria`/`Editor.seria` fallback, never reads the ammo globals `DAT_143a119d4/d8`, so `EDC_TEST_AMMO*` does nothing in hot-seat |
| `0x1401404b0` | `ClickFunc_ListMiniDispatch` [code] | `GL_LIST_MINI` handler for `ED_PROP_ELOGICS` (remove element from the editor array `+0x4f0`), `ED_IMAGE_SPRITES`, `ED_SUB_LIST` |
| `0x140264f20` | `Shipworks_CommitDesignAsControlledShip` [code] | makes the edited design the controlled ship (`SAVE_DESIGN_OK`, `SAVE_DESIGN_CANCEL`, `ED_SHPWRK_EXIT`); twin `0x140265070` also checks the ship's repair cards (`+0x19b8`) [analysis] |
| `0x1401c32b0` | `Gui_CreateConfirmDialog` [code] | one builder for every confirmation: `<name>_BLACK` shade, `<name>_PNL`, `<name>_TXT`, `<name>_YES` and a second button; clicks are handled by the `*_YES` / `*_NO` branches |
| `0x1402213b0` | `Ship_IsAliveWithThrust` [code] | **true** iff TWR (`ship+0x1604`) is non-zero and the driver state `+0xbdc` is neither 6 (removed/dead) nor 7 (alarm). **The workspace page says "ready only for states 6 or 7"; the disassembly (`SUB EAX,6; CMP EAX,1; JBE` returns false) is the opposite.** Used by `ED_SHPWRK_EXIT`: false shows the exit confirmation |
| `0x1400a61f0` | `Escadra_IsPlayerSide` [code] | `0.0 < fleet->vtable[0x178]()`; `MAP_ESCADRA` and `MAP_CRAFT` use it, so only your own fleets can be moved |
| `0x140251fd0` | `MapUi_SelectFleet` [analysis] | "this fleet is now selected": thrust slider `1 - fleet+0x464`, radar buttons from `+0x42c/+0x444`, jammer `+0x180`, sector `+0x450`; fleets with `+0x46c != 0` are refused |
| `0x1400ba3a0` | `Profile_SubtractCash` [code] | `*(int*)(profile+0x2a8+index*4) = max(0, cash - amount)` |
| `0x1402923f0` | `Profile_GetCaptainHirePrice` [code formula; role analysis] | `((int)(20000 * 1.5^(L-2) - 1) / 500 + 1) * 500` with `L = *(int*)(profile+0x5e0)` |
| `0x1402924d0` | `Profile_GetFirstPlayerCreature` [code] | `*(profile+0x50)`, slot 0 of `Profile_GetPlayerCreature` |
| `0x14020c010` | `Editor_GenerateSlots` [code] | slot-grid generator: category 0 FERMA / 1 ROTOR (grid), 2 MODUL (sets `part+0x1c0 |= 0x20000000000`), 3 ROTATION, 4 BUILDING; unit 3.571425 (25/7); slot ids 5, 0x8a (138), 0x92 (146), 0x18a (394), 0x19a (410), 0x449 (1097), 0x451 (1105) |
| `0x1402016d0` | `Editor_GenerateMesh` [code] | `ED_MESH_*` tail: MODUL `a*0.707*3.571425-0.05`, BOX `a*0.707/7`, CIRCLE `a*0.5/7` with `(int)b` vertices, then `handleBodyMesh_` |

## Facts worth keeping [analysis unless marked]
* **Difficulty is two bytes on the Profile [code, `PRESELECT_HARD` writes at `0x1401373ec`, `0x140137498`, `0x140137559`]:** `Profile+0x164` = easy flag, `+0x165` = hard flag (normal 0/0, easy 1/0, hard 0/1). This answers the long-open "what is `Profile +0x164`" of the AI-ammo spawner chain ([AI tick patch sites](../docs/findings/ai/ai-tick-patch-sites.md), STATUS): it is the difficulty byte, not an unknown. `PRESELECT_HARD` cycles the three states.
* **Spasm codes:** `part+0x370` is the saved vector `m_spasmcode` (serializer key at `0x140353410`, read [code]); the editor buttons edit it: `ED_PROP_LEFTTHRUST` {100, 0x66}, `ED_PROP_RIGHTTHRUST` {0x65, 0x67}, `ED_PROP_LEG` {400, 0x19a} (and toggles logic `+0x3c4` 400/0), `ED_PROP_CANNON_01/02` {200, 0xd2} (logic 200/0xd2). This matches the bank pairs {100,102} = bank 1 and {101,103} = bank 2 of [player thrust and heat](../docs/findings/physics/player-thrust-keys-and-engine-heat.md).
* **Intel:** `Profile+0x364` is the saved `m_intel_data` (key at `0x14035ee70`, read [code]), the intel-point counter spent at the intel terminal (costs 3/2/1).
* **Editor flag bits:** `part+0x1f0` low 12 bits = layers `ED_PROP_LAYER1..12`; `part+0x9b0` bits 0..3 = floor `ON/AUX/SUP/EXTRA`; `part+0x1c0` `0x1801` = cannon marker; slot element `+0xc00` = type bitmask (bits 0..11 = `ED_SLOTS_TYPE1..12`, `0x200000` M, `0x400000` S); `part+0x3c8` generic logic flag; `part+0x7b0` leg marker. Complete tables: `editor-flags.md` in the workspace.
* **Map move:** `MAP_MAP/LOCATION/ESCADRA/CRAFT/MISSILE` write `PLAYER_ESCADRA+0x2d0` (target position), `+0x2d8` (target Link), `+0x461 = 1`, `+0x368 = 9000.0f`, `+0x464 = 1.0f`, then press `MAPMODE_THRUST_SLIDER`; `UpdateStrategicFleet` consumes them (move start `0x1401131a5..0x1401131c3`, clears at `0x140112dae`, `0x140112de7`, `0x1401133b2`).
* **Economy:** `BUY_BUY` (`0x140138564`): `delta = slider - owned`, price `*(int*)(ammo+0x170)`, `Profile_SubtractCash(profile, price*delta, 0)`; `FUEL_BUY_SLIDER` compares `[gui+0xc0c]` with `CURRENT_LOCATION+0x274`. Sell ship `SELL_YES` -> `sellShipButton` `0x140252270`.
* **Shipworks:** fast-repair cards are the vector at `ship+0x19b8`, count `+0x19c0`, capped at 4 by `SAVE_DESIGN_OK`.
* **Open (the workspace's own list):** the editor object behind `Editor_GetLastSelectedNodeA` (`+0x4f0`, `+0x8c8` arrays), the element layout of `Profile+0x560` (missile inventory), the group object at `creature+0x158` used by the hot-seat path, the several meanings of `DAT_147fc6fc4`, whether the `MAP_*` move behaves identically for every fleet type (needs a live map test).

## Second pass 2026-10-26 (items that were "not applied" on the first pass)
| Address | Name | Verified by decompile |
|---|---|---|
| `0x140265070` | `Shipworks_ExitCheckRepairCards` | with no repair-card match it calls `saveEditorDesigns_`, otherwise the commit body of `0x140264f20` |
| `0x1401ecb10` | `BuildQuitMenu(mode)` | **more than the workspace says:** when the current level is `Profiles.seria` it saves `Libraries/OL.seria` and sets the exit flag `DAT_143a11901` (the real application exit); otherwise builds the quit menu. **`QUIT_SAVEGAME` is offered only when `Profile+0x164 != 0` (the easy byte) and `DAT_147fc6fca == 0`**, so the in-game Save button exists only on the easy setting |
| `0x1401f7d50` | `BuildSkirmishSlotScreen` | skirmish slot list over `DAT_147fc6880`: `TITLE_SLOT_SKIRMISH`, name, score (`profile+0x1cc`), progress (`floor(profile+0x118*100)`), delete button, `TITLE_BACK` |
| `0x1401d3500` | `BuildCampaignSlotScreen` | **by analogy only** (same callee set, workspace role); body not read |
| `0x140292ab0` | `Profile_GetActive(skirmish, cached)` | list (`ProfileListStart` / `DAT_147fc6880`) entry at `ProfileNumber`; cache `DAT_147fc6870` |
| `0x14028b400`, `0x14028b3c0` | `Profile_FreeCaptainsEmplaceBack`, `_PushBack` | append a 0x50-byte record to the vector at `Profile+0x5c0` (record type unknown; hire-captain and hot-seat sale use it) |
| `0x140252270` | `sellShipButton?` (plate only) | mode 0 credits `GetValue*count*condition` to `Profile+0x2a8`; mode != 0 goes through `TransferShopItemToPlayer` into the city shop (`CURRENT_LOCATION+0x348`) |

* **A false lead in the workspace:** names such as `rep_1401f80a0_...` carry the **1.151 address**; the workspace read `0x1401f80a0` as a 1.163 function ("profile-delete helper"). In 1.163 that address is an instruction inside `BuildSkirmishSlotScreen`. Do not resolve a `rep_XXXX` name by address in the 1.163 program.
* Global comments (EOL) were added at `0x147fc6fca` (message-panel byte), `0x147fc6880` (skirmish profile list), `0x143a11901` (exit flag), `0x147fc6f81` (hot-seat flag), `0x143a15930` (deck vector). Globals are commented, not renamed (the name checker rejects our style).
* **Still only in the workspace, not applied to Ghidra:** the per-branch pages on map modes, radio and dialog (`RADIO_AUTO` bearing scan, `DIALOG_ANS` split on `|`), cards/notes/loot, intel terminal costs, the ammo selector (`gui+0xc00/0xc04/0xc08` -> `gun+0x850/+0x854`), `EDC_*` test controls, options and the editor flag tables, and the `LoadPlaneLoadouts` table (`0x1401af830`: two craft types `CRAFT_LA29`, `CRAFT_T7` and ten loadouts hardcoded; the function is already named in Ghidra). They describe branch behaviour of the 62 KB function; each is a candidate for an end-of-line comment inside `GUI_ClickFunc` once a branch is needed, which was not done in bulk because the comments would sit in a function the decompiler already shows in full.
## Current guidance

> Historical analysis, not a current API contract. See [current calling rules](calling-guide.md).

## Update 2026-12-22: `ED_PROP_*` toggle buttons verified

The seven `EDIT -> PROPERTIES` toggle buttons are now fully read in 1.163; see [editor-prop-buttons.md](editor-prop-buttons.md). Corrections to the earlier "Spasm codes" bullet above:

* `ED_PROP_LEFTTHRUST` / `ED_PROP_RIGHTTHRUST` toggle `{100,102}` / `{101,103}` (remove both if either is present; append both otherwise).
* `ED_PROP_LEG` toggles `{400,410}` and also writes `+0x7b0` (`is_leg`) 1/0, `+0x3c4` (`m_logic`) 400/0, `+0x3c8` (`m_logic_active`) 1/0; checked requires all four.
* `ED_PROP_CANNON_01` and `ED_PROP_CANNON_02` are **identical duplicates**: both toggle `{200,210}` and OR/XOR `+0x1c0` (`m_meta`) with `0x1801`; they never touch `m_logic`. Code 210 (`0xd2`) has no handler in `Part_HandleCommand` (no side effect); the "same handler, gated" note in the old review record is wrong. `0x1801` is only read as a full mask in `Body_DieExplode` (GUN_MSG death message).
* `ED_PROP_MISSILE` and `ED_PROP_EVAC` are **dead buttons**: the builder creates them, but no compare in `GUI_ClickFunc` or `setupPropsSecondaryMapModes` references their identifiers; clicks do nothing and checked state never updates.
