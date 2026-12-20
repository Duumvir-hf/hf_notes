# Skirmish / PVP modes: EditorSkirmish, CombatSkirmish, City_generatedSkirmish (1.163)

Status: read-only research complete for phases 1-2 (2026-12-19). All addresses are 1.163
`Highfleet.exe.unpacked.exe` (Ghidra program `Highfleet.exe.unpacked.exe`, base `140000000`).
1.151 has no skirmish strings/scripts (`version-differences.md`). Raw PE + data files: test
install `163 Highfleet/`.

## 1. Quick answer

* **`EditorSkirmish.seria` / `SCR_EDITOR_SKIRMISH` is NOT a level editor, and not a separate
  editor mode.** It is the skirmish **shipworks / buy-ships** screen: the same `Editor.cpp`
  in-campaign ship editor path (`0x1400beea0(inMenu=0, reset_view=1, constructor=0)` =
  `ED_SHPWRK_*` panel) running on the skirmish profile (`SavesSkirmish/`). It never edits level
  objects or saves levels.
* **`CombatSkirmish.seria` / `CombatSkirmishPVP.seria`** are empty arena shells (1500x2000
  bounds, no bodies/terrain keys). `SCR_COMBAT_SKIRMISH` generates ground in code like
  `SCR_COMBAT` and reuses the campaign combat setup/tick/return functions; `SCR_COMBAT_SKIRMISH_PVP`
  has its own 4-player setup/tick/return and its own pre-combat screen (`0x1402d7620`).
* **`City_generatedSkirmish.seria` / `SCR_CITY_GENERATED_SKIRMISH`** is the skirmish landing /
  city hub between waves (generated city landscape, `LANDING_COUNT`, `NOT_ENOUGH_FUEL`,
  `build_hydro/factory/telecom_*` props), not an editor.
* **`Combat_test.seria` / `SCR_COMBAT_TEST` is a legacy shell**: no code references the file name
  `Combat_test.seria` at all in 1.163 (only the script string `SCR_COMBAT_TEST` at `0x140375a30`,
  branch `0x1402c4848`; same dead-ish branch existed in 1.151). The editor's "test flight" is
  `EDC_TEST_FIGHT`, which loads `Combat.seria` (`SCR_COMBAT`), not `Combat_test.seria`.
* Custom level objects would live in a level `.seria` as `Body` children of `m_world`
  (`LEVEL_ROOT`) — see `Combat_modded.seria` below. Skirmish's own level files store none.

## 2. Level files, scripts, flags

`SetSkirmishFlagsFromLevelName` `0x1402db350` (std::string arg): compares the **file name** to
literal names (length + bytes) and sets two global bytes:

| file name | 0x147fc6f80 (skirmish profile) | 0x147fc6f81 (PVP/hot-seat) |
|---|---|---|
| `EditorSkirmish.seria` (len 20) | 1 | 0 |
| `CombatSkirmish.seria` (len 20) | 1 | 0 |
| `PreselectSkirmish.seria` (len 23) | 1 | 0 |
| `City_generatedSkirmish.seria` (len 28) | 1 | 0 |
| `CombatSkirmishPVP.seria` (len 23) | 0 | 1 |
| `PreselectSkirmishPVP.seria` (len 26) | 0 | 1 |
| anything else | 0 | 0 |

So **PVP levels do not set `0x147fc6f80`**; the PVP preselect level only sets `0x147fc6f81`.
`0x147fc6f80` switches `Get_Profile_()` / profile saving to the skirmish profile list
(`SavesSkirmish/Profile_1..3`, list `0x147fc6880`, see `Profile_BuildSavePath` `0x1402924d0`
string `SavesSkirmish/Profile_` `0x140374a38`, `CreateUserSpaceFiles` `0x140228b03` creates the
three dirs, `Profile_DeleteAndSave` `0x140214030` takes `flag2` = use skirmish list).
`0x147fc6f81` selects hot-seat / multi-profile handling: `PRECOMBAT_OK` split, `PRESELECT_NPLAYERS`
minimum 2, etc.

`Profile` skirmish fields (registered in `Profile_RegisterProperties` `0x140297a60`):

| offset | property | use |
|---|---|---|
| `+0x584` | `mapSkySeed` | |
| `+0x5d8` | `skirmishLevel` | battle counter; incremented in `CombatSkirmish` state 3 / PVP state 3 |
| `+0x5dc` | `nextSkirmishEscadraLevel` | SP: `++`, then `Fleet_CreateRandomEscadraForSlot(newValue)` |
| `+0x5e0` | `totalCaptains` | incremented when hiring in skirmish shipworks |
| `+0xa8` | (unregistered raw int) player count | `PRESELECT_NPLAYERS` cycles 1..4; PVP forces min 2; PVP preselect loops players until `[0x147fc73a0] >= profile+0xa8` |
| `+0x118` | progress (float) | `< 0` (fresh, `-1.0` set by `Profile_DeleteAndSave`) vs `>= 0` chooses Title skirmish transitions |
| `+0x1f8..0x200` | profile fleets vector | skirmish fleets are stored in the profile `escadras` vector; `+0x2a8` gets `[0x147fc6fc0]` added after a skirmish win |

`skirmishAADs` is registered on **Escadra** (`Escadra_RegisterProperties` `0x140100b88`), not
the profile. `SavesSkirmish/Profile_1..3/profile.seria` on the test install are 63-65 B minimal
profiles (`m_code=515 m_name=September/October/November`).

## 3. Scene_UpdateLevelScript branch map (1.163)

Function `0x1402ac970` (body `..0x1402c75c9`). Branch test = address of `LEA RDX,[SCR_*]`:

`SCR_EMPTY 0x1402aca5a`, `SCR_START 0x1402aca95`, `SCR_TITLE 0x1402acac1`,
`SCR_INTERMEDIA_01 0x1402ade9c`, `_02 0x1402aec34`, `_03 0x1402b02d7`, `SCR_HALL 0x1402b0f40`,
`SCR_PRESELECT 0x1402b1980`, **`SCR_PRESELECT_SKIRMISH 0x1402b1f08`**,
**`SCR_PRESELECT_SKIRMISH_PVP 0x1402b2374`**, `SCR_REINFORCE 0x1402b291a`,
`SCR_EDITOR 0x1402b36ec`, **`SCR_EDITOR_SKIRMISH 0x1402b3764`**, `SCR_EDITOR_EXTENDED 0x1402b38b0`,
`SCR_MAP 0x1402b3a25`, `SCR_LEVEL_EDIT 0x1402bbc26`, `SCR_EMPTYWORLD 0x1402bbcf3`,
`SCR_BUILDER 0x1402bbd41`, `SCR_CITY_GENERATED 0x1402bc162`,
**`SCR_CITY_GENERATED_SKIRMISH 0x1402bfdc0`**, `SCR_RUINS 0x1402c1f4b`, `SCR_COMBAT 0x1402c24d9`,
**`SCR_COMBAT_SKIRMISH 0x1402c3c78`**, **`SCR_COMBAT_SKIRMISH_PVP 0x1402c44c4`**,
`SCR_COMBAT_TEST 0x1402c4848`, `SCR_MISSILE 0x1402c4baf`, `SCR_CRAFTS_VS_MISSILE 0x1402c510c`,
`SCR_BOMBERS 0x1402c52ee`, `SCR_CRAFTS_VS_CRAFTS 0x1402c5890`, `SCR_CREDITS 0x1402c5a86`.

