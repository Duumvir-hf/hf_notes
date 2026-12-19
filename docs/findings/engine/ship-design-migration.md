# `migrateShipDesigns` (`0x14023cd00`) — version-change ship design migration (1.163)

Status: read-only research, 2026-12-19. 1.163 Ghidra program + 163/151 test install data.

## 1. What it is

`migrateShipDesigns` at `0x14023cd00..0x14023d440` (Ghidra old alias `loadShipBackups_`).
Sole caller `PreLoadLibraries` `0x140233710` at `0x140234903`. It **backs up and rewrites every
`Ships/*.seria`** when the stored game version differs from the current build. It is not a
locale/UI feature and takes no user input; it runs once on first launch after a version
mismatch.

## 2. Version gate

* `PreLoadLibraries` (`0x140234881..0x140234908`) compares the current version string
  (`GetGameVersionString` `0x140216140`, `sprintf("%.2f", GameVersionFloat)`, float at
  `0x1403c0de0` = 1.163 -> `"1.16"`) with the std::string global `0x1403c13d0`.
  If they differ (`String_NotEquals` / length+memcmp at `0x1402348a5..0x1402348b9`):
  `CALL 0x14023cd00` then `byte[0x143a11920]=1`.
* `0x1403c13d0` is the storage for the app property **`CORE_LAST_LOADED_VERSION`**
  (len 0x18 string at `0x140371d58`, registered by `InitializeAppProperties` `0x14023d450` at
  `0x14023df49`; storage pointer `+0x30` = `&0x1403c13d0`). Serialized as Config.ini
  `CORE_LAST_LOADED_VERSION` (e.g. `163 Highfleet/Config.ini` = `1.16`; `151 Highfleet/Config.ini`
  = `1.15`).
* `initGame` calls `PreLoadLibraries` at `0x1401a9538`; later at `0x1401acfec..0x1401ad031`
  it compares `GetGameVersionString()` with `0x1403c13d0`; if different
  (`String_NotEquals` `0x140057d00`) it copies the current version into `0x1403c13d0`
  (`0x140017d90` assign) and calls `WriteConfigIniFile` `0x14024d520`. So the migration runs
  first, then Config.ini is stamped with the new version in the same launch.
* `[0x143a11920]` is only written (`0` in `PrepareMainLoop` `0x1401adc6e`, `1` here); no reader
  found.

## 3. Test-install evidence

