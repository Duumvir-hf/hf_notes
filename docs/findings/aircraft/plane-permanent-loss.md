# Making a shot-down carrier plane permanently lost (1.163)

Read-only Ghidra session, 2026-12-12, program `Highfleet.exe.unpacked.exe v1.163` (image base `0x140000000`), verified before and after the work with `currentProgram.getName()`.
Nothing was renamed, plated or saved. Tags: **[code]** = read in decompile/disassembly/instruction scan, **[mod]** = existing mod code in this workspace, **[open]** = not established.

Question asked: a mod flies a carrier's planes in a tactical battle while the carrier itself never enters the level; when a plane is shot down, the fleet's ship record must keep fewer planes for the rest of the campaign (ideally in the save file).

---

## 0. Short answers

1. **Identity:** for an expanded record the battle does **not** build a fresh creature from a design. `deployFromReserve` `0x1402d6e90` pops the front of the reserve list `0x147fc73b0` and calls `Creature_SpawnFromTemplate` `0x1402672c0`, which **moves the record's own part objects** into the level and returns the creature that already owned them. The `Property` wrapper node is consumed; on return `Ship_ExtractFromBattle` `0x14020ef30` builds a new wrapper node around the same parts. Only *compact* records (negative `Creature+0xc80` load time) are first re-cloned from the ship library by `Escadra_RebuildMembersFromTemplates` `0x1400f9460`. **[code]**
2. **Persistence:** a destroyed part is **omitted** from the save, not written as dead and not restored to full health. `Body_CollectSubtreeLinks` `0x14001cfa0` returns immediately for a part whose state `+0x48` is 0, and `Body::SerializeHeader` `0x14004f010` has **no property for the node state at all** (it does write `m_health` `+0x2c8` and `m_health_max` `+0x2cc`, so partial damage persists). The real "restored to full" risk is the unload helper, not the serializer (section 2.4). **[code]**
3. **Destroying one part outside combat:** the game's own route is `Escadra_ApplyBlastDamage` `0x1400f0cc0` → `Ship_ApplyStrategicBlastDamage` `0x1400e6aa0`, which subtracts `*(f32*)(part+0x2c8)` and, at `<= 0`, writes 0 and calls the part's vtable slot **`+0x48` = `Thunk_BodyKill` `0x140049ea0`**, then `Creature_CalculateStats`. A mod can do exactly that for one logic-500 plane part. It is safe on a record that is not in the level: the game does it itself on the strategic map, and CCU shelling does it on campaign records. **[code] [mod]**
4. **Vanilla plane loss:** a launched plane **is** the carrier's plane part (`Aircraft_ArmAndLaunch` detaches the part from its master and adds it to the level world), so when it is destroyed the record's part dies with it, disappears from `parts`, from the hangar vector and from the save. Nothing on the return path resurrects a dead plane. **[code]**
5. **Precedent:** `highfleet-allies/ccu/src/shelling/strike.rs` already applies persistent part damage and part removal to campaign ship records (health write + vtable `+0x48` kill + `Creature_CalculateStats` + clearing `Escadra+0x52c`). **[mod]**

---

## 1. Identity: what the battle spawns, and what happens to it afterwards

### 1.1 `deployFromReserve` `0x1402d6e90` **[code]**

```c
lVar8 = param_1[1];                       // reserve list 0x147fc73b0 (std::list)
...
lVar8  = *(longlong *)*param_1;           // front node of the list
pNVar3 = *(Node **)(lVar8 + 0x18);        // the Property* stored at node +0x18
this   = Node_GetFirstChildOwner(pNVar3); // the Creature behind that property
List_UnlinkAndFreeNode(param_1);
if (this != NULL && this->m_moral != 0.0) {
  if (Creature_IsAliveWithCombatValue(this)) ...
  Creature_ComputeBoundsInRect(pos, this, ...);   // bounds from the LIVE record
  pNVar3 = Creature_SpawnFromTemplate(pNVar3, param_3, 0, 0);
  ... +0x15fc, +0xbc4 (aggression), ShipLink_SnapAllBodies, roster append,
      +0xd70 = 1, Profile_SetControlledShip, SetLink(0x143a1c260 + slot*0x18, node),
      pickRetreatPoint, append to the global creature list 0x143faa5d8
}
```