State dispatch tables read from `.rdata` (byte index table -> dword offset table):
* TITLE: dwords `0x1402c75cc`, bytes `0x1402c7608`, 0..0x32.
* CITY_GENERATED: dwords `0x1402c77ac`, bytes `0x1402c77dc`.
* CITY_GENERATED_SKIRMISH: dwords `0x1402c7844`, bytes `0x1402c7874`, states 0..0x64.
* COMBAT_SKIRMISH: dwords `0x1402c78dc`, bytes `0x1402c78f8`, states 0..0x64.
* COMBAT_SKIRMISH_PVP: dwords `0x1402c7960`, bytes `0x1402c797c`, states 0..0x64.

Common state variable is `[0x147fc6fc4]`; `0x1402c755c` = `INC [0x147fc6fc4]` + return.
`0x1402220d0(&0x143faa5d8,0,0)` is called at every skirmish/combat scene entry (same as
`SCR_COMBAT` / `SCR_COMBAT_TEST`).

## 4. Entry flow

### Title -> skirmish slot -> preselect

* `TITLE_SKIRMISH` click `GUI_ClickFunc 0x140131648` -> `Gui_BuildSkirmishSlotScreen`
  `0x1401f7d50` (profiles from skirmish list `0x147fc6880`; strings `TITLE_SLOT_SKIRMISH`,
  `TITLE_DELETE_SKIRMISH`, `TITLE_LOAD_NAME_SKIRMISH`, `TITLE_LOAD_SCORES_SKIRMISH`,
  `TITLE_SQUARE_SKIRMISH`).
* `TITLE_SKIRMISH_PVP` click `0x1401316bf`: `AssignProfileNumberAndContainer(slot, 1)`
  (`0x1402a7b50`), `[0x147fc6fc4]=0x32`, `Gui_RemoveCursorTexture("TITLE")`.
* `TITLE_SLOT_SKIRMISH` click `0x140131847`: `AssignProfileNumberAndContainer(slot,1)`,
  `Profile_GetActive` (`0x140292ab0`); if `0 > profile+0x118` (fresh) Title state **30**
  (`0x1402add50`) else state **40** (`0x1402adda9`).
  * Title state 30: `[0x147fc6f80]=1`, `Scene_ExitToHall(0)` `0x14024c8e0` -> because
    `g_useSkirmishProfile` -> queues `PreselectSkirmish.seria`.
  * Title state 40: `[0x147fc6f80]=1`, `Scene_LoadMapSeria(NULL)` `0x140224ec0` -> skirmish
    branch clears/relinks fleets (`0x143a158e0`, `0x143a159c0`), queues
    `EditorSkirmish.seria` (`same function 0x140225136`), `MapUi_SelectFleet` for every profile
    fleet with `vtable+0x178 > 0`.
  * Title state 50 (`0x1402addff`, from `TITLE_SKIRMISH_PVP`): `[0x147fc6f81]=1`,
    `Scene_ExitToHall(0)`; the `0x147fc6f81` branch of `Scene_ExitToHall` (which checks the
    cached/hotseat flag; Ghidra calls it `g_useCachedProfile`) queues
    `PreselectSkirmishPVP.seria` directly (`0x14024ca0b/0x14024c97d`, also calls
    `SetSkirmishFlagsFromLevelName("PreselectSkirmishPVP.seria")`).
* `Scene_LoadMapSeria(char* suffix)` `0x140224ec0`: clears scene, `Profile_Load` with profile
  path+suffix; clamps localization tables; if `g_useSkirmishProfile == 0` queues `Map.seria` and
  builds location neighbor links; else clears ship link vectors and queues
  `EditorSkirmish.seria` (`0x140225136`) and selects fleets. (Called with NULL from Title state 40.)

### PreselectSkirmish / PreselectSkirmishPVP

`SCR_PRESELECT_SKIRMISH` (`0x1402b1f08..0x1402b2374`) and
`SCR_PRESELECT_SKIRMISH_PVP` (`0x1402b2374..0x1402b291a`) are a two-step state machine wrapping
the **same** ship-card screen `Preselect_BuildShipCardScreen 0x1401c0dc0`:

| state | SP addr | PVP addr | behavior |
|---|---|---|---|
| 0 | `0x1402b2249` | `0x1402b2749` | `List_InitSentinel`/`Fleet_RebuildShipListByValue` + `List_CopyCircular` on design list, `Preselect_BuildShipCardScreen(list)`; tooltip `PRESELECT`/`cursor_main`, sound `Track66`, `env_construction_01`, blackout overlay `0x140213fc0`; state=1 |
| 1 | `0x1402b1d09` (shared tail in SCR_PRESELECT branch) | same | tick |
| 100 | `0x1402b219e` | `0x1402b26a4` | triggered by `PRESELECT_DONE` (`GUI_ClickFunc 0x140137356` writes `0x64` unless script is `SCR_EDITOR_SKIRMISH`); `Gui_FindElements("PRESELECT_DECK")`; for each element `[elem+0xbc0]` -> `Node_GetFirstChildOwner` -> push creature into a vector; state=200 |
| 200 | `0x1402b1f48` | `0x1402b23b4` | blackout overlay check `0x1402130b0(0x46, 0xff000000, ...)`; re-read `PRESELECT_DECK` names (`creature+0xa90`); `Fleet_CreateEscadraFromShips(names, side, role=0, pos=0, name="MARK" 0x14035a4c8, morale=0)`; `Escadra_RebuildMembersFromTemplates` `0x1400f9460`; `[esc+0x52c]=0`; `Escadra_BurnFuelAcrossMissiles` `0x140111cc0`; `Escadra_DistributeFuel` `0x1400ea980` (double const `0x140375ac8` = 5,000,000); `Escadra_RemoveCrewPointsProportionally` `0x140104ae0` + `Escadra_DistributeCrewPoints` `0x1400ea840`; insert into profile fleets `[profile+0x1f8]`; `MapUi_SelectFleet` `0x140251fd0`; every creature `+0x1a20 = 10.0f`; `[0x143a11918]=1`; `Profile_InitScreenshotFolder(0)`; `[0x147fc6fb5]=0`; clear 4 vectors; queue next level |

Differences:
* **SP**: side `1.0f`; insert fleet in profile with `0x1402ac7f0` (Array_Insert8) when
  `0x147fc6f80`; queues **`CombatSkirmish.seria`**.
* **PVP** state 200: side = `+1.0f` when profile fleet vector is empty, else `-1.0f`; push with
  `Vector8_PushBackRealloc` `0x14004af00`; increments player counter `[0x147fc73a0]`; if
  `[0x147fc73a0] < profile+0xa8` destroys `PRESELECT_NPLAYERS` + `PRESELECT_DECK` GUI
  (`FindGuiElement("PRESELECT_NPLAYERS")`, `Gui_DestroyElementsByName("PRESELECT_DECK")`),
  sets state=1 for the next player's pick; else queues **`CombatSkirmishPVP.seria`**.
  If `Fleet_CreateEscadraFromShips` returns null in either mode: queues `Title.seria`.

`PRESELECT_NPLAYERS` click `GUI_ClickFunc 0x140137671`: `[profile+0xa8]++`, >4 wraps to 1 (or 2 when
`0x147fc6f81` set), writes back and formats the label (`0x140365170`).

