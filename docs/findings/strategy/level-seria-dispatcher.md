# Screen_UpdateLevelSeria: the SCR_* scenario dispatcher

Status: verified on 1.163 (2026-12-17 GIGAGHIDRAFIX pass) from the cached 11,166-line
decompile in [../../ghidra/2026-12-13/seria/README.md](../../ghidra/2026-12-13/seria/README.md)
plus live read-only checks. The v1.151 material below remains label/address notes only.

Source: read-only Ghidra scripts over the v1.151 and v1.163 programs.

## Name

The function a task called `HandleSomethingLevelSeria` is named `Screen_UpdateLevelSeria` in both Ghidra databases. Nothing in either is named `Handle*`.

Earlier notes mention it: [version-differences.md](../../version-differences.md) (level-script labels, "very likely" the 1.163 `Scene_UpdateLevelScript`), [porting-1151-1163.md](../../porting-1151-1163.md) ("probable") and [open-questions.md](../../open-questions.md) (unread). This finding upgrades the 1.163 identification: the function at `0x1402ac970` is now named `Screen_UpdateLevelSeria` in the 1.163 program, and every SCR_* string below is referenced exactly once, from that function. The address-trend guess is no longer needed.

## v1.151

* Entry `0x140289850`; the main piece is 6,031 bytes.
* Ghidra also labels about 30 pieces that appear to belong to the same dispatcher (`SomethingWithLevelSerias_<name>`):

| label | address |
|---|---|
| SCR_INTERMEDIA_01 / _02 / _03 | `0x14028acc5` / `0x14028ba38` / `0x14028d09f` |
| SCR_HALL | `0x14028dd1d` |
| SCR_PRESELECT | `0x14028e742` |
| SCR_REINFORCE | `0x14028fad7` |
| SCR_EDITOR / SCR_EDITOR_EXTENDED | `0x140290869` / `0x1402908e8` |
| SCR_MAP | `0x140290a60` (32,981 bytes) |
| SCR_LEVEL_EDIT | `0x140298b46` |
| SCR_EMPTYWORLD | `0x140298c13` |
| SCR_BUILDER | `0x140298c61` |
| SCR_CITY_GENERATED | `0x1402990a8` |
| case_01 .. case_10 (no case_07) | `0x14029af1c` .. `0x14029cd14` |
| SCR_RUINS | `0x14029cdd9` |
| SCR_COMBAT | `0x14029d3df` |
| SCR_COMBAT_TEST | `0x14029e84b` |
| SCR_MISSILE | `0x14029ebaf` |
| SCR_CRAFTS_VS_MISSILE | `0x14029f112` |
| SCR_BOMBERS | `0x14029f2ed` |
| SCR_CRAFTS_VS_CRAFTS | `0x14029f89e` |
| SCR_CREDITS | `0x14029fa8d` (6,849 bytes) |

* Together they span roughly `0x140289850..0x1402a154e` (about 96 KB), computed from the label addresses. They are labels in one flow; not verified as one function.

## v1.163

* One function entry, `Screen_UpdateLevelSeria` (renamed `Scene_UpdateLevelScript` in the 2026-12-17 pass), at `0x1402ac970`; the defined body is 29,456 bytes in 18 chunks over the 109,658-byte span `0x1402ac970..0x1402c75c9` (`0x1ac5a`; 17 gaps, 80,202 bytes). The gaps hold 16,415 instructions and 2,813 `CALL` instructions (2,415 address-operand + 398 indirect; 214 direct targets); about 105-106 direct targets are missing this function from `getCallingFunctions`. Use raw xrefs for gap callees until the function-body coverage is fixed. The gaps are unowned MSVC switch-case blocks (0 overlaps across all 17 gaps); the cached 11,166-line decompile already includes gap code, so body repair fixes caller edges rather than decompile size. **2026-12-17 update:** all 17 gaps were verified fully instruction-covered and unioned into the function body (`setBody`); body is now one contiguous 109,658-byte range, 22,513 instructions / 3,750 CALLs, `missingCaller=0`.
* String references (each referenced once, all from this function): SCR_HALL `0x140375030`, SCR_PRESELECT `0x1403750f8`, SCR_REINFORCE `0x140375148`, SCR_EDITOR `0x140375168`, SCR_MAP `0x1403751a0`, SCR_BUILDER `0x140375618`, SCR_COMBAT `0x1403758b8`, SCR_CREDITS `0x140375aa0`.
* Size mismatch (labelled span about 96 KB in 1.151 vs 29 KB defined body in
  1.163): the 1.163 body is fragmented in Ghidra across the 109,658-byte span; the
  remaining gap code is still within the same dispatcher flow.

