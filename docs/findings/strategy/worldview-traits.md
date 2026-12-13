# Player and NPC worldviews (character traits)

Status: storage, scaling and event-token semantics read from the 1.163 decompilation. Save keys checked against the 1.163 and 1.151 test saves. Not verified in play after a save edit or a trait hook.

Evidence: `[code]` from `Highfleet.exe.unpacked.exe` 1.163 (`0x140000000` base); `[file]` from `163 Highfleet/Saves/Profile_1/profile.seria`, `163 Highfleet/Saves/Profile_2/profile.seria` and `151 Highfleet/Saves/Profile_1/profile.seria`.

## Names

The UI shows `FEAR`, `GERAT`, `ROMANI`, `FAITH`, `ORDER`, `FORCE`, `WEALTH` and `KINDNESS`.
The native names are `fear`, `gerat`, `romani`, `faith`, `right`, `force`, `wealth` and `kindness`; `ORDER` is the displayed name of `right` (`#STATS_RIGHT` = "ORDER").

That is **eight** traits. `WEALTH` is a full trait: it has its own stored pair, event token, level descriptions and medal. It is not a leftover.

## Storage on the player

The campaign `Profile` object holds both an integer level and a float accumulator for every trait. The active profile is returned by `Get_Profile_()` (`0x140292A90`); `Profile` is `0x5E8` bytes in 1.163.

| Trait | Level int (1.163) | Value float (1.163) | Level int (1.151) | Value float (1.151) | Save keys |
|---|---:|---:|---:|---:|---|
| fear | `0x36C` | `0x38C` | `0x314` | `0x334` | `m_char_fear`, `m_char_fear_val` |
| gerat | `0x370` | `0x390` | `0x318` | `0x338` | `m_char_gerat`, `m_char_gerat_val` |
| romani | `0x374` | `0x394` | `0x31C` | `0x33C` | `m_char_romani`, `m_char_romani_val` |
| faith | `0x378` | `0x398` | `0x320` | `0x340` | `m_char_faith`, `m_char_faith_val` |
| right | `0x37C` | `0x39C` | `0x324` | `0x344` | `m_char_right`, `m_char_right_val` |
| force | `0x380` | `0x3A0` | `0x328` | `0x348` | `m_char_force`, `m_char_force_val` |
| wealth | `0x384` | `0x3A4` | `0x32C` | `0x34C` | `m_char_wealth`, `m_char_wealth_val` |
| kindness | `0x388` | `0x3A8` | `0x330` | `0x350` | `m_char_kindness`, `m_char_kindness_val` |

`Profile_RegisterProperties` (`0x140297A60`) registers the keys; the field layout also appears in `highfleet-qol/highfleet-rs/src/v1_163/profile.rs`.

The `int` is the level used by the UI and by `CHECK_*` / `PRECHECK_*`. The `float` is an accumulator in **level units**, not a raw point total. A missing save key means 0.

## Storage on NPCs

NPCs store only integer levels, never a `_val` float.

| Field group | 1.163 offsets | Save keys |
|---|---|---|
| archetype base | `0x108..0x124` | `m_arch_fear` ... `m_arch_kindness` |
| current value | `0x128..0x144` | `m_char_fear` ... `m_char_kindness` |
| dossier known flag | `0x148..0x14F` (bytes) | `m_char_*_known` |

`Npc_RegisterProperties` (`0x14023FBD0`) registers these. The current `m_char_*` value is what dialogue checks and what weights the player's trait change; `m_arch_*` is the archetype the NPC was generated from. `m_char_*_known` is the player's dossier knowledge and is omitted when zero.

## Save layout

`Saves/Profile_N/profile.seria` is plain `.seria`; the worldviews are root `Profile` keys next to `m_cash`, `m_npcs` and the rest of the campaign state. `.seria` omits default values, so an absent key means 0.

Observed root example (`163 Highfleet/Saves/Profile_1/profile.seria`, near the end of the file):

```text
m_char_romani=1
m_char_romani_val=1
```

Observed NPC blocks under `m_npcs` contain `m_arch_*` and `m_char_*` (and `_known` when learned), for example:

```text
m_arch_kindness=2
m_char_kindness=2
```

### Editing

Keep the float within 1 of the integer level, or the next trait change will re-derive the level from the float:

```text
m_char_kindness=2
m_char_kindness_val=2
```

is a clean level 2. `m_char_kindness_val=2.5` with level 2 is level 2 plus half of the way to level 3. Do **not** set only the int: if `_val` is left at 0, the next event computes `trunc(0.25 - 2) = -2` and the level drops.

The update code does not clamp the level. The descriptions only cover `-2..2`; outside that range `Gui_DisplayTraitsByLevel` returns an empty string.

## How a dialogue action changes a trait

Bare tokens (`KINDNESS=1`, `GERAT=-1`, ...) are parsed by `Dialog_ExecuteChoiceActions` (`0x1400B1440`) and accumulated into globals `g_dialogTraitDelta0..8`. The index order is:

```text
0 FEAR   1 GERAT   2 ROMANI   3 FAITH   4 RIGHT
5 FORCE  6 WEALTH  7 KINDNESS 8 LIKE
```

`GetDialogResult_` (`0x1400A3D50`) then applies each nonzero delta. If a speaker NPC exists and the dialogue has not marked the choice as already applied, the event value is multiplied by the speaker's matching trait:

```c
delta = speaker->charKindness * eventValue;   // KINDNESS example
```

So a kind speaker (`2`) doubles the change, a neutral speaker (`0`) nullifies it and a hostile speaker (`-2`) inverts it. A per-trait positive/negative dialogue counter can subtract from the same delta before it is applied. If there is no speaker NPC, the player's delta is 0.

The actual player update is `Dialog_ChangeCharacterTraits` (`0x1400BA440`):

```c
val   += delta * 0.25f;
count  = (int)truncf(val - level);
if (count != 0) {
    level += count;
    Dialog_GivePlayerTraitMedals(traitIndex, level, count);
}
```

Consequences with a speaker trait of `+/-1`:

- `KINDNESS=1` adds `0.25` to `m_char_kindness_val`.
- 4 such points move the level by 1.
- At speaker trait `+/-2`, 2 points move the level by 1.
- At speaker trait `0`, the action does nothing.

This is a hysteresis, not a plain floor: the level only changes when the float reaches the next integer boundary. A level 1 with `val=1.75` is still level 1; `val=2.0` makes it level 2.

## `LEVEL_*` is different

`LEVEL_KINDNESS=n` (and the other `LEVEL_*` tokens) is handled in the same action parser but calls `Profile_AddMedalProgress` (`0x1401B21C0`):

```c
level += n;
val    = (float)level;
```

So it changes the level directly and **discards fractional progress**. `LEVEL_KINDNESS=1` on a level-2, `val=2.75` character produces level 3, `val=3.0`, not `val=3.75`.

`CHECK_KINDNESS` and `PRECHECK_KINDNESS` compare the token value against the **integer level**. The KINDNESS cases read `Profile+0x388` and compare `abs(value - level)`; they do not read `m_char_kindness_val`.

## Hidden or dead trait names

The parser knows more names than the eight stored traits:

- `LIKE` is accumulated as index 8 and passed to `Dialog_ChangeCharacterTraits(8, ...)`, but the switch has no case 8, so it has no persistent field.
- `ACT_WISDOM` is mapped to trait index 6, i.e. **WEALTH** (likely a rename leftover; no stock localization uses `ACT_*`). The only `WISDOM` string in the image is `ACT_WISDOM` itself; a bare `WISDOM` token has nothing to match and is not applied.
- `RESPECT` is added to the `GERAT` delta for nation 1 or the `ROMANI` delta for nation 2.
- `GOAL` is parsed but never applied.
- `HUSH=1` in the GHASH event is an event-local flag, not a trait. I found no `HASH` token in the decoded 1.163 English or Russian packs.

## Availability by level and scene

The level `.seria` files are shells. `Combat.seria`, for example, only contains:

```text
LVL_SCRIPT=SCR_COMBAT
LVL_CITY_RES_HYDROGEN=0
LVL_WIND_FORCE=3
LVL_BACKGROUND=background_mid_01
LVL_HIGH.x=1500
LVL_HIGH.y=2000
LVL_LOW.x=-1500
LVL_LOW.y=-2000
m_world=...
m_world_trade=...
```

There is no expression language and no `KINDNESS` / `CHECK_*` handling in a level file. `Screen_UpdateLevelSeria` (formerly `SomethingWithLevelSerias`, `0x1402AC970`) only dispatches `LVL_SCRIPT` to the `SCR_*` C++ flow. It contains no reference to the trait fields.

The traits belong to the global campaign `Profile`, which is not rebuilt when a level loads. Therefore:

- A stock `.seria` level **cannot** read a worldview, including `Combat.seria`.
- A code mod or hook running in **any** level can read the active `Profile` through `Get_Profile_()` and the offsets above, including in campaign combat, as long as the returned pointer is non-null.
- In skirmish mode the active profile is the skirmish profile (`g_useSkirmishProfile`), so its traits are separate from the campaign profile and are normally zero unless something sets them.

The stock readers found in 1.163 are the dialogue, event, NPC loader, campaign UI and serializer paths (`Dialog_ExecuteChoiceActions`, `GetDialogResult_`, `Dialog_ChangeCharacterTraits`, `Profile_AddMedalProgress`, `Gui_ShowCharTraitsTooltip`, `Gui_DisplayTraitsByLevel`, `voxPopuli`, `somethingLoadForTarkhan`, `Profile_RegisterProperties`, `Npc_RegisterProperties`). No combat-flow reader was found.

## Open

- Save-edit round trip and a kind/neutral/hostile speaker check not verified in play.
- Whether anything else consumes `LIKE` or `GOAL` outside the action parser was not found.