`Preselect_BuildShipCardScreen 0x1401c0dc0` (builds `PRESELECT_*` widgets, calls
`displayShipCards(...,"PRESELECT_CARD",...)`, filters cards on `m_tele_price != 0`):
* when `g_useSkirmishProfile`: rebuilds captain entries up to `Captain_GetMaxIndex(profile)`
  (`0x140005e70`-family; list `0x143a15930..`), adds `PRESELECT_MAX_WEIGHT`.
* `PRESELECT_HARD` not built when script is `SCR_EDITOR_SKIRMISH` or `SCR_PRESELECT_SKIRMISH_PVP`.
* `PRESELECT_NPLAYERS` only built for `SCR_PRESELECT_SKIRMISH(.PVP)`.
* `PRESELECT_RANGE` skipped for `SCR_EDITOR_SKIRMISH` and `SCR_PRESELECT_SKIRMISH`.
* when script is `SCR_EDITOR_SKIRMISH`, `PRESELECT_BACK` and `PRESELECT_SELECTED` get
  `focusable (+0xa38) = 1`; in the other modes they are not focusable. (`+0xa38` is the GUI
  focusable byte, `02-map-gui-lifecycle.md`.)
* `PRESELECT_DONE` (normal modes): `GUI_ClickFunc 0x140137335` compares the current script name to
  `SCR_EDITOR_SKIRMISH`; equal -> `0x1401bc6b0` (*Battle_ApplySurvivorState*), not state 100;
  else writes `[0x147fc6fc4]=0x64` -> state 100.
* `PRESELECT_BACK`: `Gui_HasPreselectBack` `0x1402212a0` (used by `mainMap` / `Scene` in
  `SCR_PRESELECT` at `0x1402b2d50`).

## 5. EditorSkirmish (`SCR_EDITOR_SKIRMISH`) — skirmish shipworks

Branch `0x1402b3764..0x1402b38b0` (between `SCR_EDITOR` and `SCR_EDITOR_EXTENDED`). Only state
0 runs; any other `[0x147fc6fc4]` value returns immediately (`0x1402b378b CMP [fc4],R12D`).

State 0 (`0x1402b3798..0x1402b3893`):
1. `[0x143a119d0] = float 0x1403605c0` (= 9.0, same as SCR_EDITOR).
2. Walks `PLAYER_ESCADRA` `0x143a13eb0` children (`[+0x100]` list) with
   `Node_GetFirstChildOwner` `0x14021b070` / `Node_IsEvacPod` `0x140074080`: picks the first
   node whose owner is not an evacuation pod (skips state-0/empty-master/`MDL_EVAC` pods).
3. If none found (`0x1402b3893`): `Profile_DeleteAndSave(flag1=1, index=-1, flag2=0)`
   `0x140214030` -> **campaign** profile list (`flag2=0`), then `Gui_BuildQuitMenu(2)`
   `0x1401ecb10` (`QUIT_TITLE_NO_ASK`). (The `flag2=0` looks like a vanilla bug for a skirmish
   profile; not changed.)
4. If a ship is found:
   * `Profile_InitScreenshotFolder(0)` `0x14024d790`; `[0x147fc6fb7]=0`;
   * **`0x1400beea0(ECX=0, DL=1, R8B=0)`** = editor entry with **`inMenu=0`, `reset_view=1`,
     `constructor_mode (0x1403ef36a)=0`** — exactly the in-campaign shipworks mode from
     `City_EnterShipworks` `0x140210b7c` (loads `Libraries/parts.seria` via `0x1400d09a0`,
     builds palette `0x1400d0ac0` + `ED_SHPWRK_*` panel `0x1400c2550`, **not** the `EDC_*`
     regular-editor panels and **not** the `ED_*` extended-editor panels).
   * `Creature_SpawnFromTemplate(node, &0x1403c1430, 0, 0)` `0x1402672c0` (position `(10000,0)`);
     `Profile_SetPlayerShip` `0x1402a7e20`; `Thunk_RebuildNodeFromCreature` `0x1402410b0`;
     `Editor_StartTestGame(&0x1403bd570)` `0x1400da8b0` (creates `HistoryDesign` from the
     player ship, copies `PLAYER_ESCADRA->inventory` and current trade/location node into the
     editor state, sets cash = profile cash); `Sound_FreeFlaggedAudio` `0x140268a10`;
     `Shipworks_BuildResultCards` `0x1400dd0d0(profile)`; `List_ClearFreePayloads`; `Trail_ClearAll`.
   * So the screen is the native shipworks editor operating on the skirmish fleet/profile.

How the level is entered (file name `EditorSkirmish.seria` refs: `Scene_LoadMapSeria`
`0x140225136`; `Scene_UpdateLevelScript` `0x1402c0423`, `0x1402c1205`, `0x1402c1e11`,
`0x1402c1e98`, `0x1402c448e`; `SetSkirmishFlagsFromLevelName` name check):

* Title state 40 (in-progress skirmish profile, `progress >= 0`) -> `Scene_LoadMapSeria(NULL)`
  -> `EditorSkirmish.seria` (continuing a saved run opens shipworks).
* `CombatSkirmish` state 3 (battle end, `0x1402c4473/0x1402c4484`): if no surviving ship passes
  the landing-health test -> `EditorSkirmish.seria` (rebuild/buy; instead of landing in city).
* `City_generatedSkirmish` state 0 (`0x1402c0421`): if no ship has `m_landing (+0xb6d) != 0`
  (and fd4==0) -> `EditorSkirmish.seria`.
* `City_generatedSkirmish` state 5 (`0x1402c1200`): fade + `env_ship_down`, `LANDING_COUNT++`,
  then load `EditorSkirmish.seria` and set byte `[0x143a33c80]=1`.
* state 10 (`0x1402c1e11`): after overlay, if first fleet in `0x143a158e0` exists and
  `[fleet+0x108] != 0` -> `EditorSkirmish.seria`; else `Profile_DeleteAndSave(0,
  [0x147fc6878], flag2=1)` + `Gui_BuildQuitMenu(2)`.
* state 11 (`0x1402c1e98`): same as state 5 (fade -> `EditorSkirmish.seria`, set
  `[0x143a33c80]=1`). No writer of state 11 inside this branch was found (table/dispatch only).
* On a fresh profile: Title state 30 -> `PreselectSkirmish.seria` (not EditorSkirmish).

Leaving / next wave in skirmish:
* `City_EnterShipworks` `0x140211220`: if `g_useSkirmishProfile`:
  `Profile_InitScreenshotFolder(0)`, `[0x147fc6fb5]=0`, clear vectors `0x143a159c0`,
  `0x143a158b0`, `0x143a158e0`, `0x143a13de8`, then **`Scene_RequestLevelLoad("CombatSkirmish.seria",1,0)`**
  (`0x14021133a`). In campaign mode it enters shipworks / checks constructor mode
  (`CMP 0x1403ef36a`), queues Title.seria in menu mode.
  Callers: `GUI_ClickFunc` `0x140139c32` (click `ED_SHPWRK_EXIT` when the clicked record is
  `ED_SHPWRK_EXIT` -> `City_EnterShipworks`; otherwise `Shipworks_CommitDesignAsControlledShip`
  `0x140264f20`), `0x14013e09b` (`EDITOR_EXIT_YES` -> remove `EDITOR_EXIT` + City_EnterShipworks),
  `Editor_HandleEscapeKey` `0x14018a4d5`.
