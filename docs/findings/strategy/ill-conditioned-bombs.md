# The cut "ill-conditioned bombs" event: a story flag, a bad-bomb item and a silent sell gamble

Status: read in Ghidra against `Highfleet.exe.unpacked.exe` (1.163) on 2026-12-08, cross-checked
against the 1.151 executable, both decrypted language packs and the test install's data files.
The surviving chain is **unreachable in vanilla**: the flag is never set, no data file names the
event keys, and the text keys do not exist.
So `m_trigger=ILL-CONDITIONED_BOMBS|0` in a profile means nothing more than "this default story flag
is at 0".

## The flag in the save

The profile has two name maps: `m_events=EVENT_*|N` (dialogue events) and `m_trigger=NAME|N` (story
flags and counters).
`ILL-CONDITIONED_BOMBS` lives in `m_trigger` (`Saves/Profile_1/profile.seria:128` in the test
install) next to `NIGHTFALL_SPEECH`, `PAROTIT`, `KHIVA_ULTIMATUM`, `ALSAHIR_MESSAGE|56` and the
tutorial flags. [game]

* The values are floats, not ints.
  `CreateTriggerBlank` (`0x1400a1bb0`) returns the map cell's `float*`, and `Profile_InitDefaults`
  writes `0` or `0x3f800000` (1.0).
  The save prints whole floats as integers.
* The defaults are hardcoded in `Profile_InitDefaults` (Ghidra's wrong name
  `Profile_ResetForNewGame`, `0x1402a37c0`): `XOR R13D,R13D` at `0x1402a382c`, then
  `CreateTriggerBlank(map,"ILL-CONDITIONED_BOMBS")` and `[cell] = 0` at
  `0x1402a5b13..0x1402a5b36`.
  Every profile gets the line whether the event is used or not.
* Setting the flag to 1 does not fire anything.
  It only tells the gate below that the beat was already consumed.
  No writer exists beyond the initializer. [code]

## The item

`MDL_BOMB_01` is the FAB-1000 **loot/cargo part**, not an aircraft loadout:
`Libraries/parts.seria:9723..9781` has `m_layer=3`, `m_slot_type=5`, `m_count=999`,
`is_loot=true`, `m_explosive=500` and sprite `bomb_01`.
Its `Stats` row is `Libraries/OL.seria:2007..2020`: `m_price=200`, `m_mdl_armor=10`,
`m_mdl_power_need=0.1`, `m_important=true`. [file]

`MDL_BOMB_01_BAD` is a second complete `Stats` row (`OL.seria:2021..2031`; 1.151 has the same at
`:1909..1919`) that is a partial clone of the bomb:

| Field | `MDL_BOMB_01` | `MDL_BOMB_01_BAD` |
|---|---|---|
| `m_price` | 200 | absent (0) |
| `m_mdl_armor` | 10 | absent (0) |
| `m_mdl_power_need` | 0.1 | 1 |
| `m_important` | true | absent (false) |
| `m_icon_name` | `MDL_BOMB_01` | `MDL_BOMB_01_BAD` |
| `m_category` | 2097152 | 2097152 |

There is **no part prototype** for the bad bomb: the game only renames the existing bomb Body, so
mesh, sprite and `m_explosive=500` are reused.
There is also **no icon**: `Media/Tex/Static3.res` defines `MDL_BOMB_01_big` and `Static9.res`
defines `MDL_BOMB_01`, but nothing defines `MDL_BOMB_01_BAD`. [file]

## The code chain

All of it is in the 1.163 executable; the 1.151 executable has the same string table and the same
`OL.seria` row, so the content was already cut before 1.151. [code]

### 1. Renaming a bomb

`makeBadConditionedBomb` (`0x1400ba310`) copies a source name into a Body's `m_oid` (`+0x190`),
then resets the stats index `+0x188` to `-1` and resolves it again with `GetPartIndex`.
It touches nothing else, so a "bad" bomb stays a fully working 500-power explosive. [code]

### 2. `BAD_BOMBS` — make every bomb bad

A case of the dialog/message dispatcher `mainDialogWithChoices` (`0x1400a6230`); the key is
compared at `0x1400b0c8f`, the body runs `0x1400b0caa..0x1400b0dce`.

* First pass: `Profile_GetFirstPlayerCreature` -> the creature's part list (`+0x1438/+0x1440`,
  stride 0x18, part at +8); every part whose oid is `MDL_BOMB_01` is renamed to
  `MDL_BOMB_01_BAD`.
* Second pass: the player's escadra (`Vec24_At(0x143a158e0, 0)` -> object `+0x100` node list ->
  `GetPropertyLinkedObject` -> each creature's parts) is swept the same way, so reserve ships are
  covered too.
* It is silent: no message, no money, no roll, no trigger write. [code]

### 3. `BAD_BOMBS_SELL` — the gamble

Another case of the same dispatcher (compare `0x1400b0e1c`, body `0x1400b0e23`). [code]