The creature read through `Node_GetFirstChildOwner` is used for the alive test and the placement bounds, and the **same `Property*`** is then handed to the spawner. So the reserve entry and the fleet record are the same object.

### 1.2 `Creature_SpawnFromTemplate` `0x1402672c0` **[code]**

```c
plVar10 = *(longlong **)param_1[0x20];        // the template's child list (+0x100)
do { ... Link_ConstructFromBody(&local_40, child); push into local_58; ... } while (walk);
Roster_GetBounds(&local_58, param_2);
APP_MoveVolume(&local_58, Level_m_world);     // the SAME parts move into the level world
(**(code **)(*param_1 + 0x48))(param_1);      // the template Property wrapper is destroyed
this = (Creature *)((local_58.begin)->node->owner).node;   // owner of the first part
if (this != NULL) {
  safeSetBodyPosition(this, 0, 0);
  Creature::Creature_CalculateStats(this, 0, 0);
  Ship_SelectWeaponGroupByPriority / ResetChildAlpha / EnablePartsWithWeapons /
  EnablePartsWithSensors / SetSensorPartsEnabled / EnablePartsWithPower /
  ResetLaunchItemField80c / per-gun ammo reset / Hull_CreateAntennaChain for logic 900 /
  landing lights (param_4) / fuel refresh / vtable+0x10 / clock stamp
}
```

**Consequence:** no design lookup, no clone. The deployed creature is the campaign record's creature and its parts are the campaign record's parts; only the `Property` wrapper is consumed. The spawner returns `owner(first part)`, i.e. the creature.

**Exception (compact records):** `Escadra_RebuildMembersFromTemplates` / `ExpandFleetShips` `0x1400f9460` is called by `UpdateStrategicFleet` (`0x14011471e`, `0x140114274`, `0x1401144de`, …), `TryLaunchAiAircraftGroup`, `changeAircraftState?`, `Screen_UpdateLevelSeria`, `GUI_ClickFunc` and `Escadra_ApplyBlastDamage`; it clones full designs through `Ship_CloneDesignAndInit` `0x140209b00` for records whose `Creature+0xc80` load time is negative (see CCU `is_expanded`).

### 1.3 Battle end: `Ship_ExtractFromBattle` `0x14020ef30` **[code]**

Callers: `battleManagerTick` `0x1402cc3b3`, `retreatPointCheck` `0x1402cbc60`, `Fleet_SetVolume` `0x14020eb20`, `Creature_OnDestroyed` `0x140210620`, `SCR_COMBAT_TickWaveSpawner`, the skirmish ticks, `GUI_ClickFunc`, Shipworks.

* **Alive path:** detach the creature and every part from the global node, hand the parts to `CURRENT_LOCATION->worldTrade` / `Level_m_world_trade` (or the location shop), then `Creature_CalculateStats(creature, 0, 0)`.
* **Dead / dismantled path** (`m_tele_dynamic == 0` or state 6/7, not skirmish/cached profile):
  `Body_RebuildSubtreeList(&creature->base, &vec, 1, 1)` → `Creature_ResetToDesign` → `ReturnCreatureGunAmmoToInventory` → `Creature_AddFuel` → `MakeGlobal(profile, flag, 0)` → per part: antenna parts (logic `0x38e`) destroyed, others flagged → **a new `Node(0x128)` named after the ship is created, `APP_MoveVolume(vec, newNode)` moves the parts into it, and that node is appended to `creature->m_escadra` (`+0xa70`)** → `Profile_ReplaceControlledShip(profile, 0, creature)` and the creature's global-list link is cleared.

So after a battle the fleet holds a **fresh wrapper node around the same part objects**; the parts (and their damage) are what survives.

### 1.4 `SCR_COMBAT_ReturnToMap` `0x1402ce060` **[code]**

* Property nodes of both side vectors whose `Node_GetFirstChildOwner` is null are collected and destroyed through their vtable `+0x48`.
* `Creature_RestoreDetachedParts` `0x140062e10` is called **on every live creature of the global creature list** (`0x143faa5d8`) when `DAT_147fc6fb6 == 0` (not started from the editor).
* The roster `0x147fc7590` and the enemy vector `0x147fc73d8` are unlinked; `Fleet_SetVolume(0)` runs.
* `PropertyList_RemoveDeadCraft` `0x1400f0fb0` runs on **every escadra of the enemy side vector `0x143a159c0`**.
* `ReturnCreatureGunAmmoToInventory`, `Escadra_DistributeCrewPoints`, `MapUi_SelectFleet`, `COMBAT_COUNT` trigger.