* `ED_SHPWRK_LAND` click (`GUI_ClickFunc 0x1401388cf..`) is the in-editor land button: checks
  `0x140161aa0`/`0x14007a6a0`, calls `0x14020ef30`/`0x140005e70`, `0x1400d2260` cleanup, sets
  the player ship `m_landing(+0xb6d)=1`, `m_incity(+0xb6c)=0`, `+0xa84/+0xa88=0`, `+0xb60=1.0`,
  `[0x143a11923]=1`, `0x140263540(+0xa70)`. It does not itself load a level.
* Skirmish shipworks shop labels (in `Shipworks_BuildShopScreen` `0x1400c2550`, gated on
  `0x147fc6f80` at `0x1400c37f4`): `SKIRMISH_BUY_SHIPS` `0x14035c6a0` / sub-element
  `ED_SHPWRK_BUY_SHIPS` `0x14035c6b8`, `SKIRMISH_HIRE_CAPTAIN` `0x14035c6d0` / element
  `ED_SHPWRK_HIRE_CAPTAIN` `0x14035c6e8`; buttons placed around `0x1400c38b7`, `0x1400c39f3`.
  The hire-captain element gets `focusable(+0xa38)=1` (`0x1400c3944`).
* `ED_SHPWRK_BUY_SHIPS` click `GUI_ClickFunc 0x14013896c`: rebuilds the design list
  (`0x1400a16d0`/`0x140216f00`/`0x140216e70`), `Gui_FindElements` key `0x14035dac4`, saves
  camera/bounds globals, calls **`Preselect_BuildShipCardScreen(list)` at `0x140138b6c`** — the
  same card screen as skirmish preselect, now inside `SCR_EDITOR_SKIRMISH` (no BACK focus,
  DONE routes to `0x1401bc6b0`).
* `ED_SHPWRK_HIRE_CAPTAIN` click `0x140138b8d`: captain hire dialog (`SKIRMISH_HIRE_CAPTAIN_TEXT`
  `0x140365290`, `HIRE_CAPTAIN` `0x1403652b0`, yes/no `0x1403652c0`/`0x1403652d8`, text built
  from gold/profile `0x1402923f0`); on hire `0x140138d8b..` calls `0x1400ba3a0`, `0x14028b400`,
  `INC [profile+0x5e0]` (`totalCaptains`) and destroys the dialog.
* Other `ED_SHPWRK_*` handlers around `0x1401382c0..0x140138840` (e.g. `RETRY_YES/CANCEL_LANDING`,
  `QUIT_CANCEL_LANDING`) are shared battle/landing UI: `RETRY_YES 0x1401382f9` sets
  `[0x147fc6fb7]=1` and reloads location city; `QUIT_CANCEL_LANDING` clears `m_landing` on
  every fleet ship and reloads current city generated level.

EditorSkirmish vs regular/extended editor (answers):
* shares `Editor.cpp`, `0x1400beea0`, libraries (`parts.seria`), GUI widget system, and the
  same `Preselect_BuildShipCardScreen` / `displayShipCards`;
* **profile**: writes/reads the skirmish profile (`0x147fc6f80=1`, `SavesSkirmish/`), not the
  campaign slot; campaign `ProfileNumber`/`ProfileListStart` is only touched by the failure bug
  above;
* **parts/stats**: uses `Libraries/parts.seria` + `Libraries/OL.seria` like all shipworks;
  no separate skirmish part table;
* **captain/ship-buy**: skirmish variants `SKIRMISH_BUY_SHIPS`,
  `SKIRMISH_HIRE_CAPTAIN`, profile `totalCaptains`/captain list in
  `Preselect_BuildShipCardScreen`;
* **not a map/level authoring mode**: no level objects, no `APP::SaveLevel`; no `SaveVolume`
  into `Data/Levels`; only normal shipworks ship save.

## 6. CombatSkirmish / CombatSkirmishPVP

### Common setup / shared code

* Shared state/combat block entry `0x1402c31b0` (inside SCR_COMBAT branch):
  `[0x143a119a4]=3`, bounds `[0x1403c11cc]/[0x1403c11d0]` = 3 or 4 depending on
  `[0x147fc6fe0]`, copies `[0x1403c2bc0..]` camera/arena rect into `0x143a1c388..` and `+0x1c368..`,
  then **`SCR_COMBAT` setup `0x1402cdaf0`** (resets aircraft selector/spawn tree, deploys
  `Profile.default` ships from reserve/arcade attacker, spawns ground defences)
  and jumps to `0x1402c323c` (`[0x147fc7358] = 3.0` timer).
* SP `CombatSkirmish` state 1 calls `0x140223f60` then jumps to `0x1402c31b0`; PVP state 1 calls
  `0x1402cdfb0` (PVP setup) then jumps to `0x1402c323c` (skips SCR_COMBAT setup).
* SP state 3 and PVP state 3 both use `0x1402130b0` overlay fade; return functions
  `0x1402ce8f0` (SP `SCR_COMBAT_SKIRMISH_ReturnShips`) / `0x1402ceee0`
  (PVP `SCR_COMBAT_SKIRMISH_PVP_ReturnShips`); ticks `0x1402cc7e0`
  (`SCR_COMBAT_SKIRMISH_TickRedeploy`) / `0x1402cce70` (`SCR_COMBAT_SKIRMISH_PVP_Tick`).
* SP state 0 calls `buildSquadPrecombatScreen 0x1402d73a0(fleet, sideLinks)` — the *same*
  builder as `SCR_COMBAT` state 0 (`0x1402c3a98..0x1402c3ab1`). `PRECOMBAT_OK` click runs
  `hotseatPrecombatOk 0x1402d8ee0` when `0x147fc6f81 != 0`, else `precombatOk 0x1402d89c0`.
* PVP state 0 calls **`buildPrecombatScreen 0x1402d7620`** (the previously "never fires"
  builder): builds `PRECOMBAT_BACK/OK/LEVEL`, 4 `PRECOMBAT_PLAYER_n` columns
  (`0x147fc7430 + i*0x18` card link vectors, `0x147fc7510 + i*0x10` squad lists),
  `Precombat_BuildStatRows`, `Precombat_BuildAmmoSelectors 0x14026f990`; `PRECOMBAT_OK` ->
  `hotseatPrecombatOk 0x1402d8ee0` sorts each slot's cards, re-adds ships, frees
  `PRECOMBAT`/`TARKHAN_HELP`, clears `[0x147fc6fd3]`/`[0x147fc6fe4]`; it ignores/clears no
  `EDC_TEST_AMMO` globals (unlike `precombatOk`).

### SCR_COMBAT_SKIRMISH (`0x1402c3c78..0x1402c44c4`, dispatch `0x1402c78dc/0x1402c78f8`)