* `163 Highfleet`: Config.ini `1.16` = current `"1.16"` -> migration does **not** run on a normal
  launch. `Ships_backup/` empty. `Ships/` has 110+ ship files; **83 have
  `versionCompatibility=... 1.15`** and one `versionCompatibility=... 1.16` (decoded CP1251 text
  in CP1251 files; English pack value is `#RECREATE_SHIP_VERSION_COMPATIBLE` = "Compatible with
  version"). Those files were stamped by an earlier 1.151 migration (or copied).
* `151 Highfleet`: Config.ini `1.15` = its own version; `Ships_backup/` empty.
* `Objects/Designs/` has **no** `versionCompatibility` lines in 1.163 -> migration touches only
  `Ships/` (player/custom designs), never stock `Objects/Designs`.

## 4. `migrateShipDesigns` flow

1. `CreateDirectoryA("Ships_backup/")`, then `File_CopyMatchingFiles("Ships/","Ships_backup/","*.*")`
   (`0x14023cd37`/`0x14023cd4b`; full `Ships` copy, not versioned, overwritten on next migration).
2. `Profile_EnumerateSeriaFiles("Ships", &vec, 1, 1)` and `Sort_NameRecordRange` (sorted file names).
3. Swaps in a scratch `Node` (`New(0x128)`, `Node` ctor, `SetStatePushDeadList(node,2)`,
   `reflected=true`) as `Level_m_world`; saves old `Level_m_world`, restores it after the loop
   (`0x14023ce..`/end).
4. For each `Ships/*.seria` path:
   * `LoadSeriaFile(fresh Node, path)` (`0x14023ceff`). On failure skip file.
   * `vtable+0x80` (reset/init), `AssignRandomId(node,1)` `0x140280840`, `vtable+0x88`.
   * **`Ship_RecreateFromDesign` `0x14023a460`** (`CALL 0x14023a460` at `0x14023cf33`).
     If null -> log `"Error in ship conversion"` + path via `Log_DebugInfo`
     (`0x140370c40` string), then fall back to **`Ship_RecreateFromBackup` `0x14023c820`**
     (`CALL 0x14023c820` at `0x14023d084`). If that is also null ->
     log `"Error in light ship conversion"` + path (`0x140370c60`) and keep the original node
     (`node_00 = loaded node`).
   * Common tail on the result node: `vtable+0x80`, `AssignRandomId(node,1)`, `vtable+0x88`;
     if `node->childrenNumber != 0` and first child's owner `Creature` is non-null:
     `Creature_BuildCardStatsText` `0x14007c400`, `Creature_BuildImportantPartSummary`
     `0x14007bfc0`, `Creature_UpdateDesignStats` `0x140079c20`; if master Body part exists,
     class `CODE_BODY` (low nibble 0xF) and `checkShipPartFlagActive(part,0x40)` ->
     `Ship_IsGunAimedAt(part,1.0)` `0x14022bea0`; `Creature_CalculateStats` `0x14007fcf0`;
     **`ISerializable_SerializeToFile(node, path)` `0x14024e3e0`** (overwrites the file in place);
     destroy result node.
   Note: even when both conversions fail, the fallback `node_00 = loaded node` still goes
   through the tail (fresh random ids, card/stat refresh, re-serialization). Only a failed
   `LoadSeriaFile` leaves the file untouched.

## 5. `Ship_RecreateFromDesign` (`0x14023a460..0x14023c815`, old alias `memmoveMAIN`)

Full rebuild of a ship design from its saved Node through a temporary Creature:
* allocates `Creature` (`New(0x1a50)`, ctor `0x14005d390`), `+0xad4 = -1.0` side, random id;
* walks the source node's parts in order, `DefinePart` `0x14021b190` (clones the
  `Libraries/parts.seria` prototype by `m_oid`), attaches bodies through
  `Creature_CreateAndAttachBody`/`Creature_Constructor`, registers combride parts, builds the
  part tree (`RbTree_Insert`), sets flags;
* validates the slot layout against templates `MDL_BLOCK2X2_01` / `MDL_FERMA2X2_01` /
  `MDL_ROTOR2X2_01` (fail messages `RECREATE_SHIP_BRIDGE_ROTATED`, `_FRAME_ROTATED`,
  `_DIFFERENT_SLOTS`, `_DIFFERENT_TYPES`, `_NO_SLOT`, `_SLOT_OCCUPIED`, `_UNABLE_ATTACH(_A/_T)`,
  `_INNER_ERROR`, `_INCORRECT_OBJECT`);
* **angles**: per part, aircraft category (`checkShipPartFlagActive(old,0x400)`) get `-pi/2`;
  others pass the old `Body+0x138` angle through `Shipyard_RotatePart 0x1400bdad0`
  (`CALL` at `0x14023c0b5`, documented in `hf_ship_rotation/docs/DESIGN.md`), which *zeroes the
  angle when the cloned prototype's `m_ed_rotate (+0xa28)` is 0* (vanilla bug; hf_ship_rotation
  patches this site). Position is copied from old `+0x128` via `0x1400520b0` at
  `0x14023c0ba..`.
* succeeds: computes stats, `Ship_RebuildAfterPartEdit`, `Ship_CanFireAt`, applies design
  `GetValue`/`Part_IsFuelOrAmmoContainer`, rebuilds global body array, allocates a fresh Node
  (0x128), copies source name, moves rebuilt subtree into it, sets
  `Creature.versionCompatibility = localized "RECREATE_SHIP_VERSION_COMPATIBLE" ("Compatible with
  version") + " " + GetGameVersionString()` (e.g. `Compatible with version 1.16`), returns
  the new Node. On validation/attachment failure returns null (after setting
  `shipConvertionError` / logging error keys).
* `RECREATE_SHIP_VERSION_COMPATIBLE` localized string is `0x140370df0`; `versionCompatibility`
  is the Creature field registered by `Creature_RegisterProperties` `0x140077741`
  (`0x140355a30`), written into `Ships/*.seria` as `versionCompatibility=...`.

## 6. `Ship_RecreateFromBackup` (`0x14023c820..0x14023ccfa`, "light conversion")

Fallback conversion using the already-loaded node (does **not** read `Ships_backup`):
* validates `param_1` and its first selectable part (`Body_FindFirstSelectablePart`, low nibble
  code 0xF), collects the children `Link`s and `APP_MoveVolume`s them into `Level_m_world`;