`SCR_COMBAT_SKIRMISH_ReturnShips` `0x1402ce8f0` and `SCR_COMBAT_SKIRMISH_PVP_ReturnShips` `0x1402ceee0` call the same `Creature_RestoreDetachedParts` (xrefs `0x1402ceb24`, `0x1402cefff`); the missile teardown `0x1402d4f20` and `MapCraft_ReturnChildrenToParent` `0x1402cb6a0` too.

### 1.5 `Creature_RestoreDetachedParts` `0x140062e10` (the note's "Body_RestoreDestroyedParts") **[code]**

```c
Creature_BuildPartLinkGroups(param_1);
pLVar5 = param_1->field87_0x1528.begin;  pLVar4 = param_1->field87_0x1528.end;   // +0x1528 / +0x1530
for each entry (backwards):
  part = entry.node;
  if (part != NULL && part->state != 0 && part->logic == 500) {          // alive planes only
    if (0.0 < param_1->m_alignment) { part->refuelCounter = 36000.0; Loadout_ApplyAmmo(profile); }
    part->isLoot = 1; part->layer = 2;
    SetLink(&part->logicL1Saved, NULL); part->logicActive = 0; part->logicState = 0; part->meta = 0;
    if (!Creature_RefreshPartFromDefinition(param_1, part, 1) &&
        !Creature_RefreshPartFromDefinition(param_1, part, 0)) {
      escadra = param_1->m_escadra.node;                      // +0xa70
      if (escadra == NULL) part->vtable[+0x8](part); else Body_ResetPartToDefinition(escadra, part);
    }
  }
  Link_UnlinkFromNode(end - 1); end -= 1;                     // every entry is dropped
```

* Dead entries (`state == 0`) are **not** restored, only unlinked.
* `Creature_RefreshPartFromDefinition` `0x140060a60`: rebuilds the part link groups, `DefinePart(ALL_PARTS, oid, 0, 1)`, copies the definition's `+0x2cc` into `healthMax` and rescales `health` by the old ratio, offers the body to each group (`PartGroup_AttachMatchingUnlinkedBody`), then `SetLink(part->owner, creature)` and `CalculateStats`.
* `Body_ResetPartToDefinition` `0x1400e9100`: detach, `Shop_ReturnItemToPlayer`, clear flags and links, `DefinePart`, **`health = healthMax = definition +0x2cc`** (full health).

**[open] A full instruction scan of all 5443 functions for the displacements `0x1528`, `0x1530` and `0x1538` found no writer of that vector.** It is only zeroed by `Creature_Constructor` / `Creature_CopyConstructor`, popped by `Creature_RestoreDetachedParts`, pruned by `Creature_AccumulatePartStats` (`0x140071d40`: entries whose node is null or `state == 0` are removed) and read by `Input_KeyUp` (`0x14018a822`). So in 1.163 the detached-part list looks vestigial, and **I could not establish the vanilla mechanism that returns a surviving launched plane to its carrier.** That does not affect the recommendation (a dead part is never restored by this function), but it does mean "surviving planes come back" is unproven here.

---

## 2. How part damage and destroyed parts persist

### 2.1 Save path **[code]**

`Profile::Save` `0x1402a73a0`:

```c
for each saved ship link:
  Body_RebuildSubtreeList(ship_root_body, &vec, 1, 1);      // collect the part subtree
  node = New(0x128); Node::Node(node); name = <ship name> + "_root";
  APP_MoveVolume(&vec, node);                                 // MOVES the parts into the node
  properties->vtable[+0x10](properties, node, 0, 0);          // append to the ship's property list
... ISerializable_SerializeToFile(&profile->base, path);
```

`Body_RebuildSubtreeList` `0x140048500` climbs the master chain (`+0x88`) to the root body, calls `Body_CollectSubtreeLinks`, then clears the collected mark `+0x388`.

### 2.2 `Body_CollectSubtreeLinks` `0x14001cfa0` — the filter **[code]**

```c
if (9999 < DAT_1403c66f8) return;
if ((this->base).state == 0) return;                     // <-- DEAD PARTS ARE SKIPPED
if (requireVisible && vtable[...](this) == 0) return;    // visibility check, not decoded
if (this->field85_0x388[0] != 0) return;                 // already collected
if (followMaster) { collect only when master is null or a plain Node }
push Link; mark +0x388 = 1; record in DAT_1403d9f80;
recurse over this->children (+0x100) and over joints (type != 3, both ends, climbed to their roots)
```