| state | handler | summary |
|---|---|---|
| 0 | `0x1402c3ccd` | sets landscape: SIZE=`float[0x14035284c]=10000`, seed=`CURRENT_LOCATION+0x2a8` or `rand(0,9999)`, L1=`loc+0x2ac` or `rand(200,800)`, HILL=`loc+0x2b0` or `rand(0,1)`, ZERO=200, CITY=`loc+0x248` or 0; `0x1402ac6f0`, `0x1402eca20`, `generateCityLandscape(1,0,L2=[0x140354700])`; if `[0x147fc6fb5]==0`: first-wave logic: `[0x147fc6fc0]=0`; iterate profile fleets, side test `Escadra vtable+0x178`: positive -> link to `0x143a158e0`, non-positive -> link to `0x143a159c0` and accumulate `[0x147fc6fc0] += int(Math_PowInt(0.87, [profile+0x5d8]) * sum(creature+0x15d0))` (value); `++[profile+0x5dc]`; `Fleet_CreateRandomEscadraForSlot(level)` `0x1401c2ba0` (random enemy fleet for slot; buckets from slot 1..16+) and append to profile fleets `0x14004af00`; loop `0x143a158e0`: `0x14007fcf0(creature,0,0)` + `0x140079c20(creature)`; `R15 = first fleet` in `0x143a158e0`; `0x14012a4b0(&local, &0x143a159c0)`; **`0x1402d73a0(R15, local)`**; `0x1401be370`; `0x140253a50`; return |
| 1 | `0x1402c4061` | if `[0x147fc6fd3]==0`: `0x140223f60`, `[0x1403c11c4]=7.000007f (0x14035ddf4)`, then `0x1402c31b0` (see above) |
| 2 | `0x1402c4088` | for every element of `0x143faa5d8` set `byte[+0xb78]`? `[RCX+0xb78]=1`; call `0x1402cc7e0`; if returns 1 exit else return |
| 3 | `0x1402c40cb` | battle end: overlay check; `[0x143a11950]=0`; count player ships (`0x143a158e0`) crew `+0x17ec` = EDI plus every `profile+0xa8` (player count) fleet's ships via `0x1402924b0`; `0x1402106a0` cleanup; `[0x143a11950] = max(0, [0x147fc7010]-[0x147fc7014]-EDI)`; iterate list `0x143a13c90`, on active (`[+0x51b0]!=0`) call `0x1402ac930(&profile+0x5c0, ...)`/`0x14005e6b0`; `[0x143a11918]=1`; `0x1402ce8f0` ReturnShips; clear `0x143a159c0`/`0x143a158e0`; if `[0x147fc7004] <= 0` -> return (lose/no result). If win: if `PLAYER_ESCADRA` exists with `[+0x108] != 0`: remove fleets with `[fleet+0x108]==0` from profile fleets (`vtable+0x48` + `0x1402ac770`); `++[profile+0x5d8]` (skirmishLevel); `[profile+0x2a8] += [0x147fc6fc0]`; push `PLAYER_ESCADRA` Link into `0x143a158e0`; loop every ship of `PLAYER_ESCADRA`: `0x14007fcf0`; compute landing-health score from `int(ship+0x169c)/int(ship+0x16a0)`, ratio of `+0x1664`/`+0x1668`, and part sums over `+0x14f8..0x1500` of `0x1400486e0(part)` weighted by `+0x128`; if score > `[0x140372260]` -> `ship+0xa84=0`, `+0xa88=0`, `+0xb6c (m_incity)=0`, `+0xb6d (m_landing)=1`, found=1. If any healthy ship: **`Scene_RequestLevelLoad("City_generatedSkirmish.seria",1,0)`** (`0x1402c4478`); else **`Scene_RequestLevelLoad("EditorSkirmish.seria",1,0)`** (`0x1402c448e`) |
| 4 | `0x1402c50e2` | `[0x147fc6fc4]=0x64` (100); exit |
| 100 | `0x1402c449f` | `[0x143a11918]=1`; `Profile_DeleteAndSave(flag1=1, index=[0x147fc6878], flag2=1)` -> resets active skirmish profile and queues `Title.seria`; exit |

### SCR_COMBAT_SKIRMISH_PVP (`0x1402c44c4..0x1402c4848`, dispatch `0x1402c7960/0x1402c797c`)

| state | handler | summary |
|---|---|---|
| 0 | `0x1402c4519` | same landscape setup/generate as SP; if `[0x147fc6fb5]==0`: iterate all profile fleets (no side filter) push links into `0x143a158e0`; `0x14007fcf0`+`0x140079c20` per creature; **`0x1402d7620` buildPrecombatScreen()**; `0x1401be370`; `0x140253a50`; return |
| 1 | `0x1402c4723` | if `fd3==0`: `0x140223f60`, `[0x1403c11c4]=7.000007f`, **`0x1402cdfb0` PVP setup**, jump `0x1402c323c` |
| 2 | `0x1402c474f` | `0x1402cce70` PVP Tick; if true exit else return |
| 3 | `0x1402c4761` | overlay check; `0x1402ceee0` PVP ReturnShips; iterate `0x143a158e0` destroy each fleet (`vtable+0x48`) and clear; `profile+0x200 = profile+0x1f8` (clears flee list without destructors); `++[profile+0x5d8]`; if `== 5` finish (`0x1402c755c`) else **`PreselectSkirmishPVP.seria`** (`0x1402c4821`) |
| 4 | `0x1402c50e2` | state=100; exit |
| 100 | `0x1402c4832` | `Scene_RequestLevelLoad("Title.seria",1,0)` |

`0x1402cdfb0` (PVP setup) = resets aircraft selector/retreat point, clears every control
slot and fills one ship per player from the spawner (per earlier sweep notes).
`0x1402cc7e0` / `0x1402cce70` ticks handle retreat point/redeploy per slot;
`0x1402ce8f0` / `0x1402ceee0` return ships/ammo/volumes to map and append results.

Note `0x147fc6fb5` is set to 0 on preselect transition and scene setup; it gates the
first-entry fleet sort/wave logic (SP) or fleet copy (PVP).

### Skirmish city: SCR_CITY_GENERATED_SKIRMISH (`0x1402bfdc0..0x1402c1f4b`)

States (dispatch `0x1402c7844/0x1402c7874`):
* **0** `0x1402bfe5c`: sets `[0x147fc6fd4]=0`; if first fleet/creature found has
  `m_landing(+0xb6d) != 0` -> `[0x147fc6fd4]=1`; else `Scene_RequestLevelLoad("EditorSkirmish.seria",1,0)`
  (`0x1402c0423`). If landing exists: sets landscape `SIZE=7000` (`0x1403605fc`), `ZERO=200`,
  seed/location, generates city landscape, `CITY_SIZE`, `0x1401ff5a0(seed)`; UI strings
  `build_hydro_01..03`, `build_factory_01`, `build_telecom_01..03` at `0x1403756a8..`;
  sounds; state=1.
* **1** `0x1402c063e`: if `[0x147fc6fd4]==0` exit; else `0x140265d80`, state=2.
* **2** `0x1402c065f`: spawn landing sequence: `0x1400f5b40` (first landing ship in first
  fleet), `Creature_SpawnFromTemplate(template, pos=(?, ZERO-100), ..., addLandingLights=1)`
  `0x1402672c0`, `Profile_SetPlayerShip`, `0x140194de0(&0x143a1c260,...)`; sets camera/landing
  setup and calls shared tail `0x1402be277` with EBX=3 -> state=3.