* `Ship_RebuildAfterPartEdit`, `Creature_CalculateStats`, `Creature_BroadcastCommand(190,3)`,
  gun aim if master flag 0x40, allocates a Node and copies the old name, moves the volume back
  against the backup record; on failure destroys the node, appends `"(6)"` to localized
  `RECREATE_SHIP_INNER_ERROR` into `creature->shipConvertionError` and logs; returns
  `param_1` on success or null.

## 7. What is rewritten / risks

* **Rewrite scope**: every `Ships/*.seria` on a version mismatch, in place (old copy in
  `Ships_backup/`); `Objects/Designs/` and saves untouched. `m_name` preserved; ids regenerated
  (`AssignRandomId` on input and result); positions copied from old `+0x128`; per-part fields not
  part of the rebuilt Body/Creature prototype-and-angle path may be reset/normalized by the
  conversion; `versionCompatibility` stamped with current version; card stats + `Creature`
  stats recomputed. `m_tele_*` keys are Stats/OL fields (not ship design), so unaffected
  directly; `m_slots`/slots are validated/rebuilt by `Ship_RecreateFromDesign` and a mismatch
  falls back to `Ship_RecreateFromBackup` (keeping loaded bodies), then to the kept original
  node (still re-serialized).
* **Rotated guns/engines**: vanilla `Ship_RecreateFromDesign` zeroes `m_angle` for parts whose
  prototype `m_ed_rotate == 0` (see hf_ship_rotation; fixed by its conversion patch at
  `0x14023c0b5` when that mod is active during the launch).
* **Modded part OIDs** (`hf_media_loader` module parts merged into `Libraries/parts.seria`):
  `DefinePart` clones by `m_oid` from the loaded parts library; if the module merge has already
  run before `PreLoadLibraries`, they resolve; otherwise conversion fails and the fallback
  `Ship_RecreateFromBackup` path keeps the loaded bodies. Multi-joint/custom slot layouts can
  trip the slot validation and use the fallback.
* **Extended-editor ship saves** live in `Ships/*.seria` and are in scope; they get random ids
  refreshed, stats/card recomputed, `versionCompatibility` stamped. Do not change
  `CORE_LAST_LOADED_VERSION` on a shared install unless a migration is wanted.
* **Is it currently active?** On `163 Highfleet` with Config.ini `1.16` the gate is equal ->
  no. It only runs on first 1.163 launch with an old `CORE_LAST_LOADED_VERSION` (e.g. copied
  1.151 Config `1.15`).
* **Locales**: no string containing `migrat` exists in 1.163/1.151 unpacked programs or decoded
  `english/russian.seria` packs (raw 151/163 exe scans too). The user-remembered strings are
  most likely `#RECREATE_SHIP_VERSION_COMPATIBLE` / the `versionCompatibility` line written into
  ship files ("Compatible with version 1.15/1.16"), or the `RECREATE_SHIP_*` error keys
  (`english.seria` lines 4061-4072).

## 8. Related fields / functions

* `shipConvertionError` (`0x140353568`, English key?): field serialized in
  `Body_SerializeHeader` `0x140051345` / deserialized `Body_DeserializeHeaderProperty`
  `0x140027a03`.
* `versionCompatibility`: Creature property (`0x140077741`, `0x140355a30`).
* `GetGameVersionString` `0x140216140`, `GameVersionFloat` `0x1403c0de0` (1.163 -> "1.16").
* `String_NotEquals` `0x140057d00`, `WriteConfigIniFile` `0x14024d520`.
* `PreLoadLibraries` call site `0x140234903`; `initGame` `0x1401a9538` call and version update
  `0x1401acfec..0x1401ad031`.
* Old docs: `ds4-builtin.md` §6.7 had a guess "restore/migrate from Ships_backup"; corrected:
  it rewrites all ships from the current part library, it does not restore from backup.
  `hf_ship_rotation/docs/DESIGN.md` covers the conversion angle path.

## 9. Follow-up ideas (not implemented, per request)

* If a guard/log is wanted: hook `PreLoadLibraries` `0x140234903` or `migrateShipDesigns`
  entry to log before/after; avoid changing `CORE_LAST_LOADED_VERSION` except when explicitly
  intended. No code changes made in this pass.