`Creature_CalculateStats` `0x14007fcf0` uses the same collector with `(0, 1)` to rebuild `creature->parts` (`+0x1330`), then `SetLink(part + 0xb0, this)` for every part and `Creature_AccumulatePartStats` for every body.

### 2.3 What `Body::SerializeHeader` `0x14004f010` writes **[code]**

The function is 0x2407 bytes, over the decompile limit, so it was read by instruction scan plus string references. Offsets hit: `MOVSS XMM6,[RDI+0x2c8]` (`0x14004fd54`), `MOVSS XMM6,[RDI+0x2cc]` (`0x14004fda0`), `MOV EBX,[RDI+0x3c4]` (`0x14004ff0a`). Property names present include `m_health`, `m_health_max`, `m_logic`, `m_logic_active`, `m_logic_l1_saved.id`, `m_logic_s1`, `m_oid`, `m_layer`, `m_meta`, `m_slots`, `m_sectors`, `m_routs`, `m_ttl`, `m_weapon_ammo*`, `m_mdl_*`, `aircraftLogic`, `craftActivated`, `refuelCounter`, `repairType`, `is_loot`, `m_position/m_velocity/m_angle`, `m_center`, `m_scale`, `m_mass`, `m_density`, `m_friction`, `m_burn_hp`, `m_explosive*`, `m_mesh`, `m_sprites`, `m_stage`, `m_spasmcode`, …

**There is no property for the node state `+0x48`** (no `m_state` / `m_alive` in the string set).

### 2.4 Answer **[code]**

* A **destroyed** part (`+0x48 == 0`) is **(b) omitted**: it is not collected into `creature->parts`, not collected into the save vector, and the state flag is not a serializable property anyway.
* A **damaged but alive** part keeps its reduced `m_health` `+0x2c8` (this is what CCU shelling relies on).
* Nothing in the save path resets health to full. The "**(c) restored to full health**" risk is a different mechanism: `UpdateStrategicFleet`'s unload helper at `0x1401126ec` can replace an expanded ship with a **compact design** (`0x140111f3e`) when `Escadra+0x52c` (`canBeUnloaded`, serialized by `Escadra_RegisterProperties` `0x14010085b`) is set and the deadline has expired; its gate reads the timed `m_damageCounter`, not each part's HP. Clearing that byte keeps the full native record. **[mod]** (`ccu/src/shelling/strike.rs::preserve_garrison_damage`, `docs/strategic-shelling.md` "Native integration".)

### 2.5 Derived plane stock **[code]**

`Creature_AccumulatePartStats` `0x140071380` (called per body from `CalculateStats`):

```c
if (node[3].field2_0x4c == 500) {                       // part+0x3c4 == 500 (plane)
  m_tele_firepower_crafts += 1.0;
  push Link into this->craftHangars (+0x14c8 / +0x14d0 / +0x14e0?) -- the plane vector;
  m_tele_crafts = (end - begin) / 0x18;                 // the count read as +0x17dc by the mods
}
...
// prune the detached-part vector +0x1528: drop entries with node == NULL or node->state == 0
```

`Creature_ResetStatAccumulators` `0x140061e70` unlinks every entry of `+0x14c8..+0x14d0` (`CALL 0x140194d20` per 0x18-byte entry, `0x1400624c0..0x1400624cf`) and resets `end = begin` before the rebuild.

So the plane stock is **purely derived from the live parts of the subtree**: kill one plane part, call `CalculateStats`, and `parts`, `+0x14c8` and `+0x17dc` all lose it, and the next save omits it.

---

## 3. The game's own way to destroy or remove one part outside combat damage

### 3.1 Body vtable `0x140352a30` **[code]**