* **3** `0x1402c085d`: if R12 (landing ship) null or `[R12+0xbdc]==6` -> state=10,
  `0x14028b3c0(profile, R12+0x19d0)`; else approach tick using `Landscape_GroundHeightAt`
  `0x1402ee0c0`, altitude/velocity/thrust, ship state `+0xbdc=5`, `m_incity=1`, `m_landing=0`,
  `+0xa84=+0x1840`; sound throttles `0x1402c99e0(4..9)`; when landed sets creature flags;
  loop. (State 4 entry `0x1402c0da9` has no writer found in this branch; likely legacy/shared.)
* **4** `0x1402c0da9`: end-of-visit/takeoff handler: sets `+0xbdc=5`, `+0xb6c=1`, `+0xb6d=0`,
  copies centre; computes landing count / `LANDING_COUNT` (profile property `0x14036e9b8`),
  plays `env_ship_down`, camera; calls `0x1400f5b40(fleet)`:
  if non-null -> state=2 (continue landing/next visit); if null -> EBX=5 -> state=5.
* **5** `0x1402c1200`: `Scene_RequestLevelLoad("EditorSkirmish.seria",1,0)`; `[0x143a33c80]=1`.
* **6** `0x1402c121d`: city UI update strings (`NOT_ENOUGH_FUEL`, `VISITED_COUNT`,
  `JUST_VISITED` etc, `0x1403740e0/0x1403740f0`).
* **7** `0x1402c135a..0x1402c1d44`: city hub UI/actions (fuel checks, visited flags,
  `0x1401a9170` GUI lookups, strings at `0x140375798`/`0x140374200` etc, sets
  `[location+0x2ec]=1` at `0x1402c1d66`, checks `[0x143a11923]` etc).
* **10** `0x1402c1da7`: overlay; if first fleet in `0x143a158e0` non-null and
  `[fleet+0x108] != 0` -> `EditorSkirmish.seria`; else `Profile_DeleteAndSave(0,
  [0x147fc6878], flag2=1)` + `Gui_BuildQuitMenu(2)`.
* **11** `0x1402c1e5e`: overlay; load `EditorSkirmish.seria`, set `[0x143a33c80]=1` (same
  as state 5; no writer found).
* **100** `0x1402c1eb0`: cleanup `0x143a13b08` etc; no level change.

`Gui_BuildQuitMenu 0x1401ecb10`: if `[0x147fc6f80] && script == SCR_CITY_GENERATED_SKIRMISH`
shows only `QUIT_TITLE` (`0x1401ed3f0` path); otherwise campaign pause menu (`QUIT_RESTART`,
`QUIT_SAVEGAME/LOADGAME`, `QUIT_TO_EDITOR` in editor-test mode etc).

## 7. Comparison with regular editor / campaign combat flows

| | skirmish (`SCR_COMBAT_SKIRMISH(.PVP)`) | campaign combat (`SCR_COMBAT`) | editor test fight (`EDC_TEST_FIGHT`) | `SCR_COMBAT_TEST` |
|---|---|---|---|---|
| shell | `CombatSkirmish(.PVP).seria` 1500x2000, no bodies/terrain keys | `Combat.seria` same | loads `Combat.seria` | `Combat_test.seria` (file unreferenced; script string only) |
| entered from | Preselect state 200 -> `CombatSkirmish(.PVP).seria`; `City_EnterShipworks` in skirmish maps to `CombatSkirmish.seria` | strategic map/UpdateStrategicFleet `0x140114688`; `EDC_TEST_FIGHT` sets `0x147fc6fb6=1` then `Combat.seria` | `GUI_ClickFunc` `0x14013d7b7` (`EDC_TEST_FIGHT`) | no known loader |
| player fleet source | profile skirmish fleets collected in preselect (`0x143a158e0`), `PLAYER_ESCADRA` selected in city/EditorSkirmish | `PLAYER_ESCADRA`/profile | `Objects/Designs/Test/<DAT_1403bd548>.seria` -> clone into player ship (`+0xad4=+1.0`, `+0x1a20=10.0`), `Fleet_CreateEscadraFromShips` with test-size toggles (0x14035ca98..) | n/a |
| enemy source | SP: `Fleet_CreateRandomEscadraForSlot(++nextSkirmishEscadraLevel)` (`0x1401c2ba0`, bucket table 1..16 by slot); PVP: other human fleets | campaign fleets/locations, AI | `Fleet_BuildShopOffer` `0x140206950` (slots `0x143faa5d8`/`0x143a158e0`/`0x143a159c0`, score `0x143a11950`); `0x147fc6fb6=1`; `0x147fc6fb8=random`; loads `Combat.seria` | n/a |
| pre-combat screen | SP: `buildSquadPrecombatScreen 0x1402d73a0` (same as campaign); PVP: `buildPrecombatScreen 0x1402d7620` (4 columns/players) | `0x1402d73a0` (`0x1402c3ab1`) + `0x1401be370`/`0x140253a50` | same campaign precombat + `PRECOMBAT_OK` -> `precombatOk` | n/a |
| ground | generated code-side `generateCityLandscape` SIZE 10000, ZERO 200, L1 rand(200,800), HILL rand(0,1), seed random/loc; `LVL_LANDSCAPE_*` absent | SIZE 10000 (or 25000 with `[0x147fc6fe0]`), loc seed/params; `LVL` absent | `Combat.seria` | `0x1402c4b48` SIZE 7000, rand params |
| results | SP state 3: returns ships/ammo, `[0x143a11950]` score, win if `[0x147fc7004]>0`, advance `skirmishLevel`, add `[0x147fc6fc0]` to profile+0x2a8; healthy ship -> City_generatedSkirmish, else EditorSkirmish. PVP: clear fleets, level++ to 5 rounds, then PreselectSkirmishPVP again; 5th ends | `SCR_COMBAT` state 3 (`0x1402c2574`) returns to map (`0x1402ce060`) or `Editor.seria` when `0x147fc6fb6` (test fight) | returns to `Editor.seria`; `RETRY` menu in battle | battle end? |
| battle start shared code | `0x1402c31b0/0x1402c323c`, `0x1402cdaf0` SCR_COMBAT setup (SP); PVP has `0x1402cdfb0` | `0x1402c31b0` + `0x1402cdaf0` | same | similar shared combat branch code |
| pause/quit | `QUIT_TITLE_NO_ASK` (city skirmish), state 4->100 resets skirmish profile | campaign menu | `QUIT_TO_EDITOR` button -> `Editor.seria` (`GUI_ClickFunc 0x1308c6`) | legacy |

`SCR_COMBAT_TEST` branch (0x1402c4848..0x1402c4baf) states: 0 `0x1402c4a2a` = same landscape
setup with `SIZE=7000`, L1 rand, HILL rand, ZERO 200, CITY loc; sets `[0x143a119d0]=9.0`,
`0x1401be370`, UI/audio string `0x140370f80`; state 1 `0x1402c49e8` loops `0x143faa5d8`
and calls `0x140061000` per non-null `[+8]`, increments state; state 2 `0x1402c497a` timer
`[0x147fc7358]` -> calls `0x1402c99e0(0x15)`, `[0x1403c11cc]=1`, resets timer; state 3
`0x1402c489b` checks timer, `0x143a1c268` counters, loops creatures in `0x143faa5d8`
with `0x1400530e0(creature+0x14c8)` and `0x14007a4c0`, sets `[0x147fc735c]`, etc. It looks
like an arcade/test scene left over; no current loader path found (the editor test flow uses
`EDC_TEST_FIGHT` -> `Combat.seria`).

