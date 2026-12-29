# Empty city name bug: the `0xCCEGIDDO` city-name entry (1.163, also 1.151)

Status: cause and display path read from the 1.163 Ghidra program on 2026-12-29; a
blank city label was observed in play ([game]). 1.151 has the same corrupted literal
bytes ([file]). Tags: [code] [file] [game].

## Short answer

Every new campaign generates one city whose name is `0xCC` + `EGIDDO` instead of
`MEGIDDO`. The city-name vector entry in `initGame` carries byte `0xCC` (CP1251 Cyrillic
capital Em / CP1252 `U+00CC`) as its first character, while the locale only has the
ASCII-`M` key `#LOCATION_NAME_MEGIDDO`. `Location_DisplayNameOnUI` builds
`LOCATION_NAME_` + the raw city name, `Gui_LookupStringByKey` misses and clears the
output string, so the map draws an empty city label.

## 1. The corrupted city name entry

`initGame` (`0x1401a94d0`) fills the city-name vector `DAT_143a1c350..DAT_143a1c358`
(0x20-byte stride, 108 entries) in order. Most entries are pushed with
`EscadraName_AssignFromCStr` + `VectorString_MovePushBack` (`0x1400b8d30`); the first
four are inline immediates (`GOLBAGAZ`, `NARAD`, `KUWA`, `ARK`).

Entry **index 86** uses the literal at `0x14036b210`, loaded in `initGame` at
`0x1401aaa60` (`LEA RDX,[0x14036b210]`). Its bytes are:

```
CC 45 47 49 44 44 4F 00
```

i.e. `0xCC` + `EGIDDO`, not ASCII `M` (`0x4D`) + `EGIDDO`. Neighbouring vector entries
are index 84 `KIRIATH`, 85 `KUSH`, **86 `[0xCC]EGIDDO`**, 87 `MOAB`. In CP1251 the
`0xCC` byte is Cyrillic capital `М` (U+041C); in CP1252 it is `Ì` (U+00CC). This looks
like a source-level encoding typo for `MEGIDDO`.

Strict byte comparison of all 108 vector names against the 116 `#LOCATION_NAME_*` keys
in `dialogdecoder/english.seria` (CP1252) and `dialogdecoder/russian.seria` (CP1251):
index 86 is the **only** name with no matching locale key. Both locales do contain
`#LOCATION_NAME_MEGIDDO` with the Latin `M`: `MEGIDDO` in English and `МЕГИДДО` in
Russian. Locale keys not produced by this vector: `MEGIDDO` (the intended key for index
86), the unused names `ELI`, `KALHU`, `SHIMRI`, `MELKA`, `HAMAT`, and the special `UR`,
`KHIVA`, `HIDDEN`.

Version check: both 1.151 executables (`151 Highfleet/Highfleet.exe` and
`Highfleetcracked.exe`, file offset `0x33CD91`) and both 1.163 executables
(`163 Highfleet/Highfleet.exe` and `Highfleetcracked.exe`, file offset `0x369C11`) carry
the same `CC 45 47 49 44 44 4F 00` literal surrounded by the same names.

## 2. How many names are used (so index 86 is always reached)

The new-campaign world generator `restOfEventsPrologueAntIsaiah` (`0x14028de70`, sole
caller `Profile_ResetForNewGame` `0x1402a37c0` at `0x1402a6f15`) resets the city-name
counter `DAT_143a11938 = 0` at `0x14028deeb`. `GetCityName` (`0x140219640`) returns
vector entries in order while `counter < (end - begin) >> 5` (108); past that it would
fall back to `"A"` + the decimal counter. That fallback is not reached in a normal new
campaign: the generator makes **100** `GetCityName` calls.

