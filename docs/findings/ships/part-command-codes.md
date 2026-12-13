# A part's command list: `m_spasmcode` (`part+0x370`)

Status: read in Ghidra 2026-12-02 [code]; data read from `Libraries/parts.seria` and `Ships/*.seria` [file]. Nothing was patched or called.

The question was whether the repeated `m_spasmcode=N` lines at the end of every part entry are padding.
They are not: the field is the part's **command channel list**, and a command whose code is not in it is ignored for that part.

## The field

* Serializer key `m_spasmcode`, C string at `0x140353410`, between `m_routs` (`0x140353400`) and `m_slots` (`0x140353408`).
* Storage: an `int` vector at Body `+0x370` (begin) / `+0x378` (end), 4-byte elements.
* Lifecycle: empty in `Body_Constructor` (`0x140016085`), deep-copied with the ship in `Body_DeepCopyFields` (`0x14001872f`), freed in `Body_Destructor` (`0x1400179f2`).
* Writer: `Body::SerializeHeader` `0x14004f010`, after `m_slots`, calls `Log_WriteIntVector 0x140051420` with the prefix `m_spasmcode` (`0x140050d8e`).
  That helper writes `prefix "=" int "\n"` once per element, which is exactly why the file has one line per code and why the count differs per part (1 to 6 in vanilla).
* `Libraries/parts.seria` holds the part templates (57 entries, 174 lines); every saved ship carries its own copy of the field in the part blocks of `Ships/*.seria` (e.g. 52 lines in `1.seria`), so the list travels with the design.
  The 1.151 library has the identical 174 lines [file].

## Dispatch: `Part_HandleCommand` honours only listed codes

`Part_HandleCommand 0x1400533f0` (body `0x1400533f0..0x140053682`) is the single per-part command dispatcher.
The record it takes is `{int code +0, float value +4 (int overlay), int count +0xC}`.

* It returns false only when `count < 1`.
  An inactive part (vtable `+0x78`) is skipped but still returns true.
* It walks the vector (`0x140053426` / `0x140053430`) and runs a handler for an **exact** code match; unknown codes fall through silently.
* Handled codes, from the decompilation (the plate comment on the function lists the same set):

| code | handler | effect |
|---|---|---|
| 100 (0x64) / 101 (0x65) | `Engine_ServoUpdate` | swivel servo, one angle per bank |
| 102 (0x66) / 103 (0x67) | `Engine_ApplyThrustForce` | thrust force, one strength+angle per bank |
| 200 (0xC8) | `Part_HandleRotateCommand` | turret traverse to an aim angle (the player's and the AI's gun aim both arrive as 200) |
| 210 (0xD2) | same handler, gated | runs only when `value` equals the int at `part+0x84c` (`m_weapon_type`), i.e. the part's selected secondary weapon; otherwise the command is ignored and the scan continues |
| 400 (0x190) | joint loop | for every joint in `+0x230`: kind 0 (strut) -> `Link_UpdateDistance`; otherwise `Joint_SetMotor(speed * 1.5, torque = Stats +0x104 m_mdl_leg_force)`; a value of 0 gives zero torque |
| 410 (0x19A) | gear switch | logic 400 parts only: `value < 0` toggles `+0x3cc` between 0 and 2 (retract/deploy), `1` -> 0, `3` -> 2 |

## The list is also a role tag

* `Creature_AccumulatePartStats` reads the list (`0x1400714e5` / `0x1400714ec`) and sorts engines into the two thrust banks by the codes it finds: `CMP EAX,0x66` (`0x140071509`), `CMP EAX,0x67` (`0x140071514`), `SUB EAX,0x64` (`0x14007151f`) for the 100/101 pair.
  This is why an engine without 102/103 contributes nothing to `+0x17fc` / `+0x1800` and receives no thrust command.
* `Engine_ApplyThrustForce` reads the list itself (`0x140029a6e` / `0x140029a75`).
* The Shipworks buttons are the same list editor: `ED_PROP_LEFTTHRUST` adds `{100, 102}`, `ED_PROP_RIGHTTHRUST` `{101, 103}`, `ED_PROP_LEG` `{400, 410}` (and sets logic 400), `ED_PROP_CANNON_01/02` `{200, 210}`.
  The property panel's display branches probe exactly those constants through `IntVector_Contains 0x140053d10` (`0x14014e957`-`0x14014ecf3`: `0x65/0x67`, `0x190/0x19a` plus a logic-400 test, `0xc8/0xd2`).