## 8. Level geometry / custom map facts (for phase 4)

* `CombatSkirmish.seria`, `CombatSkirmishPVP.seria`, `Combat.seria`, `Combat_test.seria`,
  `EditorSkirmish.seria` are identical empty 1000/1500 x 2000 shells: only `LVL_SCRIPT`,
  `LVL_WIND_FORCE=3`, `LVL_BACKGROUND=background_mid_01`, `LVL_HIGH/LOW`, two empty root
  nodes `LEVEL_ROOT`/`LEVEL_TRADE_ROOT` (`City_generatedSkirmish.seria` same at 1000x2000;
  `PreselectSkirmish(.PVP).seria` 137x500..-137x-77, `LVL_BACKGROUND_COLOR=255`).
* Terrain is generated in code from `LVL_LANDSCAPE_*` + scene constants (`battle-terrain.md`):
  no stored terrain in skirmish shells. Campaign combat uses location fields (`+0x248` city
  size, `+0x2a8` seed, `+0x2ac` L1, `+0x2b0` hill) when `CURRENT_LOCATION` exists.
* Custom level objects: `Combat_modded.seria` (32451 B) is a user-built `SCR_COMBAT` map:
  `LVL_HIGH (±3000, ±2000)`, `LEVEL_ROOT` (`m_children=15`) directly containing 42 `Body`
  children (`m_state=2`, `m_density=0`, `m_health=1e+10`, `m_layer=0`, `m_mesh` polygons,
  `m_scale=7`, `m_z=1.6`, `m_master_id=LEVEL_ROOT id`), each with `Mesh` (polygon vertices) and
  `Sprite`/`Slot` children; **no terrain keys**, no script override (`SCR_COMBAT`).
  So any playable custom combat level = level header + root nodes + Body/polygon objects under
  `m_world` (and optional `m_world_trade`), with `LVL_SCRIPT` selecting the scene. For
  skirmish, `CombatSkirmish.seria` could carry such bodies under its `m_world` too (the
  scene's loader uses the normal level loader; `Scene_LoadMapSeria`/`Scene_UpdateLevelScript`
  clear/link vectors but leave `Level_m_world` bodies), but code-generated ground/buildings
  still appear on top unless parameters/script change.

## 8b. Native map-editing scripts checked (phase 4 pre-research)

No native level/map authoring editor exists in 1.163; the three adjacent scripts are shells:

* **`SCR_LEVEL_EDIT`** branch `0x1402bbc26..0x1402bbcf3`: only state 0 runs
  (`CMP [0x147fc6fc4],0; JNZ exit`). State 0 sets landscape parameters (seed
  `rand(0,9999)`, SIZE=7000, L1=`0x140352834`, HILL=1.0, ZERO=`0x14035282c`,
  CITY_SIZE=`0x1403605ec`, CLOUDS=`0x1403527e8`), `0x1402eca20`,
  `generateCityLandscape(1,0,0.7)`, then `INC [0x147fc6fc4]`. No GUI, no loader, no
  `Level_Edit.seria` file-name reference (only the script string) -> dead shell.
* **`SCR_EMPTYWORLD`** branch `0x1402bbcf3..0x1402bbd41`: state 0 only: `[0x143a119d0]=9.0`,
  `0x1402eca20`, `generateCityLandscape(0,1,0.7)`, `INC` state. Dead shell.
* **`SCR_BUILDER`** branch `0x1402bbd41..0x1402bc162`: campaign **Intrepid construction**
  sequence, not level editing (strings `Intrepid` `0x140365700`, `Intrepid Mk2` `0x14036d558`,
  `Intrepid Mk3` `0x14036d568`; states 0..5 use `[0x147fc7370]` step 0..2, `0x1401b5e60`,
  `Profile_SetPlayerShip`, camera/bounds arrays `0x1403c2b28..`, `0x1402326b0`).
  `Builder.seria` file name is not referenced in code.
* Native object save: `ED_SAVELOAD_SAVE` (`GUI_ClickFunc 0x14013cdd5..`) builds
  `Ships/<name>.seria` and calls **`APP::SaveVolume` `0x14024ecc0`** (roster ->
  temporary `Node` named after the volume -> serialize bodies+joints, restore). It writes a
  design `Node` file, not a LEVEL wrapper. `SaveVolume` is the candidate reusable primitive for
  exporting editor world bodies.
* Native level save: **`Level_TeardownAndSave` `0x14024e6d0`** (called from
  `SomethingPreTask 0x140286ef1` when `SetLevelSeriaToLoad`'s third argument
  (`[0x143a11908]`) is non-zero) destroys live creature subtrees + dead lists, then
  `ISerializable_SerializeToFile(LevelSingleton, "Data/Levels/<param_1>")` (`0x14024ec3d`).
  Destructive (kills creatures) and serializes the whole `LevelSingleton`; not safe to call
  as-is inside an editing session.
* Level load path: `Scene_RequestLevelLoad 0x14025afd0` only stores the name in
  `SeriaToLoad 0x1403c1390` and flags; `SomethingPreTask 0x140286e40` -> `reload_sg`
  `0x140240b90` -> `LoadSeriaFile(LevelSingleton, "Data/Levels/"+name)` `0x140225930` +
  `Level::Load 0x1402d4270`. Any level with a recognised `LVL_SCRIPT` (`SCR_COMBAT` etc.)
  runs its branch; there is no user-picked level menu.
* Phase 4 implication: exporting the editor world needs either (a) `SaveVolume` on a roster of
  world bodies + Rust text wrapper (`LEVEL` header, `m_world=7` + Node block,
  `m_world_trade=7`) with atomic temp/backup/rename, or (b) a non-destructive custom
  serializer. Playing a custom map needs a level file under `Data/Levels/` whose
  `LVL_SCRIPT` is one of the existing branches (e.g. `SCR_COMBAT`) plus the normal fleet setup
  (e.g. through the existing `EDC_TEST_FIGHT`/Combat path or a skirmish flow), or a new
  wrapper hook.

## 9. Extra raw details (constants, helper calls)

Verified float/double constants used by the scenes above (read from 1.163 program; byte order
little-endian):