| city group | site / count formula | name indices |
|---|---|---|
| `UR` | `Location_CreateCity` at `0x14028e725`, literal name | none |
| `KHIVA` | `Location_CreateCity` at `0x14028e8b9`, literal name | none |
| 6 HQ-ring cities | loop `0x14028ead0..0x14028ed7b` | 0..5 |
| first grid | `(uint)((7000/1200)*(5500/1200))` = 26, loop `0x14028ed81..0x14028f0a8` | 6..31 |
| second grid | `(uint)((5600/1150)*(16100/1150))` = 68, loop starting `0x14028f0ad` | 32..99 |

Index 86 is the 55th city of the second grid (the 87th `GetCityName` call). The counts
do not depend on difficulty or RNG, so every normal new campaign creates exactly one
city with this name (102 locations total with `UR`, `KHIVA` and the 100 named cities).
Which map position it lands on depends on placement, which is why it is easy to see as
"sometimes a city has no name".

Related generation details: [group-counts.md](group-counts.md),
[enemy-ship-pools.md](enemy-ship-pools.md).

## 3. Display path (why a miss becomes a blank name)

1. The map label is drawn by `displayCityOnMap` (`0x1401058b0`). At `0x140105e8f` it
   calls `[RAX+0x158]` with `RCX = RDI` (the Location node).
2. That is vtable slot 43 of Location: vtable `0x14035e670 + 0x158 = 0x14035e7c8`,
   whose function pointer is `0x1400f3b20` = `Location_DisplayNameOnUI`.
3. `Location_DisplayNameOnUI` concatenates the literal `"LOCATION_NAME_"` at
   `0x140360150` with `location->name` at `+0xc8` using `String_ConstructFromTwoParts`
   (`0x140015570`), then calls `Gui_DisplayStringOnUI` (`0x1401ae060`) ->
   `Gui_LookupStringByKey` (`0x1401ae090`).
4. `Gui_LookupStringByKey` hashes the raw key bytes (FNV-1a 64) into
   `g_dialogueStringTable`; on a miss it sets the destination to length 0 and an empty
   string. The key `LOCATION_NAME_` + `CC 45 47 49 44 44 4F` is absent from the locale
   table, so the map draws an empty label.

`location->name` itself is never drawn raw here; all display goes through the
`LOCATION_NAME_` lookup.

## 4. Fixes / workarounds (not applied in this note)

**Root byte patch.** Change the single byte at `0x14036b210` from `0xCC` to `0x4D`
(ASCII `M`). File offsets: 1.163 `0x369C11`, 1.151 `0x33CD91`. This makes the generated
name `MEGIDDO`, matching the existing locale key in both languages.

**Locale alias** (no exe change). Add a key with the exact bytes the exe produces:
`LOCATION_NAME_` + `0xCC` + `EGIDDO` (key hex
`23 4C 4F 43 41 54 49 4F 4E 5F 4E 41 4D 45 5F CC 45 47 49 44 44 4F`), with the display
text as its value.

- `english.seria` is CP1252: `0xCC` is the single character U+00CC (Latin capital I
  with grave, `Ì`). The line is `#LOCATION_NAME_<U+00CC>EGIDDO<TAB>MEGIDDO`. Do not
  write it as UTF-8 `C3 8C`; edit the legacy-encoded file or use the `seria.ps1 -Utf8`
  workflow, where the UTF-8 working copy holds U+00CC and the encode step converts it
  back to the single byte `0xCC`.
- `russian.seria` is CP1251: `0xCC` is Cyrillic capital Em (U+041C, `М`); the line is
  `#LOCATION_NAME_<U+041C>EGIDDO<TAB>МЕГИДДО` (first character Cyrillic, `EGIDDO` ASCII).
- Keep the existing Latin-`M` `#LOCATION_NAME_MEGIDDO` entries; the two keys differ by
  one byte and can coexist in the table.

Both changes were read from the code; neither was played after the edit in this note.
After either fix, a new campaign's 87th generated city should show `MEGIDDO` instead of
a blank label; existing saves that already carry the `0xCCEGIDDO` name should also
pick up the locale alias because the lookup is done at draw time.