| slot | target | role |
|---|---|---|
| `+0x40` | `KillAndQueueDead` `0x1402805e0` | `(this, removeFromMaster)`: kills children in `+0x100`, calls vtable `+0x68` when the flag is set, clears the links at `+0x50`/`+0x58`, sets `+0x48 = 0`, pushes the node onto the dead list `0x143a2de10` |
| **`+0x48`** | **`Thunk_BodyKill` `0x140049ea0`** | the non-explosive removal: frees a projectile state for logic 900, calls vtable `+0x298` when `field413_0x9c4+0xc != 0`, queues every live joint dead, then `Node_KillSelf` |
| `+0x60` | `remove` `0x14004ba00` | detach a child body from this node (re-projects position/angle, stage offset) |
| `+0x68` | `0x140281080` | detach **self** from the master: `master->vtable[+0x60](master, this)`; returns 1 when there is no master |
| `+0x78` | `Node_IsStateActive` `0x140005e60` | |
| `+0x80` | `Body_Relink` `0x14004b880` | |
| `+0x98` | `Body_DestroyPhysics` `0x140024f70` | |

`Node_KillSelf` `0x1402805d0` calls the node's kill slot with the delete flag `1`, i.e. `KillAndQueueDead(part, 1)`.

Dead-node collection: `CollectDeadNodes` `0x1401be250` (once per frame from PreTask at `0x140287154`) frees a node **only when `node+0x88` (master) is 0**; otherwise it logs the fatal `ERR: Collect_dead node with m_master = 1` (`findings/crashes/collect-dead-crash.md`). Because `KillAndQueueDead(part, 1)` detaches from the master first, a killed part is collectable.

### 3.2 The native out-of-combat damage route **[code]**

`Escadra_ApplyBlastDamage` `0x1400f0cc0` (fleet, explosive, distance, angle, all_ships):

```c
Escadra_RebuildMembersFromTemplates();                    // 0x1400f9460
*(float *)(fleet + 0x528) = g_strategicHours + 24.0;
for each property of the fleet (or one random):
    Ship_ApplyStrategicBlastDamage(&ctx, property);        // 0x1400e6aa0
for each collected property: (**(code**)(*(longlong*)prop + 0x48))();   // kill the record
rescueMinigame_(fleet + 0x150, 0, node); setMissionBackground?();
PropertyList_RemoveDeadCraft(fleet);                       // 0x1400f0fb0
```

`Ship_ApplyStrategicBlastDamage` `0x1400e6aa0` — the exact per-part sequence:

```c
creature = Node_GetFirstChildOwner(property);
root     = Node_GetRootPart(creature);
intensity = Math_InverseCubeFalloffCapped(explosive, distance, cap);   // 999 for AI, 50 for the player
// snapshot every part of creature->parts with state != 0 and code not frame / not creature
// (geometry through vtable +0xe8 get_world_pos; damage budget per part)
do {
  *(float *)(part + 0x2c8) = *(float *)(part + 0x2c8) - damage;       // subtract HP directly
  if (*(float *)(part + 0x2c8) <= 0.0 && creature->base.master.node != part) {   // never the root part
    *(undefined4 *)(part + 0x2c8) = 0;                                  // health = 0
    (**(code **)(*(longlong *)part + 0x48))(part);                     // Thunk_BodyKill
  }
} while (next part);
if (root is a frame) BreakUpFrame(root, 1);
// orphaned children: vtable +0x68 (detach), joints queued dead, re-added through ctx->node->vtable+0x50
Creature::Creature_CalculateStats(creature, 0, 0);
if (a part was killed || creature->m_tele_dynamic == 0.0) {
  Shipworks_TransferPartToShip(creature, ctx->node);
  ... push the Property into the caller's list (later killed through vtable +0x48)
}
```

`PropertyList_RemoveDeadCraft` `0x1400f0fb0`: for every property of an escadra it runs `CalculateStats`, and destroys (vtable `+0x8`) the records whose creature is null, has `m_tele_airspeed <= 0`, or `m_tele_dynamic < 0.5 * m_init_dynamic`; then `Escadra_RecalculateAggregateStats`. This is the game's "remove a ship record that can no longer fly".

### 3.3 Sequence a mod can use for one logic-500 plane part **[code]**

For the carrier record `S` (Creature) and one of its plane parts `P`:

1. Revalidate: `S+0x28 & 0x2f == 0x2f` (creature class bits), `P` is an entry of `S->parts` (`+0x1330`, stride `0x18`, node at `+8`) with `P+0xb8 == S` (owner), `P+0x3c4 == 500`, `P+0x48 != 0`.
2. `*(f32*)(P + 0x2c8) = 0.0;` (health, `offset_of!(Body, health)`).
3. `P->vtable[+0x48](P)` = `Thunk_BodyKill(P)` (`0x140049ea0`). **Not** `Body_DieExplode` (vtable `+0x200`, `0x140023ac0`): that is the combat death — it writes the TADS damage message, may call `Body_Explode`, spawns rupture debris/shells/particles and ends on the node kill.
4. `Creature_CalculateStats(S, 1, 0)` (`0x14007fcf0`) to rebuild `parts`, unlink the stale hangar entry and refresh `+0x14c8` / `+0x17dc`. Without this the dead node's `Link` stays in `+0x14c8` until the next stats pass, and readers (`PlayerLaunchPlane`, `Creature_BuildCardStatsText`, `Hud_DrawIncomingShellWarnings`, `CreateMapAircraftGroup`) would touch it.
5. Re-read `*(u32*)(S + 0x17dc)` and `+0x14c8..+0x14d0` to confirm.

Guard used by CCU and worth copying: if `P` still owns live children (`Node::children` at `+0x100`, length != 0) zero the health but **do not** call `Thunk_BodyKill`, because `KillAndQueueDead` kills every child in `+0x100`.

**Is it safe while the ship is not in the battle level?** Yes, by the game's own usage: `Ship_ApplyStrategicBlastDamage` runs on strategic-map records (no level) and does exactly steps 2–4, and CCU shelling does the same on campaign records after the raid has returned (`ccu/src/shelling/strike.rs`). The kill detaches the part from its master, so the dead-node collector's "master must be 0" rule is satisfied. **[code] [mod]** — the mod's own plane case has not been run yet.

---

## 4. What the game does to a carrier's plane parts when a launched plane is destroyed

**[code]**

1. `PlayerLaunchPlane` `0x14007a4c0` (from `Input_KeyUp` `0x14018a815`) walks `carrier+0x14c8` and picks a plane part with `state != 0`, `repairType != 1`, `craftActivated != 0`, `*(f32*)(part+0x820) == 1.0` and `refuelCounter == 0.0`; frees its `AircraftLogic` (`+0xa20`); `Body_AssignAircraftSlots` `0x140051580`; then `Aircraft_ArmAndLaunch(plane, carrier, *(carrier+0xb00), pos, bounds, 1.0)`.
2. `Aircraft_ArmAndLaunch` `0x14002e930` ends with:

```c
SetLink((Link *)(param_1 + 0x95), param_2);            // plane+0x4a8 = launching ship
...
(**(code **)(*param_1 + 0x68))(param_1);               // detach the part from its master
(**(code **)(*Level_m_world + 0x50))(Level_m_world, param_1, 0, 0);   // add it to the level world
```

**The flying plane is the carrier's own part object.** There is no separate spawned body, and nothing is pushed into the carrier's `+0x1528` list (see 1.5).
3. When it is shot down: health reaches 0 → `Body_DieExplode` (vtable `+0x200`) → node kill → `+0x48 = 0`, master already 0 → `CollectDeadNodes` frees it. The carrier's subtree no longer contains it, so the next `CalculateStats` drops it from `parts`, from `craftHangars` `+0x14c8` and from `m_tele_crafts` `+0x17dc`, and the next `Profile::Save` omits it (2.2).
4. `Creature_RestoreDetachedParts` (1.5) restores only entries that are still alive, and only from a list that has no writer in this image — so it can never resurrect a destroyed plane.

**Net:** in vanilla a destroyed carrier plane is lost for good, and that is a side effect of the fact that the deployed plane is the record's part. A mod that flies standalone/cloned planes has to reproduce the effect on the record itself.

---

## 5. Existing precedent in this workspace

### 5.1 `highfleet-allies/ccu/src/shelling/strike.rs` (CCU strategic shelling) **[mod]**