1. Sweep the first creature and then the player's escadra (`0x1400b0e89..0x1400b0ec0`,
   `0x1400b0f00..0x1400b0f80`).
   For every part whose oid is `MDL_BOMB_01_BAD` it calls Body vtable `+0x68` (remove from master)
   and `+0x48` (kill), then increments a counter.
   The bombs are destroyed in **both** outcomes; the count is what the reward is based on.
2. `Math_AngleSigmoidChance(profile->m_char_wealth, 2)` at `0x1400b0f98..0x1400b0faf`
   (`0x1400ba3c0`) is the skill roll.
3. Success (`0x1400b0fb5..0x1400b10d3`): `cash += count * 0xc8` (200 per bomb, the bomb's own
   `m_price`) at profile `+0x2a8` (registered as `m_cash`), then a message line built from
   `GOLD` + `+` + the amount.
   Finally the dispatcher is called again with `ILL-CONDITIONED_BOMBS_SELL_OK`.
4. Failure (`0x1400b10f8..0x1400b1219`): a message line built from the localised `MDL_BOMB_01`
   name + `-` + the count, then `Dialog_ChangeCharacterTraits(1, -2.0)`.
   Index 1 is **`m_char_gerat`** (`+0x370`/`+0x390`; jump table `0x1400bb338`, entry
   `0x1400ba51d`), and the helper applies `magnitude * 0.25` to the value float.
   Then the dispatcher is called with `ILL-CONDITIONED_BOMBS_SELL_FAIL`.

The roll, `p = 0.5 * (atan(wealth - 2) / 1.5707964 + 1)`:

| Wealth (`m_char_wealth`) | -2 | 0 | 1 | 2 | 3 | 4 |
|---|---|---|---|---|---|---|
| success | ~7.8 % | ~14.8 % | 25 % | 50 % | 75 % | ~85 % |

### 4. `ILL-CONDITIONED_BOMBS` — the gate

`Dialog_CanTriggerEvent` (formerly `Dialog_HandleVariousEvents`; `0x1400b9030`) compares the incoming key with
`ILL-CONDITIONED_BOMBS` at `0x1400b94a9..0x1400b94c4`.

* The only prerequisites are `profile->endrace == 0` and "the player has at least one ship whose
  part list is non-empty" (checked over all escadras and then the first player creature).
  There is no bomb-specific test at all.
* When they pass the function empties the key string (decompiler comment: "consumes its key").
  When they fail the key stays.
  This is a story-beat stub, not a condition on the cargo. [code]

## What the player would actually see

There is no dialog text: `BAD_BOMBS`, `BAD_BOMBS_SELL`, `ILL-CONDITIONED_BOMBS_SELL_OK` and
`ILL-CONDITIONED_BOMBS_SELL_FAIL` are absent from the decrypted English and Russian packs of both
1.163 and 1.151. [file]

`ILL-CONDITIONED_BOMBS_SELL_OK/_FAIL` are looked up with `Gui_LookupStringByKey` (`0x1401ae090`),
which **empties the destination on a miss**, so the follow-up "cards" are blank.
The only visible output is the `Gui_CreateMessagePanel` (`0x1400a31f0`) line the branch builds:
`+<n> GOLD` on success, `<FAB-1000> -<n>` on failure. [code]

## Why it is dead content

* `BAD_BOMBS`, `BAD_BOMBS_SELL`, `ILL-CONDITIONED_BOMBS_SELL_OK` and `_FAIL` have exactly one
  xref each in the whole executable: the comparison/lookup inside the dispatcher.
  No caller builds those keys and no pointer table holds them.
* No `.seria`, `.res`, `.json`, `.ini` or `.txt` in the install references any of them beyond the
  save's `m_trigger` line and the `OL.seria` row itself.
  The names occur in no level, design or ship file.
* The bad bomb has no art and no `parts.seria` prototype, and the chain has no text.
* `MDL_BOMB_01_BAD` is never spawned: the only way to obtain one is the unreachable rename.
* The 1.151 executable carries the same strings and the same `OL.seria` record, so this is not a
  1.163 regression.

## If it is ever revived

The primitive is `makeBadConditionedBomb` (`0x1400ba310`); the two event keys are
`BAD_BOMBS` and `BAD_BOMBS_SELL`, and the result cards need text under
`ILL-CONDITIONED_BOMBS_SELL_OK` / `_FAIL` in the language pack.
A revival should also decide whether the roll happens before the kill calls: as written, a failed
roll still destroys the cargo and costs `Gerat`, which looks like an unfinished edge case (a
zero-bomb `BAD_BOMBS_SELL` still takes the penalty).

## Related

* Saves and language packs: [formats.md](../../formats.md).
* The dialog dispatcher also handles `ENGINE_MALFUNCTION`, `PLAYER_DIED`, `BURNED_SHIP`,
  `PAROTIT` and the `EVENT_*` series; those names are the vocabulary of `Dialog_CanTriggerEvent`
  and of `mainDialogWithChoices`.
* `m_char_*` fields and their registration: [structures.md](../../structures.md) and
  `Profile_RegisterProperties` (`0x140297a60`).