## Neighbours

| | 1.151 | 1.163 |
|---|---|---|
| `Scene_RequestLevelLoad` | `0x140239190` (695 bytes) | `0x14025afd0` (711 bytes) |
| `rep_..._Scene_RequestLevelLoad` | n/a | `0x140223870` (45 bytes) |
| `LoadLevelSeria?` | `0x140221b50` | n/a |
| `LoadSeriaFile` | `0x140207d50` | n/a |
| `loadSeriaForLibraries?` | `0x1400cba90` | n/a |
| `seriaLoadRenderer?` | `0x14022b6a0` | n/a |

"n/a" means not looked up, not absent.

## What it is (verified 2026-12-17)

Per-frame level-script scene state machine, not a scene loader. It compares
`g_levelScriptName` against 30 `SCR_*` names (`SCR_EMPTY`, `SCR_START`,
`SCR_TITLE`, `SCR_INTERMEDIA_01..03`, `SCR_HALL`, ..., `SCR_CREDITS`), requests
scenes via `Scene_RequestLevelLoad` (`0x14025afd0`, 27 calls, 13 distinct `.seria`
names), returns early when `SeriaToLoad.length` (`0x1403c13a0`) is non-zero
(`0x1402aca1d`), and advances the shared scene key `g_sceneState` (`0x147fc6fc4`,
`int`) through its state-machine cases via `INC dword [0x147fc6fc4]` at
`0x1402c755c`. The `state == 0` (`SCR_CREDITS`) path sets it to 1. Because the
name suggests a one-shot screen-status reset while the body is the ongoing scene
update loop, the 2026-12-17 pass proposes `Scene_UpdateLevelScript` (recorded in
the Ghidra change log once applied).

## Tooling note

The Ghidra MCP `search_functions_enhanced` `name_pattern` does not do substring matching (it missed `GUI_ClickFunc` and these names). A read-only Java script iterating all functions finds them.

## 1.163 skirmish/PVP branches (2026-12-19)

Branch tests for the skirmish/PVP scripts and their state dispatch tables are in
[skirmish-mode.md](skirmish-mode.md) §3-§6 (branch = `memcmp` of the current script name against
an immediate `SCR_*` string; state = `g_sceneState` `[0x147fc6fc4]` with byte/dword jump tables
per branch). Full 1.163 list: `SCR_EMPTY 0x1402aca5a`, `SCR_START 0x1402aca95`,
`SCR_TITLE 0x1402acac1`, `SCR_INTERMEDIA_01 0x1402ade9c`, `_02 0x1402aec34`, `_03 0x1402b02d7`,
`SCR_HALL 0x1402b0f40`, `SCR_PRESELECT 0x1402b1980`, `SCR_PRESELECT_SKIRMISH 0x1402b1f08`,
`SCR_PRESELECT_SKIRMISH_PVP 0x1402b2374`, `SCR_REINFORCE 0x1402b291a`, `SCR_EDITOR 0x1402b36ec`,
`SCR_EDITOR_SKIRMISH 0x1402b3764`, `SCR_EDITOR_EXTENDED 0x1402b38b0`, `SCR_MAP 0x1402b3a25`,
`SCR_LEVEL_EDIT 0x1402bbc26`, `SCR_EMPTYWORLD 0x1402bbcf3`, `SCR_BUILDER 0x1402bbd41`,
`SCR_CITY_GENERATED 0x1402bc162`, `SCR_CITY_GENERATED_SKIRMISH 0x1402bfdc0`, `SCR_RUINS 0x1402c1f4b`,
`SCR_COMBAT 0x1402c24d9`, `SCR_COMBAT_SKIRMISH 0x1402c3c78`, `SCR_COMBAT_SKIRMISH_PVP 0x1402c44c4`,
`SCR_COMBAT_TEST 0x1402c4848`, `SCR_MISSILE 0x1402c4baf`, `SCR_CRAFTS_VS_MISSILE 0x1402c510c`,
`SCR_BOMBERS 0x1402c52ee`, `SCR_CRAFTS_VS_CRAFTS 0x1402c5890`, `SCR_CREDITS 0x1402c5a86`.
`SCR_LEVEL_EDIT`/`SCR_EMPTYWORLD` are dead one-state ground-generation shells; `SCR_BUILDER` is
the campaign Intrepid construction sequence; `SCR_COMBAT_TEST` (`Combat_test.seria`) has no
file-name loader (legacy branch).