* `write_part_health(part, after, kill_natively)` (line 607): writes `Body::health` (`+0x2c8`) with `write_unaligned`; when `after == 0.0 && kill_natively` it **calls the part's own vtable slot `KILL_SLOT = 0x48`** after zeroing the health — the same call `Ship_ApplyStrategicBlastDamage` makes.
* `CalculatedDamage::commit` (line 494): revalidates every part against `creature_parts(ship)` (Creature::parts, owner `+0xb8 == ship`, `Node::id` `+0x78`), writes survivors first, then kills destroyed parts **deepest first** (`part_depth` over `Node::master` `+0x88`) so `KillAndQueueDead` cannot wipe surviving children of a destroyed parent; stops as soon as the ship is gone; finally calls `Creature_CalculateStats(ship, 1, 0)` (`CALCULATE_STATS = 0x14007fcf0`).
* `has_live_children(part)` (line 599): if `Node::children` (`+0x100`) still has entries, it zeroes the health and does **not** call the kill slot.
* `preserve_garrison_damage(ship)` (line 190): clears `Escadra+0x52c` (`canBeUnloaded`) through the ship's resolved fleet pointer `Creature+0xa70`, so `UpdateStrategicFleet`'s unload helper (`0x140111e27` / `0x140111f3e`) cannot replace the assembled ship with a fresh design.
* `prepare_garrisons` (line 94): calls the stock expansion `0x1400f9460` for compact records (`Creature+0xc80` negative) and verifies the part counts afterwards.
* Documentation of the contract: `highfleet-allies/docs/strategic-shelling.md` ("Hit model" damage paragraph and "Native integration").

### 5.2 `highfleet-allies/ally/src/template_health.rs` **[mod]**

Read-only: resolves the ship behind a spawn template (first non-null child of `template+0x100`, then its `+0xb8` owner) and summarizes `Body::health` / `health_max`. Confirms the `+0x100` → child → `+0xb8` chain used by the spawner.

### 5.3 `highfleet-allies/ally/src/plane_loadouts.rs` **[mod]**

`planes_of(ship)` reads `Creature::planes` (`+0x14c8`, stride `0x18`, node at `+8`); `ship_of_link` calls `Node_GetFirstChildOwner` `0x14021b070`; `describe` prints `+0x17dc` as the plane count and the craft name at `part+0x190` / loadout at `part+0x3f8`.

### 5.4 `highfleet-allies/ally/src/support_carrier.rs` **[open]**

It documents a `carrier_planes` module ("A ship with this role is not deployed into the battle: its planes are sent in instead"), but **that module does not exist in this checkout**. The standalone-plane spawn itself is therefore not readable here, and I could not check whether the mod's planes are clones or the record's own parts.

### 5.5 `highfleet-allies/shared/native_layout.rs` **[mod]**

Compile-time assertions for every offset used above: `Node::state` `0x48`, master target `0x88`, owner target `0xb8`, `Body::health` `0x2c8`, `health_max` `0x2cc`, `logic` `0x3c4`, `oid` `0x190`, `logic_s1` `0x3f8`, `aircraft_logic` `0xa20`, `Creature::parts` `0x1330`, `Creature::planes` `0x14c8`, `Creature::side` `0xad4`, `Body` size `0xa40`, `Creature` size `0x1a50`.

---

## 6. Recommendation

**Make the loss on the campaign record, after the battle (or at battle end / on return to the map), never while the carrier record itself is deployed.** Mirror the CCU shelling commit:

1. **Resolve the carrier record.** `Property*` (pre-combat card `+0xbc0`, or the escadra's ship list node `+0x10`) → `Node_GetFirstChildOwner` `0x14021b070` → Creature `S`. Check `*(u8*)(S + 0x28) & 0x2f == 0x2f`.
2. **Find the plane part `P`** in `S->parts` (`+0x1330`, stride `0x18`, node at `+8`) with `*(usize*)(P + 0xb8) == S`, `*(i32*)(P + 0x3c4) == 500`, `*(i32*)(P + 0x48) != 0`, and the craft/loadout of the plane that was shot down (`P+0x190` / `P+0x3f8`) — best keyed by `Node::id` (`+0x78`) recorded when the mod spawned that plane.
3. **Keep the full native record:** `*(u8*)(fleet + 0x52c) = 0` (`canBeUnloaded`), fleet from `*(usize*)(S + 0xa70)`. This is what makes the loss survive the next unload/compact rebuild, and the flag is serialized.
4. **Kill the part:** `*(f32*)(P + 0x2c8) = 0.0;` then `P->vtable[+0x48](P)` (`Thunk_BodyKill` `0x140049ea0`) — only when `P` has no live children (`Node::children` `+0x100` length == 0); otherwise zero the health only.
5. **Refresh:** `Creature_CalculateStats(S, 1, 0)` (`0x14007fcf0`).
6. **Verify:** `*(u32*)(S + 0x17dc)` decreased by one and `+0x14c8..+0x14d0` no longer holds `P`. The next `Profile::Save` will omit the part, so the loss is permanent across loads.

What **not** to do:

* Do not call `Body_DieExplode` (vtable `+0x200`): combat death with explosion, TADS message, debris and radio.
* Do not only write `health = 0`: the part stays in the subtree, `Body_CollectSubtreeLinks` still collects it (`state != 0`) and the save writes it with `m_health = 0`. The game itself always pairs "health 0" with the kill slot.
* Do not only clear `+0x14c8` or `+0x17dc`: both are rebuilt by the next `CalculateStats` and are never saved.
* Do not kill while the carrier record is inside the level: untested; the record is in the level world and the battle's roster/reserve bookkeeping may hold the part.

---

## 7. Verified vs open

### Verified (read in the 1.163 image or in mod code)

* The battle deploys the record's own creature and parts; only the `Property` wrapper is consumed and rebuilt (`0x1402d6e90`, `0x1402672c0`, `0x14020ef30`).
* `Body_CollectSubtreeLinks` `0x14001cfa0` skips every part with `state (+0x48) == 0`; `Profile::Save` `0x1402a73a0` collects with that filter, so a destroyed part is omitted from the save.
* `Body::SerializeHeader` `0x14004f010` writes `m_health` `+0x2c8` / `m_health_max` `+0x2cc` and has no property for the node state `+0x48` (string-reference set + instruction scan).
* `Creature_CalculateStats` `0x14007fcf0` rebuilds `parts` (`+0x1330`) from the subtree; `Creature_AccumulatePartStats` `0x140071380` fills `craftHangars` `+0x14c8` and `m_tele_crafts` (`+0x17dc`) from parts with logic 500; `Creature_ResetStatAccumulators` `0x140061e70` unlinks the old entries.
* Body vtable `0x140352a30`: `+0x40` `KillAndQueueDead`, `+0x48` `Thunk_BodyKill` `0x140049ea0`, `+0x60` `remove`, `+0x68` detach (`0x140281080`), `+0x78` `Node_IsStateActive`, `+0x80` `Body_Relink`.
* The game's own out-of-combat part destruction is `Escadra_ApplyBlastDamage` `0x1400f0cc0` → `Ship_ApplyStrategicBlastDamage` `0x1400e6aa0`: health subtraction at `+0x2c8`, zero + vtable `+0x48` kill at `<= 0` (never the root part), then `CalculateStats`.
* `Aircraft_ArmAndLaunch` `0x14002e930` detaches the plane part from its master (`vtable+0x68`) and adds it to `Level_m_world` — the flying plane is the carrier's part.
* `Creature_RestoreDetachedParts` `0x140062e10` only restores alive logic-500 entries from `+0x1528`.
* `SCR_COMBAT_ReturnToMap` `0x1402ce060` calls it on every live creature and runs `PropertyList_RemoveDeadCraft` `0x1400f0fb0` on every escadra of the enemy side vector.
* CCU shelling (`ccu/src/shelling/strike.rs`) already writes part health, kills parts through vtable `+0x48`, calls `Creature_CalculateStats(ship, 1, 0)` and clears `Escadra+0x52c`.

### Open (needs an in-game test or more RE)

* **The mod's standalone plane spawn** (`carrier_planes` is referenced by `ally/src/support_carrier.rs` but absent from this checkout): whether its planes are the record's parts or copies, and therefore what exactly has to be killed.
* **No writer of `Creature+0x1528`** was found in a full instruction scan of all 5443 functions (displacements `0x1528`/`0x1530`/`0x1538`); the vanilla path that returns *surviving* planes to the carrier is therefore not established.
* The **`requireVisible` virtual** in `Body_CollectSubtreeLinks` (which parts are excluded from `parts` and from the save) was not decoded.
* Killing a campaign plane part **while a tactical battle is running** (carrier not in the level): the dead-node collector should free it (master 0 after the kill), but the interaction with the level and with readers of `+0x14c8` between the kill and the `CalculateStats` is untested.
* Whether `Escadra+0x52c` must be cleared on the **player's** fleet as well (CCU only does it on garrisons): the unload helper is `UpdateStrategicFleet` `0x1401126ec` → `0x140111f3e`.
* `SCR_COMBAT_SKIRMISH_ReturnShips` `0x1402ce8f0` and `SCR_COMBAT_SKIRMISH_PVP_ReturnShips` `0x1402ceee0` were only checked for the `Creature_RestoreDetachedParts` call, not read in full.