## Every reader of the vector

Method: enumerated all 110 instructions whose operand mentions `+0x370` and all 60 that mention `+0x378`.
Only these read the spasm vector:

| function | use |
|---|---|
| `Part_HandleCommand` `0x1400533f0` | dispatch (above) |
| `Engine_ApplyThrustForce` `0x140029a6e` | which bank this engine belongs to |
| `Creature_AccumulatePartStats` `0x1400714e5` | thrust bank sums |
| `IntVector_Contains` `0x140053d10` / `IntVector_RemoveValue` `0x140053d5f` | helper, callers are only `!ClickFunc` and `setupPropsSecondaryMapModes` (editor UI) |
| `Body_Constructor` / `Body_CopyConstructor` / `Body_DeepCopyFields` / `Body_Destructor` | lifetime |
| `Body::SerializeHeader` `0x140050d7e` | save |

## What vanilla parts use

| part kind | codes |
|---|---|
| guns (`MDL_CANNON_*`, `MDL_RSZO_220`, `MDL_PROTECTOR_01`, `MDL_CANNON_04`, `MDL_CANNON_IRONWORKSLUX`) | 6, 5, 15, 26, 200, 210 |
| engines (`MDL_ENGINE_01..05`) | 1, 3, 100, 102 |
| legs (`MDL_LEG_01..04`) | 27, 400, 410 |
| missiles, nukes, flares, KAZ, torpedo | 27, 220 |
| aircraft (`CRAFT_LA29`, `CRAFT_T7`, `CRAFT_MB110/111`) | 27, 230 |
| `MDL_EVAC` | 500 |
| `MDL_FSS_02` | 510 |
| sensors (`MDL_RADAR_*`, `MDL_LRRADIO_01`, `MDL_FCR_*`, `MDL_IRST_01`, `MDL_SPO_*`, `MDL_ANTENNA_01`, the `TEST_RADAR_*`) | 1, 3 |
| `MDL_DESTILLER_01` | 6, 5 |

All engines in the stock library are bank 1 (no vanilla engine ships as bank 2).

## The numbers that do nothing

`1, 3, 5, 6, 15, 26, 27, 220, 230, 500, 510` are inert in 1.163.
No instruction compares a spasm-list element against them: the only immediate tests of `0xdc`, `0xe6`, `0x1f4`, `0x1fe` in the image are logic-id and size comparisons on other fields (`Part_IsPlainPart`, `creatureLogic`, `b2CFilter_ShouldCollide`, `AircraftLogic_LaunchAAMissile`), and `0x1fe` has no immediate use at all.
No other function reads the list (table above).

They look like leftover codes from an earlier, larger command set that the current dispatcher no longer implements.
They survive because the field is loaded, copied and saved as one object: whatever is in the file stays, and the vanilla data was never re-authored (identical in 1.151).
Functionally they are dead weight, not padding: they occupy 4 bytes each and are scanned on every command.

## Practical notes for mods

* Removing a code is a real behaviour change: drop `200` from a gun and it stops traversing, drop `102` from an engine and it loses bank 1 (no thrust), drop `400`/`410` from a leg and the gear stops.
* Adding a code repurposes a part: `{100,102}` or `{101,103}` turns a static part into a thruster for that bank.
* A part that should follow the player's mouse aim needs `200` (and `210` for the second fire channel), because that is the code the aim path broadcasts.
* The list is edited per part instance, so a design edit can be made in `parts.seria` (templates) or in the specific `Ships/*.seria` block (what a loaded ship actually uses).
* Cost: one linear scan per command per part, 6 elements at most in vanilla, so nothing measurable.

## Open

* What the dead codes meant in the build that handled them is unknown. The 1.151 Ghidra program could not be switched to for comparison (the plugin's `switch_program` resolves both open programs to the same 1.163 program), so whether e.g. 27/220/500 had handlers there is untested.
* `Part_HandleRotateCommand` (the 200/210 handler) was not read here; it is described in [guns-aim-reload-fire.md](../combat/guns-aim-reload-fire.md).