| address | value | use |
|---|---|---|
| `0x14035284c` | float 10000 | `CombatSkirmish`/`CombatSkirmishPVP` ground `SIZE` |
| `0x1403605fc` | float 7000 | city-gen-skirmish / `SCR_COMBAT_TEST` / `SCR_LEVEL_EDIT` `SIZE` |
| `0x1403605c0` | float 9.0 | `[0x143a119d0]` camera/zoom arg in `SCR_EDITOR`, `SCR_EDITOR_SKIRMISH`, `SCR_LEVEL_EDIT`, `SCR_EMPTYWORLD`, `SCR_COMBAT_TEST` |
| `0x1403524d8` | float 1.0 | HILL=1.0 in `SCR_LEVEL_EDIT`, side +1.0 / preselect, overlay alpha, etc. |
| `0x1403524e0` | float 100.0 | spawn offset / pulse threshold in city/combat code |
| `0x1403524ec` | float -1.0 | y offset / side in test hooks |
| `0x1403527a4` | float 0.5 | spawn/line offset |
| `0x140352804` | float 3.0 | `[0x147fc7358]` timer set after shared combat start (`0x1402c323c`) |
| `0x140352810` | float 5.0 | overlay/blackout delay in battle end / EDC_TEST_FIGHT test effects |
| `0x140352820` | float 20.0 | offsets |
| `0x140352824` | float 50.0 | sound volume passed by `SCR_PRESELECT_SKIRMISH(.PVP)` state 0 |
| `0x140352830` | float 300.0 | landing/altitude bands (city approach) |
| `0x140352838` | float 500.0 | city approach thresholds / landing spawn offset |
| `0x140354700` | float 0.7 | `generateCityLandscape` L2 argument in skirmish/test/empty/level-edit scenes |
| `0x1403547c4` | float 3.5 | city-gen-skirmish / `SCR_LEVEL_EDIT` L2 |
| `0x1403547f4` | float 6.0 | landing / shop effect parameter |
| `0x1403547b0` | float 2.5 | cloud multiplier (`[0x147fc6fac] *= 2.5` if `[0x147fc6fb8] > 0`) |
| `0x140354860` | float 110.0 | list row offsets |
| `0x140354828` | float 25.0 | UI/effect offset |
| `0x14035ddf4` | float 7.000007 (`0x40e00007`) | written to `[0x1403c11c4]` on skirmish/combat state 1 |
| `0x140375ab0` | double 0.87 | base of `Math_PowInt(power, [profile+0x5d8])` used while accumulating `[0x147fc6fc0]` |
| `0x140375ab8` | float 1.9 | cloud random upper bound |
| `0x140375ac8` | double 5000000 | `Escadra_DistributeFuel` budget passed on preselect fleet creation |
| `0x140352962` | empty C string | cleared/blank UI strings passed to native text/serializer helpers |

`Fleet_CreateRandomEscadraForSlot` `0x1401c2ba0` (SP combat skirmish only; uses
`Fleet_CreateRandomEscadra`; slot id argument = incremented `profile+0x5dc`
`nextSkirmishEscadraLevel`). Decompiled call tuples `(slotId, a, b, c, d, e)`:
1 `(15,0,0,0,0)`, 2 `(30,0,0,0,0)`, 3 `(30,25,0,0,0)`, 4 `(0,50,40,0,0)`,
5 `(15,25,80,0,0)`, 6 `(30,50,80,0,0)`, 7 `(0,50,80,75,0)`, 8 `(30,75,80,75,0)`,
9 `(0,50,120,150,0)`, 10 `(0,50,120,225,0)`, 11 `(0,75,120,150,120)`,
12 `(0,25,120,150,240)`, 13 `(0,0,160,225,240)`, 14 `(0,0,160,225,360)`,
15 `(0,0,80,375,360)`, 16 `(0,0,0,375,600)`; any other slot id computes
`d = slot*120 - 920`, call `(0, 0, int(d*0.1), int(d*0.4), int(d*0.5))` (25 `bucket1`? read
from decomp as six args: the five after local_res8 are as listed; `Fleet_CreateRandomEscadra`
`0x1401a7120` consumes them to compose price-bounded ships from the 44-name pool in
`enemy-ship-pools.md`). Caller `0x1402c3fa2` in `SCR_COMBAT_SKIRMISH`; `Scene_ResetGlobalLinks`
`0x14028dd3f` is the only other caller (gated by `0x147fc6f80`).

`Fleet_CreateEscadraFromShips` `0x1401c7060` details: requires at least one 0x20-byte name
(`names.end-names.begin >= 0x20`), allocates/constructs a 0x618-byte `Escadra`, copies the
supplied name (`"MARK"` from preselect), per ship name calls `Ship_CloneForFleet(name, (int)side)`
and serializes it into the escadra with `initialMorale` (`m_moral`), sets position, calls escadra
vtable `+0x30`/slot 6 with `side` (sets side), sets role `+0x3a8` from the role arg (0),
`Escadra_RecalculateAggregateStats`, `Escadra_DistributeCrewPoints(teleCrewCapacity)`, radio
frequency/duration/reaction time, `Escadra_ClearMapModeFields`, and
`Proximity_CollectLinksByRange2200` against every existing profile fleet.

`Profile_DeleteAndSave` `0x140214030(flag1, index, flag2)`: if `index == -1` uses
`ProfileNumber` (`0x147fc6878`); `flag2 != 0` picks `g_skirmishProfileList` (`0x147fc6880`)
else `ProfileListStart`; sets `profile->scores = max(scores, scoresMilitary+scoresExpedition)`,
`progress (+0x118) = -1.0`, zeroes the tutorial trigger, enumerates/removes screenshots,
writes `profile.seria`, and if `flag1` queues `Title.seria`. This is what skirmish state 100
calls (`flag1=1, index=[0x147fc6878], flag2=1`) to reset and leave the active skirmish profile.

`Scene_LoadMapSeria` `0x140224ec0` extra: clears `0x143a11998` and the 0x148 scene block
`0x143a51160`, `NPC_InitDefaultFields`, calls `Profile_BuildSavePath` and
`PM::Profile_Load(path + optional name)` (`0x14029287a`/profile load), clamps localization
tables `profile+0x2f8..0x348` against `Localization_FindEntry` counts (calling HGE rand to
write entries whose stored index is out of range), then the `g_useSkirmishProfile` branch
described above; sets `DAT_143a13a8c = 1`.

`APP::SaveVolume` `0x14024ecc0(fileName, volumeName, roster)`: returns false if roster empty;
allocates a fresh 0x128 `Node`, copies `volumeName` into its name; for each roster body calls
`vtable+0x68` (remove from current volume/master) and `Serialize(node, body, 0, 0)`; gathers
all joints via `Roster_CollectPartsClearFlag111`, detaches each (`Body_TryDetachJoint`) and
attaches it to the temp Node; opens `fileName` with `FileBuf_Open` (`ofstream`), serializes the
Node, restores bodies/joints to the world, frees the temp Node. Failure logs
`APP::save_volume %s break (unable to remove objects from volume).` /
`APP::save_volume %s break (unable to remove joint from volume).`.

`Level_TeardownAndSave` `0x14024e6d0(saveName)`: `Gui_RemoveCursorTexture("")`, sets
`g_levelScriptName = "SCR_DUNGEON"`, walks `loopVar10e0_/DAT_143faa5d8` live creatures,
collects each subtree (`Body_RebuildSubtreeList`) + live parts (`Creature_CollectLiveParts`),
clears part byte `+0x111`, kills nodes via `vtable+0x48`, `Joint_QueueDead`s their joints,
drains `DeadNodeList`/`DeadJointList` (fatal-logging entries that still have a master), then
`ISerializable_SerializeToFile(LevelSingleton, "Data/Levels/"+saveName)` (`0x14024ec3d`).

## 10. Open / not checked

* Whether `[0x143a159c0]` is fully cleared before each `CombatSkirmish` wave / how
  `Profile_AddShipToListBySide` `0x1400e69cc` fills it from `Fleet_CreateRandomEscadra`;
  state-0 summary is from the loop + call sites above.
* No writer for `CITY_GENERATED_SKIRMISH` state 4 and state 11 in this function; could be
  legacy or set externally (not found).
* Full UI layout/strings of `City_generatedSkirmish` state 7 not transcribed; it reuses the
  campaign city/landing UI helpers.
* Attempting `Combat_modded.seria` or an `EditorSkirmish`-created ship in play was not done
  (research only).
