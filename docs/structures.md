# Game structures (1.163)

Tags: legend in `README.md`. Offsets are hex byte offsets. What moved between 1.151 and 1.163 (Body, Profile, stats record, Ghidra struct status): [version-differences.md](version-differences.md).

## Class codes (`m_code`, at object +0x28) and sizes
| Code | Class | Size |
|---|---|---|
| 0x7 | Node | 0x128 |
| 0xf (15) | **Body**, a ship part | 0xa40 |
| 0x1f (31) | Frame (hull group) | 0xa58 |
| 0x2f (47) | Creature / ship | 0x1a50 |
| 0x47 | (unnamed) | 0x248 |
| 0xc7 (199) | location (city/station) | 0x370 |
| 0x147 (327) | **Escadra**, a fleet | 0x618 |
| 0x203 (515) | intel entry | 0x1b8 |
| 0x400000001047 | **Missile** (map object) | 0x308 |
| 0x800000001047 | **MapCraft** (map aircraft group) | 0x340 |
| 0x8000000003 | (unnamed; Ghidra calls its ctor `CreateFX`) | 0x270 |
| 0x80007 | **AADefense**, a ground-defense unit [code, 1.151 `createGroundDefenseCreatures__` `0x140004950`; 1.163 size not checked] | - |

**Codes nest as bit sets.** The code tests membership with a mask, for example `(code & 0x147) == 0x147` for a fleet and `(code & 0x800000001047) == 0x800000001047` for a MapCraft
[code], and `& 0x4000f`, `& 0x2f` for Body-like objects. The values themselves look like an inheritance chain: 0x7 (Node) -> 0xf (Body) -> 0x1f (Frame) / 0x2f (Creature), 0x7 -> 0x47 ->
0x147 (Escadra) / 0xc7 (location), and 0x1047 as the common base of Missile (0x400000001047) and MapCraft (0x800000001047) [guess]. Practical rule: to test "is this a X", mask and compare. Caveat [code, 2026-10-14 check]: fleet tests are masks (`AND EAX,0x147` at many sites) but Body tests are exact equality (`CMP qword [x+0x28],0xf` at `0x14001d3f9`, `0x14004a227`, `0x14004c4af`), so the rule depends on intent: **mask for "is a X, subclasses included", equality for "exactly this class"**. A mask of `0xf` would also match Frame and Creature (`0x1f`, `0x2f`), so use equality when only a plain Body is meant.

Source of the sizes [code]: the copy routine `FUN_1401bfd00` (`CopyObject`, one `New(size)` per code) for every row **except** `0x800000001047`. That code has no case in the copy routine;
its 0x340 comes from the default-construction factory (entry `0x1402024e0`, Ghidra name `Panel::Constructor`; a switch on the code, `New(0x340)` then `FUN_1400e4530`, which
builds on the `Mark` constructor). The same factory gives the same sizes for the other rows, and also covers codes the copy routine lacks (for example `0x800000000003` = 0x1b0, ctor named `AircraftLogic` by Ghidra; `0xc000f` = 0xe98; `0x44000f` = 0xf18).

## Body (ship part): copy ctor `Body_CopyConstructor` (Ghidra `createNewBody`: takes a source object and calls `copyOverBody`; the default one is `Body::Body(this, 1)` in the factory), vtable `0x140352a30`
| Offset | Field |
|---|---|
| +0x28 / +0x48 | class code / state (0 = dead or dropped) [code] |
| +0x78 | `m_id` int64 [game] |
| +0x88 | master (hull/frame it is mounted on) [game] |
| +0xb0 / +0xb8 | owner smart-ref / owner pointer [game] |
| +0x128 / +0x12c, +0x130, +0x138 | position x,y (local to master), velocity, angle [game] |
| +0x188 | stats index [game] |
| +0x190 / +0x1a0 / +0x1a8 | `m_oid` std::string: data or SSO, length, capacity [game] |
| +0x1b0 `m_b2bstate` [code], +0x1d0 `m_density`, +0x1f0 `m_layer`, +0x2c8/+0x2cc `m_health`/max [code] |
| +0x350 / +0x358 | slot vector begin / end [game] |
| +0x370 / +0x378 | `m_spasmcode`: int vector of command codes this part accepts, walked by `Part_HandleCommand` 0x1400533f0 (100/101 servo, 102/103 thrust, 200/210 gun, 400 joints, 410 gear); also decides the engine bank. Not padding, see [part-command-codes.md](findings/ships/part-command-codes.md) [code] |
| +0x3c0 / +0x3c8 | launch timer / `m_logic_active` (set by the launch) [game] |
| +0x3d0.. / +0x3e4.. | `m_logic_f1..f4` / `m_logic_i1..i4`. `i4` (+0x3f0) held the first prototype's charge count; `i1` is used heavily by `creatureLogic` [game] |
| +0x490 / +0x4a8 | target ref / owner ref written by the launch [code] |
| +0x508 / +0x510 | `m_sectors` vector<float>, 360 entries after a scan [game] |
| +0x7a8 / +0x7ad | `m_count` / blueprint flag [game] |
| +0x848 | `m_mdl_covered` (1.0 when the engine cone is blocked); also a cooldown test in the launch [code] |
| +0x84c / +0x850 / +0x854 / +0x858 / +0x85c | saved weapon keys (matched in `Body_DeserializeHeaderProperty`): `m_weapon_type`, `m_weapon_ammo` (the position in `AmmoDefList`, 0..35, not the case key; `FireShell` computes `pos*0x188 + AMMO_LIST_BEGIN` and switches on `ammo->index`), `m_weapon_ammo_extra`, **`m_weapon_ammo_amount` = reserve rounds (int)**, `m_weapon_ammo_extra_amount` [code, key strings] |
| +0x860 / +0x864 / +0x868 | runtime, no save key: **loaded** rounds (float; `FireGun` decrements it, needs >= 1) / reload step timer / rounds the current reload step adds (1 if the reserve was non-empty, else 0). `Part_Tick` moves rounds reserve -> loaded one step at a time. Magazine size = Stats `+0x148`, reload time = Stats `+0x14c` [code] |
| +0x7f8 / +0x800 / +0x804 | `m_mdl_fuel` (double, current fuel of a tank part), `m_mdl_fss` (float), `m_mdl_crew` (int, crew in the part; summed into ship `+0x17ec`) [code, save keys in `Body_DeserializeHeaderProperty` and the sums in `0x140071380`; blind re-derivation 2026-10-14; resolves the old `+0x804` fuel-or-crew conflict] |
| +0x8d8 `m_stage` (not elevation), +0x90c `m_z` [code]. `m_z` is the depth that the room transform and `Body_PickAtPoint` divide by, so it places an element on a painted layer ([supplies-room depth](findings/engine/supplies-room-hover-tooltip.md#depth-and-the-rooms-art-layers)) |
| +0x9b0 / +0x9b8 | `m_floor_type` bitmask / `m_floor` = **elevation** [game] |
| +0xa28 | `m_ed_rotate` [code] |

Vtable slots [code]: +0x40 kill(this,1), +0x48 kill, (+0x48 kill goes `FUN_140049ea0` -> `FUN_1402805d0` -> vtbl+0x40(this,1)), +0x50 add child, +0x68 remove from master, +0x80/+0x88 editor "place" steps, +0xe0 master-angle transform and **+0xe8 world position** (the same group; +0xe8 is the getter the distance helpers go through), **+0xf0 local angle -> world frame**, **+0xf8 local point -> world frame**, **+0x150 dropped-body link collector** (the pass that re-collects the subtree's `Link`s), +0x178 side (float; sign = friend/foe), **+0x208 set health**, +0x210 damage, **+0x298 close the cached part-info panel** (see below). Body/Frame/Creature/Missile vtables copy most of these slots, so a DATA xref from `0x14036xxxx` does not identify the class; `0x1480xxxx` xrefs are `.pdata`/unwind, not vtables, and say nothing about the class either. Smart-ref = 0x18 bytes (vtable, pointer, ?): ctor `Link_ConstructFromBody(ref,node)`, copy
`Link_CopyConstructor`, dtor `Link_UnlinkFromNode`, assign `SetLink`; reallocating vector insert `LinkVec_EmplaceReallocate(vec,pos,ref)`; `VectorStride8_InsertPtrFieldFromStride24Range` = `vector<Node*>::insert(range of refs)`.

### Body vtable slot map `0x140352a30` [code, 2026-10-29]
Slot *n* lives at `0x140352a30 + 8n`; the RTTI CompleteObjectLocator is the
qword just before slot 0 (`0x140352a28` -> `0x140379a98`), so slot 0
(`0x140018b60`) is the first virtual. The 19 addresses the batch-6 hand-off
listed as "Body/Node slots with no function object" are **all slots of this one
table** — locating them does not need a separate Node table (which slot is
declared on Node vs Body is still open):

| slot | offset | target | note |
|---|---|---|---|
| 0 | `+0x0` | 0x140018b60 | first virtual |
| 24 | `+0xc0` | 0x14002e300 | |
| 25 | `+0xc8` | 0x14002e290 | |
| 33 | `+0x108` | 0x140018fb0 | **`Body_OnClick`** — click entry `(int mouseButton, Node* context)` |
| 48 | `+0x180` | 0x14001bf60 | |
| 49 | `+0x188` | 0x14001b7f0 | |
| 53 | `+0x1a8` | 0x140049e10 | |
| 54 | `+0x1b0` | 0x14004a560 | |
| 59 | `+0x1d8` | 0x140049c30 | **`Node_UpdateDesowning`** — copies the owner link to `link2`, decrements `desowningTimer` (`+0xf4`), clears the owner at 0; clears `+0x818`/`+0x820`/`+0x180`. Not a shell fuse; see [friendly-fire-phasing.md](findings/combat/friendly-fire-phasing.md) |
| 56 | `+0x1c0` | 0x14004a9f0 | |
| 57 | `+0x1c8` | 0x14004a8b0 | |
| 58 | `+0x1d0` | 0x140048020 | |
| 65 | `+0x208` | 0x140051de0 | documented as "set health"; body tests the byte at +0x2d0 and the float at +0x2c8 (the health pair), consistent |
| 67 | `+0x218` | 0x140019300 | |
| 68 | `+0x220` | 0x140053110 | **`Body_LinkAdjacentParts`** — attach the touching free parts of two bodies |
| 72 | `+0x240` | 0x14004c7e0 | still `FUN_*`: forwarder to slot 71 (+0x238, draw) with a fixed `0.0f`; see below |
| 73 | `+0x248` | 0x14004d8e0 | **`Body_DrawMeshPolygon`** — filled Mesh polygon (3-vertex primitive via `HGE+0x2d0`) |
| 78 | `+0x270` | 0x140054dd0 | |
| 83 | `+0x298` | 0x14004bba0 | see caveat below |
| 87 | `+0x2b8` | 0x14004eaa0 | |

None of the nine other slots in this table is a bare gap: the neighbouring
entries are ordinary function objects (e.g. +0x40 `0x1402805e0`, +0x48
`0x140049ea0`, matching the kill pair documented above). What each unnamed slot
*does* still has to come from the body; the offsets above only say where it is
declared.

**Slot +0x298 (`0x14004bba0`) resolved.** The batch-6 vtable note called it
"projectile cleanup"; that is disproved. The body is a five-instruction
forwarder: `MOV RCX,[RCX+0x9d0]; TEST RCX,RCX; JZ ret; MOV RAX,[RCX]; JMP
[RAX+0x48]` — it forwards to slot +0x48 (the kill/remove slot) of the object
stored at Body `+0x9d0`, if present. Batch 7 read both sides: `+0x9d0` is the
cached part-info panel created by slot 80 (`Body_BuildPartStatsText`), the
hover-enter/leave pair (slots 36/83) sets and clears it, and `Thunk_BodyKill` (slot 9)
calls it before teardown. So slot +0x298 is **`Body_ClosePartInfoPanel`**
[code, 2026-10-29].

**The four created-but-unnamed slots** (33 `0x140018fb0`, 68 `0x140053110`,
72 `0x14004c7e0`, 73 `0x14004d8e0`) were resolved by batch 8 [code, 2026-10-29]:
slot 33 is **`Body_OnClick`** (the Body side of the GUI
`HandleClick`/`BeginInputCapture` pair; picks a part up, returning its fuel on a
left click), slot 68 **`Body_LinkAdjacentParts`**, slot 73
**`Body_DrawMeshPolygon`** (one triangle per ear of the Mesh fan through
`HGE+0x2d0`). Only slot 72 (`0x14004c7e0`) is still `FUN_*`: it is a
two-instruction forward to slot 71 — `JMP [[this]+0x238](this, 0.0f)` — the body
draw at `+0x238` (`0x14004bed0`, `Body_Draw`), which declares no float
parameter and never reads XMM1. It is the draw entry "with a fixed 0.0"
(default alpha / animation time unproven), so a name can only restate slot 71.
The full 16-table slot map (+0x100…+0x250) is in
[data/ghidra-sweep-2026-10-29-b8-agent9.md](ghidra/2026-10-29/ghidra-sweep-2026-10-29-b8-agent9.md)
§1. Batch 9's slot agent is the one that may close slot 72; both agent notes are
the authority over this one-line summary.

## GUI widget (0x4000f), vtable `0x140360ed8`

`Body` prefix `0xA40`, own members `0xA40..0xE70`, 107 vtable slots. Full table,
registry walk and the click/input path: [findings/gui-render/gui-layout.md](findings/gui-render/gui-layout.md).
Key offsets: identifier `+0xA40`, `value_str` `+0xA60`, `value` `+0xA80`,
`text` `+0xCA8` (std::string: bytes `+0xCA8`, length `+0xCB8`, capacity `+0xCC0`),
`clickable` `+0xCA0`, `bIsChecked` `+0xC7D`, screen position
`Body+0x95C`, computed opacity `Body+0x98C`. Click entry is vtable `+0x108`
(`GUI_HandleClick 0x14012d050`), argument `(element, button, playerInputRecord)`.
Datatype: [ref/ghidra_export/2026-12-11/gui_Highfleet.exe.unpacked.exe.h](../ref/ghidra_export/2026-12-11/gui_Highfleet.exe.unpacked.exe.h).

### The rich-label members (the `{animation=}` cell path) [code, 2026-12-14]

`Gui.str` at `+0xD08` (bytes/length `+0xD18`/capacity `+0xD20`) is a directive stream, not plain
text: `Gui_LayoutText 0x1401636d0` writes it and `Text_DrawRichLabel 0x140169420` walks it. An inline
image is a cell `~ 09 hi lo` whose big-endian 16-bit value indexes the per-element vector at
`+0xD28`/`+0xD30`/`+0xD38`. Full format, directive table and failure checklist:
[../hf_graphics/rich-text-cells.md](../hf_graphics/rich-text-cells.md).

| offset | field |
|---|---|
| `+0x91D` / `+0x920` / `+0x924` | `scalable` / body scale x / y — the label's draw scale when not scalable |
| `+0x98C` | `computedOpacity` — **the cell quad's alpha** |
| `+0xA14` | `ambient` — **the cell quad's scale** (`g_textRenderScale`) |
| `+0xD08` / `+0xD18` / `+0xD20` | `str` bytes / length / capacity |
| `+0xD28` / `+0xD30` / `+0xD38` | inline image vector (animation handles) begin / end / capacity |
| `+0xD40` / `+0xD48` | link vector used by the `~0xe` "body in a label" directive |
| `+0xD58` / `+0xD60` | font list used by the `~0xa` font directive |
| `+0xD70` / `+0xD74` | measured label width / height (layout output — also a layout **input** on the next draw) |
| `+0xD78` / `+0xD7C` | glyph writes / glyph count (the reader's quad budget is `+0xD7C + 1`) |
| `+0xD84` | glyph colour override (0 = white); no native writer found |
| `+0xD88` / `+0xD98` / `+0xDA0` | font name (string), its length / capacity |
| `+0xDA8` / `+0xDAC` | font scale / font glyph param (`Font_SetGlyphParam`) |
| `+0xDB4` / `+0xDBC` / `+0xDC0` | align (0 centre, 1 right, 2 left) / text shift x / y |

## Stats record (`GetStats(index)` `FUN_140281e00`; id -> index `GetPartIndex`) [code]
+0x88 price (probe v1.3, 2026-10-14 [game]: `MDL_ARMOR2X1_01` 400, `MDL_LEG_01/02/03` 50 / 100 / 200, `MDL_FERMA2X2_01` 20, `MDL_AMMO_02` 1000; `+0xb0` category read as 8192 legs, 128 ferma, 16 ammo rack, 2 armor), +0x8c important, +0x90 timecost, +0x94 repair_cost, +0xb0 **category**, +0xb4 sort_index, +0xc4 armor, +0xd0 fuel_need, +0xc8 fuel capacity (double), +0xd4 crew capacity (int) [code, indirect: the 1.151 names plus the ship stats sum; `findings/sensors-and-crew.md`], +0xd8 crew_need,
+0xdc **power** (`ED_PROP_POWER`, the power a part *generates*; its +0xe0 neighbour is `power_need`), +0xe0 power_need, +0xe4 power_priority, +0xe8 **ammobox** (`m_mdl_ammobox`, `ED_PROP_AMMOBOX`), +0xf0 **ammobox priority** (`ED_PROP_AMMOBOX_PRI`), +0xf8 thrust, +0xfc thrust_map, +0x108 **rotation** (`ED_PROP_ROTATION`), +0x10c radar, +0x110 tracking, +0x114 guiding, +0x118 elint, +0x11c irst, +0x120 jammer, +0x128 sectors_type
(non-zero = takes part in arc scanning), +0x12c sectors_shift, +0x130 sectors_threshold, +0x140 weapon_priority, +0x144 caliber, +0x148 load_amount, +0x14c load_time,
+0x150 rate, +0x154 acceleration_time, +0x158 launched_speed, +0x15c speed2, +0x160 range, +0x164 missile_type, +0x168 explosive (> 100000 = nuclear), +0x16c cluster,
+0x170 ap, +0x174 agility, +0x178 radar_range, +0x17c radar_cone, +0x180 fuze_type, +0x184 launched_health.
Units [guide]: `m_weapon_load_time` in 4/7 s; `m_launched_range` km for strategic; `m_launched_speed` m/s on the map, `speed2` arcade; guns with the lowest priority value are
auxiliary (ground units fire only priority <= 100). Caliber index ties to shell stats (ammo-extended `padding_cch`).

The four fields +0xdc / +0xe8 / +0xf0 / +0x108 were proved twice in the batch-5 pass [code]: from the display branches of `setupPropsSecondaryMapModes` (each getter is called immediately before the props' `vtable+0x2f0` in the branch that had just matched an `ED_PROP_*` string) and from the `populateObjects` loader table, which registers each `.seria` key against its stats field (`m_mdl_power_need` -> +0xe0, `m_mdl_power_priority` -> +0xe4, `m_mdl_ammobox` -> +0xe8, ...). The four getters are 0x14015f840 (`ShipStats_GetPower`), 0x14015f7b0 (`ShipStats_GetAmmobox`), 0x14015f7e0 (`ShipStats_GetAmmoboxPriority`) and 0x14015f8a0 (`ShipStats_GetRotation`).

### `m_category` bits [game: read from every `m_stats` record of the 1.163 `OL.seria`]
0-based bit = value 2^n. (The community guide numbers the same bits from the high end: guide N = bit 32 - N; its descriptions match.)

| Bit | Value | Parts with it | Bit | Value | Parts with it |
|---|---|---|---|---|---|
| 0 | 1 | fuel | 14 | 16384 | tactical missiles (arcade launch) |
| 1 | 2 | armor | 15 | 32768 | protector (?) |
| 2 | 4 | FSS | 16 | 65536 | radar, FCR, SPO (ELINT/radar) |
| 3 | 8 | escape pods (EVAC) | 17 | 131072 | railing |
| 18 | 262144 | (unused in vanilla) |
| 4 | 16 | ammo | 19 | 524288 | ground units, missile drum |
| 5 | 32 | **gun** (cannons, harpoon, RSZO, torpedo) | 20 | 1048576 | IR detection (IRST) |
| 6 | 64 | block, bridge | 21 | 2097152 | bomb |
| 7 | 128 | hull (HARD, FERMA) | 22 | 4194304 | jammer |
| 8 | 256 | engine | 23 | 8388608 | flares |
| 9 | 512 | destiller | 24 | 16777216 | rescue items |
| 10 | 1024 | aircraft (CRAFT_*) | 25 | 33554432 | KAZ (active protection) |
| 11 | 2048 | generator, quarters | 26 | 67108864 | deck |
| 12 | 4096 | cargo | **27** | **134217728** | **strategic launch** (all `MDL_NUKE_*`, so the A-100) |
| 13 | 8192 | leg | 28-31 | - | unused |

The guide adds: gun enables elevation and shifts it +1; bit 19's group enables arc calculation and shifts elevation -1 (?). Cross-check [game]: the raycast "may block" test uses
`~(category >> 5) & 1`, i.e. a body blocks a ray unless it is a **gun** (bit 5), or the floor rule allows it (`mods/elevation.md`).

## Fleet (Escadra, 0x147) [code unless noted]
+0x100 std::list of ships (ship objects via `Node_GetFirstChildOwner`) · +0x150/+0x154 position · +0x158 speed · +0x15c heading · +0x240 reverse flag ·
+0x270 the tracked incoming missile or MapCraft [code: also read as a MapCraft-masked pointer in `changeAircraftState_`] · +0x420 `m_refuel_timer` (float), +0x424 `m_refuel_amount` · +0x461/+0x468 flags (+0x468 refuel animation) ·
+0x498 / +0x4a0 fuel and capacity (doubles) · **+0x50c launch cooldown (float)** [game] · **+0x538/+0x540/+0x548 map launch queue** [game] ·
callsign/name strings. Ship (Creature) fields used: +0x1638/+0x1640 fuel current/capacity (doubles), +0x1330 part list, +0x13d8 anti-ship (Zenith) launch list, +0x13f0 second launch list (AA launchers [guess]), +0xd60 launch cooldown (float), +0xd70 mode, +0x17b0 in-flight limit,
+0xad4 owner cooldown. Station (location): +0x258 flag, +0x25c type (4 = fuel city), +0x274 fuel stock (float).

## Map missile (Missile, 0x400000001047), default ctor `Missile_ConstructorDefault` (no source argument; sets the name "Missile" and the code; the copy ctor is `Missile`, which also references the vtable), vtable `0x14035e998` [game]
+0x150/+0x154 position · +0x158 speed · +0x15c heading · +0x240 reverse flag · **+0x248 count** (launch writes 1) · +0x270 target fleet · +0x29c type (3 = ground, range <= 60) ·
**+0x2b8 / +0x2c8 / +0x2d0 part id** (std::string). The world singleton `Get_Profile_()` holds the lists: missiles +0x228/+0x230, **MapCrafts +0x270/+0x278**, fleets +0x1f8/+0x200 [code: `CreateMapAircraftGroup` pushes at +0x270 and the map intercept loops walk +0x228 then +0x270; the earlier "fleets +0x270" was a mix-up with the MapCraft target field]. In the Ghidra program the `Profile` struct is the stale 1.151 layout (vectors +0x48).
`CheckMapMotionEncounter(a,b,dt)`: do two map objects come within 1.0 of each other during the next dt step (closest approach along headings); used for every encounter.

## Creature (ship) fields seen in the AI and launch code [code]
+0xad4 side float (negative non-zero = AI side, positive = player, 0 = neutral; inferred from where the difficulty byte applies [guess]) · +0xbbc..+0xbc0 control bytes, read in the per-creature update `Creature_Update` [code, decompiled 2026-10-18]: **+0xbbc fires the weapon group-0 list (+0x13a8, LMB), +0xbbd the group-1 list (+0x13c0, RMB)** (both through `FireGuns`), +0xbbe drops from the list at +0x1438 (bombs, then clears itself), **+0xbc0 releases flares** (list +0x1408); [game] +0xbbc followed LMB in 1736 of 1741 LMB-only samples and +0xbbd lit only when RMB was also held (2 samples) · +0xc98 per-ship strategic/aircraft launch counter · +0xcb8 / +0xd60 / +0xd64 launch timers and cooldowns ·
+0x13d8 anti-ship (Zenith) launch list [game: burst effect of the `LaunchZenithAtOwnerTarget` (`FUN_14002ff60`) wrapper] / +0x13f0 second launch list (AA launchers [guess]) (stride 0x18, entry +8 = part) · +0xd60 ship launch cooldown (float, 2.0 after a launch), +0xd70 ORDER role (2 = bombing; see the Creature table below) · +0x1408..+0x1410 flare launcher list · **+0x1840/+0x1844 bounding-box centre** (`Creature.m_bounds_center`, midpoint of the parts' world min/max from their `Body` half extents, **not** a mass-weighted centre of mass; mass is `+0x15b8`) · **+0x1848/+0x184c bounding-box width/height** (`Creature.m_bounds_size`, full box extents returned by `Body_ComputeSubtreeExtent` `0x140070cc0` and stored by `CalculateStats` at `0x14007ff93`; CCU shelling reads them as the hull footprint, 1 world unit ≈ 1 m) · **+0x1850 bounding radius** (`Creature.m_bounding_radius`, from `Creature_CalculateBoundingRadius` at `0x14007ffa5`, written only in `CalculateStats` `0x14007ffaa`) · +0x1838/+0x183c weapon reach floats · +0x17ec/+0x17f0/+0x17f4 crew present / capacity / needed (int sums) · +0x1638/+0x1640 fuel (doubles) · **+0x15d0 ship total value** (sum of each part's `GetValue` / Stats `+0x88`; the only writer is `0x14007171d` in the stats pass, read by the shop and the fleet sort) [code, 2026-10-29] · **+0x8f8 GUI alpha** (the `Gui_HalveOpacityOnce`/`RestoreFloat8f8` pair halves and restores it; guard byte `+0xc7c`) [code, 2026-10-29].
Details and addresses: [findings/ai/ai-tick-patch-sites.md](findings/ai/ai-tick-patch-sites.md), [findings/ai/ai-flares.md](findings/ai/ai-flares.md), [findings/sensors-and-crew.md](findings/ships/sensors-and-crew.md).

**Highfleet-rs coverage (revision `05c6207`, used by hf_ai v0.10.14+ and hf_ally v0.14.16+).** The library now models the `Creature` layout for 1.163: `side`, target/retarget timer, `mode`, the trigger bytes, `ai_flag`, `driver_state`, `waypoint_x/y`, `order_role`, `parts`, `ammo_consumers` (`+0x1360`, the dependency-driven ammo-consumer list, **not** an exclusive gun list), both gun groups, `anti_ship_launchers`, `flare_launchers`, `bombs`, `planes`, `mass`, fuel, the two thrust sums, both weapon reaches, `bounds_center_x/y` and `bounding_radius` (its `0x1848..0x1850` remains masked as `unknown_1848h`). Compile-time assertions in `highfleet-allies/ai/src/native_layout.rs` pin the offsets the AI reads. Fields still local because upstream does not model them: strategic TWR `+0x160c`, aim vector `+0xbf8`, gun reload/latch words `+0x86c/+0x870/+0x874`, hull bounds width/height `+0x1848/+0x184c` (CCU reads them as local constants), and node identity `+0x18`.

## Projectile logic ids (Body `+0x3c4`, set from the `Ammo` record's `caliber`) [code]
100 plain shell · 130 rocket · 132 300 mm rocket (1.163) · 135 harpoon (1.163) · 140 laser guided · 160 proximity fuze · 0x44c (1100) flare. highfleet-rs also lists **150** (AP airburst) [guide]; no consumer found yet: [findings/ammo-1151-vs-1163.md](findings/combat/ammo-1151-vs-1163.md). `creatureLogic` (`0x140033b90`) branches on this id; it is the per-body behaviour dispatcher for projectiles, missiles and aircraft, not the ship AI. See [findings/firing-and-shells.md](findings/combat/firing-and-shells.md).

## Per-player input record [code, 2026-10-29]
Stride **0xf0** in the global player vector `DAT_1439e9388..DAT_1439e9390`. `+0xe4` player index, `+0xe8` pad type (1 = "modern" — PS5 / Xbox Series X / any device name containing `PS`; 0 = legacy), `+0x10` the rebuilt move vector. Six held flags, in a y-then-x layout, not address order:

| Offset | Flag | Read by |
|---|---|---|
| `+0xde` | move **up** (-1 on y) | `Input_IsMoveUpHeld` 0x140189280 |
| `+0xdf` | move **left** (-1 on x) | `Input_IsMoveLeftHeld` 0x140189200 |
| `+0xe0` | move **down** (+1 on y) | `Input_IsMoveDownHeld` 0x1401891c0 |
| `+0xe1` | move **right** (+1 on x) | `Input_IsMoveRightHeld` 0x140189240 |
| `+0xe2` | rotate **left** | `Input_IsRotateLeftFlagHeld` 0x1401892c0 |
| `+0xe3` | rotate **right** | `Input_IsRotateRightFlagHeld` 0x140189300 |

`Input_RebuildMoveVector` (0x14018d6c0) turns the four move flags into the vector at `+0x10`; `Player_SendThrustCommands` (0x1402a9300) reads the two rotation flags. `Editor_HandleEscapeKey` clears `+0xde..+0xe1`. Which physical key is "rotate left" vs "rotate right" (Q vs E) is still open. Key/pad sources: `Input_HandleKeyDown`, `Input_HandleJoystickEvent`, and the hat permutation `Input_MapHatToKeyModern` / `Input_MapHatToKeyLegacy`.

## Common types (names from [logdot/highfleet-rs](https://github.com/logdot/highfleet-rs); layouts from its `#[repr(C)]` types) [guide]
* **EscadraString** (crate name; our `EscadraName` / `std::string` rows), `0x20` bytes: a 16-byte buffer (inline when capacity <= 15, else a heap pointer in the first 8 bytes), `u64` length at `+0x10`, `u64` capacity at `+0x18` (15 by default). This is the MSVC `std::string` layout and matches the `m_oid` row above and the `maxLength` / `string.ptr` use in `BulletImpact__` (`0xf < maxLength` selects the pointer) [code]. His `set_string` grows by doubling and uses libc `malloc` / `free`; whether a mod's allocator is compatible with the game's is **unverified** [guess], so prefer writing short strings in place.
* **TLL**, "triply linked list", `0x60` bytes: `a`, `b`, `c` node pointers (`+0x0 / +0x8 / +0x10`), bools `end` (`+0x18`) and `flag` (`+0x19`), `u32 index` (`+0x1c`), an EscadraString (`+0x20`), `u32` unknown (`+0x40`), then three pointers `data1..3` (`+0x48 / +0x50 / +0x58`). He says it holds **aircraft loadout information and keyboard input information** (not checked here). [guess] It looks like an MSVC `std::map<std::string, ...>` red-black node (`_Left`, `_Parent`, `_Right`, colour, `_Isnil`, then the key string at `+0x20`), with `data1..3` as a vector's begin / end / capacity; the `u32 index` at `+0x1c` sits in what would be node padding, so it is not a stock `_Tree_node` unless that field is not real. Test: walk one from a live loadout and see whether `a` / `c` behave as left / right.

## Live reads from probe v2.0 (Steam 1.163, 2026-10-14; log: the local 2026-10-14 14:21 probe run) [game]
Relayed by the probe session; one run, not re-checked here.
* **Profile pointer** (what `Get_Profile_` `0x140292a90` -> `0x140292ab0` does): if byte `[0x147fc6f81]` and `[0x147fc6870]` are non-zero use `[0x147fc6870]`; else a list (pair at `0x147fc6880/0x147fc6888` when `[0x147fc6f80]` is set, otherwise `ProfileListStart/End` `0x147fc68b8/0x147fc68c0`), element size 8, index = i32 `ProfileNumber` at `0x147fc6878` (bounds checked). **Profile `+0x2a8` is the player's gold (i32):** `BUY_BUY` clicks were followed within 15 ms by -7800, -3400, -3600, and it changed live while the fuel slider was dragged.
* **Location** (global `CURRENT_LOCATION` `0x143a11940`, a pointer, null on the map screens; code `0xc7`, size `0x370`): `+0x8` class-name string, `+0xc8` city name (`UR`, `ZEMARAIM`), `+0x130` a second name (`SARGAS`, `VEGA`; faction or region [guess]), `+0x210` `MARK_INIT`, `+0x288` `City_generated.seria`, `+0x25c` i32 city type (1 UR, 5 ZEMARAIM: matches QoL's shop city types), `+0x274` f32 station fuel stock (our refuel formula in `mods/refuel.md`; read 0.0 on the first visit and 552106.88 on the second to ZEMARAIM, so it is filled on a visit).
* **Player fleet** (`PLAYER_ESCADRA` `0x143a13eb0` -> the Escadra): `+0x150/+0x154` position (0, 11000 at the start), `+0x158` speed (30.484 moving, 0 stopped), `+0x15c` heading (rad), `+0x498` / `+0x4a0` fuel / capacity doubles (5.4e6 / 10.88e6 at the start; **vanilla refuel baseline** with the refuel mod off: fuel fell about 277,000 per second while moving and rose about 267k to 413k per second docked), which confirms the fleet fuel offsets in the Fleet section.
* **GUI objects** (click hook `GUI_ClickFunc(ctx, gui*, button, id)`): `+0x8` class string (`Gui`, `List`, `Slider`), `+0xa40` element name (what `FindGuiElement` compares), `+0xa80` 4-byte value, `+0xad8` a Distortion resource name. A findings page on UI events is being written separately.

## Creature fields found by the ally work (2026-10-16)
| Offset | Meaning |
|---|---|
| `+0xad4` | side float: negative = enemy AI, positive = the player's side, 0 neutral |
| `+0xaf8` / `+0xb00` | the target Link and its node (the node can be a creature or a part of an enemy ship) |
| `+0xb28` | seconds until the next retarget (3.0 after a choice) |
| `+0xbd4` | AI flag: non-zero = not flown by the player (the flown ship has 0) |
| `+0xbdc` | driver state: 0 hold, 1 engage, 2 engage fixed (states 1 and 2 run `AiShipTick`), 3 move/wait, 4 leave/edge, 5 parked, 6 dead, 7 alarm; see [findings/ai/ai-behaviour-states.md](findings/ai/ai-behaviour-states.md) |
| `+0xc19` | **prize flag** (`m_prize`): the ship may be captured and sold after the battle; set by name for `Pollux` and `Kadesh Mk1` in the ship loader `0x1401b08a0`, or by a byte argument of the spawn function `0x140209b00` |
| `+0xc74` / `+0xc75` / `+0xc76` | ammo-choice flags re-rolled every 30 s from the target's stats by `AiRerollAmmoFlags` (`+0xc78` is its 30 s timer); the weapon controller turns them into AP / proximity / plain shell |
| `+0xd70` | the ORDER **role**: 1 unset, 2 bombing (the strike run), 3 support (no code behind it); the enemies use 0; the battle manager treats 1 as "the ship the player flies" (this replaces the older "launch mode (2 = per-target budget)" reading: the budget map belongs to role 2) |
| node `+0x28` | class code (Creature 47, Body 15, Frame 31, Node 7); node `+0x88` = master (parent); `+0xb8` = owner pointer (a part's creature); node `+0x48` = active flag |


## Engines: names, mount types and which ones swivel (2026-10-20)
`OL.seria` / `parts.seria` ids to in-game names (confirmed by the simulator session from battle data; "S" means static): `MDL_ENGINE_01` = RD-59 (swivels), `02` = RD-59S (static), `03` = D-30 (swivels), `04` = NK-25 (swivels), `05` = D-30S (static); `06` has no placeable prototype. The part prototype carries the mount type `m_slot_type` (before `m_oid` in `parts.seria`): 01 = 162, 03 and 04 = 146 (the same as all cannons, which rotate), 02 = 1121, 05 = 1105 (the type of rigid blocks such as ammo racks and fuel tanks), so the swivel follows the mount type (bit `0x80` set in 146 and 162 [guess for the mechanism]) [file]. The joint is a data object (serializer `Joint_SerializeFields`: `m_angle_enable/min/max`, `m_motor_enable/torque/speed`, `m_cw`). Engine stats `+0x100` = `m_mdl_at` (angular thrust, summed into creature `+0x1684` / `+0x1688`), `+0x104` = `m_mdl_leg_force`; only static engines (02, 05) carry `m_mdl_sectors_type = 4`.

## HGE vtable (`HGEVFTABLE` 0x1403672f0) [code, 2026-10-29]
The vtable is populated with real code pointers, so every media/audio call in the game goes through these slots. The resource proxies (`Media_Ensure*` / `Media_Release*` at 0x140178xx–0x140179xx) are thin wrappers that fetch a handle from the matching slot.

| Slot | Target | Meaning |
|---|---|---|
| +0x90 | 0x140174850 | `Resource_LoadFileData` — read a resource out of the attached ZIP packs, else the disk loader at +0x88 |
| +0x98 | 0x140174840 | `Resource_FreeFileData` |
| +0x138 | 0x14017c440 | `Sound_Load` — `BASS_SampleLoad`, with a stream-decode fallback |
| +0x140 | 0x14017c420 | `Sound_Free` — `BASS_SampleFree` |
| +0x160 | `Music_Load` | load a `BASS_MUSIC` module |
| +0x168 | 0x14017c7a0 | `Music_Free` — `BASS_MusicFree` |
| +0x178 | 0x14017c9c0 | `Music_SetAmplify` — `BASS_ATTRIB_MUSIC_AMPLIFY` (0x100) |
| +0x180 | 0x14017c7c0 | `Music_GetAmplify` — same attribute, float -> int; -1 with no device |
| +0x1c0 | `Stream_Load` | streaming file channel |
| +0x1c8 | `Stream_Free` | close the stream channel |
| +0x1e8 | 0x14017c220 | `Sound_ScaleChannelFrequency` — `BASS_ChannelGetInfo` then `SetAttribute(chan, BASS_ATTRIB_FREQ, info.freq * scale)` |
| +0x2e0 | 0x14016cc80 | `Gfx_RenderQuad` — quad/geometry render; also bumps the draw statistics `0x1403ef304` (quad count) and `0x1403ef30c` (accumulated area) |
| +0x300 | 0x14016cbb0 | resource-object factory: `ADD RCX,8; JMP 0x1400839d0`, builds a 0x60-byte object (vtable 0x140356768) from two read hooks |
| +0x308 | 0x14016cba0 | sibling factory: `ADD RCX,8; JMP 0x1400838e0` |
| +0x310 | 0x14016cd50 | **`Texture_Load`** — `(this, data, size, flag)`; size != 0 goes through `D3DX11CreateTextureFromMemory`, size == 0 through the disk loader. Still carries the bogus `rep_140161260_USER32.DLL::MessageBoxA` name in the database |
| +0x320 | 0x14016cd10 | adapter: call `vtable+0x10`, truncate the float result to int |

### HGE RNG: one MSVC `rand` LCG [code, 2026-10-29]

The HGE object's random-number virtuals are four trivially small functions
reached only through the vtable (there is no direct `call` to any of them in
`.text`), all decoding cleanly but **without a Ghidra function object** before
the batch-8 slot pass (four of them are the batch-8 agent-9 creation targets):

| vtable slot | addr | behaviour |
|---|---|---|
| +0x100 | 0x140174350 | **seed setter** `(this, u32 seed)`: `seed != 0` stores it; `seed == 0` calls the imported clock at IAT `0x140351660` and stores the result |
| +0x108 | 0x140174320 | **int in `[min, max)`**: steps the LCG, `SHR EAX,0x10`, `XOR EAX,ECX` (mixes the high half with the new state), `DIV R8D`, returns `min + remainder` |
| +0x110 | 0x1401742d0 | **float in a range**: steps the LCG, `SHR EAX,0x10`, `CVTSI2SS`, multiplies by the constant at `0x140366c18` (bits `0x37800080`, ~2^-16, which turns the 16-bit value into `[0,1)`) and then by the range argument |
| +0x118 | 0x140174310 | **get state**: `MOV EAX,[0x1439e8688]; RET` |

The generator is the classic MSVC `rand` LCG, with a **32-bit state at
`0x1439e8688`** (in the big `.data` block, zero-initialised: the address has no
file bytes at load time, so seeding is the first runtime access), multiplier
**`0x343fd`** (214013), increment **`0x269ec3`** (2531011). The state is updated
in place on every step (`IMUL EAX,[0x1439e8688],0x343fd; ADD EAX,0x269ec3;
MOV [0x1439e8688],EAX`). The float variant takes the high 16 bits
(`state >> 16`) and scales them by ~2^-16 to get `[0,1)`; the int variant mixes
the same high half with the new state, then takes a `DIV` remainder to land in
`[min, max)`. This is the RNG behind the `HGE->vtable[+0x110]`
re-arms in `Body_UpdateEffectTimers` (0.15 / 0.2 / 0.3 s) and the effects code.

### D3D11 shader layer (0x140080000–0x14009FFFF, ~246 functions) [code]
`0x1400817E0–0x14009FF80` is the game's whole D3D11 layer, not a "class factory" as the first pass guessed. Every class there was recovered from MSVC RTTI (`vtable[-1]` -> `CompleteObjectLocator` -> `TypeDescriptor` -> `.?AV<Class>@@`), because most of the members are virtual and have no direct callers. Layout of the block:

* `0x1400817E0–0x1400866FF` — `ComputeShader` / `CSGlitch`, `Texture`, `TextureSingle`, `RenderTarget` helpers, the D3D11 render-state (blend / rasterizer / scissor) helpers, plus `std::bad_cast` / `std::codecvt` boilerplate.
* `0x1400866FF–0x14009C430` — the `Effect` hierarchy: `Effect` (slots: release 5, draw 13, projection 17, matrix param 19, instance matrices 20, texture 21), `Shader` / `VShader` / `PShader`, **29 concrete `Shader*` classes** (`ShaderBackground`, `ShaderBloom`, `ShaderBlur`, `ShaderClouds`, `ShaderColor`, `ShaderDefault`, `ShaderDeferring*` ×7, `ShaderDepth`, `ShaderDithering`, `ShaderGlitch`, `ShaderLighting`, `ShaderLightingMap`, `ShaderMapPostProcessing`, `ShaderOutline`, `ShaderPost`, `ShaderPrebloom`, `ShaderPrebloomAndOutline(LOD)`, `ShaderRadialBlur`, `ShaderRainDrops`, `ShaderShadowMapping`, `ShaderShockwave`, …) and one `ConstantBuffer<CBConstants<ShaderX>>` per class (its upload is slot 0 of the CB vtable).
* `0x14009F8C0–0x14009FF80` — the `ShaderParam*New` value-binding family: `ShaderData`, `ShaderResourceView`, `ShaderParam{New,Float,Int,Matrix,Vector,Texture,TextureArray,TextureVector,VectorArray}New`, their constructors and scalar-deleting destructors.

Concrete-shader vtable slot convention: 1 = destructor, 2 = `Init`, slot 0 of the CB vtable = constant-buffer upload, 8 = `EmitVerticesA`, 9 = `EmitVerticesB`. The full per-class table (vtable address + every renamed member) is in [data/ghidra-sweep-2026-10-29-b3-agent1.md](ghidra/2026-10-29/ghidra-sweep-2026-10-29-b3-agent1.md); the renderer that drives the shader objects is in [rendering/render-pipeline.md](rendering/render-pipeline.md).

### `.rdata` slots created with the name withheld (31) [code, 2026-10-29]
Batch 8 created 166 function objects behind `.rdata` targets. 135 were named
(89 + 46) and **31 were created and plated but left `FUN_*`** because the
owning class or the operation is not provable. They are real vtable slots (each
target already decoded as a prologue/getter/thunk), not artefacts. The plates
carry the vtable/slot, parameters and behaviour; batch 9's `.rdata` agent is
re-proving the names. Full reasons:
[data/ghidra-sweep-2026-10-29-b8-agent2.md](ghidra/2026-10-29/ghidra-sweep-2026-10-29-b8-agent2.md)
§"Created + plated, left unnamed".

| addr | recorded behaviour (why unnamed) |
|---|---|
| `0x140104a80` | Escadra remove hook; linked-object field and player-background side effect do not name it |
| `0x14011bda0` | stage propagation + enable; class field names unknown |
| `0x14011caa0` | predicate on a `+0x178` sub-object of class code 2 |
| `0x14012cf20` | GUI map-sky layout/link step |
| `0x14012d210` | GUI child-group activation (overlaps `Gui_IsElementActive`/radio) |
| `0x14012da30` | map click/refresh handler |
| `0x14012dd90` | slider-list refresh (`slider_std`/`slider_green`, `list_add`/`list_remove`) |
| `0x14012e1e0` | inventory grid layout |
| `0x14012e7e0` | `lootBoxCoins()` wrapper |
| `0x14012e7f0` | slider drag with min/max clamp |
| `0x14012e8d0` | hover-driven slider (ship-zoom style) |
| `0x14012ece0` | GUI child-group deactivation |
| `0x14015de50` | HUD marker registration/draw (map cell pool `0x143faa680`) |
| `0x14015e930` | HUD marker registration/draw, second table |
| `0x14015f0d0` | body stats/label draw with `ZOOM_LEVEL-1` shadow fix-up |
| `0x14015f8d0` | trivial getter of `+0xa80` (value/alpha) |
| `0x14015f8e0` | accessor into the 0x18-stride vector at `+0xe88` |
| `0x14015f930` | returns `&(+0xa60)` std::string |
| `0x14015f950` | accessor into the 0x20-stride vector at `+0xe70` |
| `0x14015f990` | trampoline to slot `+0x368` |
| `0x140165860` | property parse callback for names `time` / `emo` |
| `0x14016bd10` | thunk `ADD RCX,0xe88; JMP 0x140150490`; target has no function object |
| `0x14016bdf0` | clamp `[0,1]` setter of `+0xa80` |
| `0x14016be10` | large GUI element initialiser |
| `0x14016bea0` | string setter that also stores `atof` into `+0xa80` |
| `0x14016bf00` | large GUI layout/refresh method (also the owner of two open funclets) |
| `0x14016c6d0` | typing/echo handler (plays `type_01`) |
| `0x140170b80` | constant getter `4096.0f` (`0x45800000`) |
| `0x14017c780` | forwards through the runtime-resolved pointer `DAT_1439e89b0` |
| `0x14017c800` | returns `-1` unconditionally |
| `0x140190c10` | property `WriteField` via `Node::WriteParameter_`; subclass unknown |

Batch 9 resolved 29 of the 31 withheld `.rdata` slots plus the Body slot (it
named `Slider_SetValue`, `Gui_ActivateElement` / `Gui_DeactivateElement`,
`Gui_OnHoverEnter`, `Gui_DrawElement`, `Gui_Update`, the `List_*` /
`ObjectList_*` accessors, `Frame_IsStatic`, `Escadra_OnElementRemoved`,
`lProperty_WriteField`, …); the table above is the batch-8 record, not the
current name list. Only **three names are still withheld** and are batch 10
agent 6's scope: `0x14017c780` (forwards through the runtime-resolved pointer
`DAT_1439e89b0`), `0x14017c800` (returns `-1` unconditionally) and
`0x14004c7e0` (Body vtable slot 72, `+0x240`, the fixed-`0.0f` forwarder to the
draw at `+0x238`). **TODO (parent):** replace those three rows with the
batch-10 result.

### `Cloud` / `Ground` / `Landpart` slots with no function object [code, 2026-10-29]

Six `.text` addresses are referenced from these three vtables but still had no
Ghidra function object after batch 9 (batch 10 agent 6 owns creating/naming
them):

| addr | table / slot |
|---|---|
| `0x1402f4b70` | `?AVLandpart@@` 0x140377060 or `?AVCloud@@` 0x1403770a0 / `?AVGround@@` 0x1403770e8 — exact slot TODO |
| `0x1402f4500` | same family — exact slot TODO |
| `0x1402f4140` | same family — exact slot TODO |
| `0x1402f4d90` | same family — exact slot TODO |
| `0x140316150` | same family — exact slot TODO |
| `0x1403365ac` | shared body used by two `Landpart` slots (+0x18 and +0x20, the same body twice) |

The vtable layout already proved by batch 9: `Landpart` 0x140377060 has slots
0x0 (dtor), +0x8, +0x10, +0x18/+0x20 (two copies of `0x1403365ac`), +0x28
(guard), +0x30; `Cloud` 0x1403770a0 and `Ground` 0x1403770e8 add the same slots
and **+0x38 = `Cloud_SetSpawnParams` / `Ground_SetSpawnParams`**. The spawn
object is 0x68 bytes (`Cloud`) / 0xa0 bytes (`Ground`): +0x0 vtable, +0x8 index,
+0xc x, +0x10 y, +0x18/+0x20/+0x28 child sprite vector, +0x30..+0x3c spawn
params, +0x44 scale, +0x48 timer (999 default int64), +0x50 -1.0, +0x54 word
flags, +0x58 = 2, +0x5c = 0.5, +0x60 param. **TODO (parent):** fill the slot
column and add the six names from batch 10 agent 6.

## Box2D build quirks [code, 2026-10-29]
The embedded engine is **Box2D 2.3.1**-shaped (the edge/polygon path is the `b2EPCollider` class, which 2.4 removed), but several layouts differ from the stock source:

* **`b2Pair` is 12 bytes here, not stock 8.** The broadphase pair buffer is at `b2BroadPhase+0x40`, count at `+0x4c`; the buffer is indexed as `index * 3 * 4`, and the pair sort (`b2SortHeapAdjustPairs` 0x140321930, called from `b2BroadPhase_UpdatePairs` 0x140321240) divides the byte length by 0xc. Bytes +0/+4 are `proxyIdA` / `proxyIdB`; the third dword is unidentified. Walk them with stride 0xc, not 8.
* **Joint vtables are six slots in a non-stock order**: `[0] GetAnchorA`, `[1] GetAnchorB`, `[2] GetReactionForce`, `[3] GetReactionTorque`, `[4] Dump`, `[5]` scalar deleting destructor. The joint `Dump` prints its own `b2XxxJointDef` reconstruction, so reading slot [4] names the class in one step.
* **Contact vtables are two slots** (`[0] Evaluate`, `[1]` scalar deleting destructor), with the destructor ICF-merged to `b2Contact_DeletingDtor` 0x140325a40 for all seven classes.
* **`b2ContactSolver` has seven methods**; the pair `SolvePositionConstraints` (Baumgarte 0.2, -0.015) / `SolveTOIPositionConstraints` (0.75, -0.0075) is the discrete-vs-TOI split. Details and the full map: [findings/box2d-function-map.md](findings/physics/box2d-function-map.md), layouts in [findings/box2d-struct-layouts.md](findings/physics/box2d-struct-layouts.md).

## CRT C-initialiser table `0x1403519e0`–`0x1403521a8` [code, 2026-10-29]
The `.rdata` run the batch-6 hand-off called `0x1403519e8–0x1403521a8` actually
starts one qword earlier, at `0x1403519e0`, and ends at `0x1403521a8` inclusive:
**249 pointers** (0x7c8 bytes). 247 point into the CRT-constructor block
`0x140001000–0x140004a60`; one entry is null (an unused CRT initialiser slot)
and one is `0x140334c38`, in the `/EH` funclet tail. Save for that one, none of
the targets had a Ghidra function object at the start of batch 7.

The entry shape is **not uniform**, so the `LEA RCX,[global]` derivation only
works on a subset:

* one-instruction stub, `LEA RCX,[<global>]; JMP <ctor>` — e.g. `0x140004a5c`
  = `LEA RCX,[0x140350510]; JMP 0x14033447c`;
* full C++ constructor — e.g. `0x140001000` = `SUB RSP,0x28; MOV ECX,0x40;
  CALL 0x140334094; LEA RCX,[0x14034b780]; ...`, which may initialise several
  globals in one body.

So `CInit_<Global>` is provable for the stub entries from the `LEA` operand; the
full-constructor entries need their global list read from the body instead. The
`CInit_*` family grouping was still being built by batch-7 agent 6 when this was
written — see the batch-7 section of
[data/ghidra-changes-2026-10-29.md](ghidra/2026-10-29/ghidra-changes-2026-10-29.md).

## Naming caveats: `rep_*` and `/EH` funclets [code, 2026-10-29]

* **The `rep_*` prefix is not evidence of identity.** It is a stale 1.151 signature-database label: hashing every `rep_*` body in `0x140000000–0x14006FFFF` found **0 of 207** with a byte-identical twin anywhere in the image, and 174 of the 199 embedded `<hex>` targets point *inside* an unrelated function (or mid-instruction). Sizes contradict the claimed imports too (`sqrtf`/`free` "replicas" of 2–5 KB). Consequences: never infer a call target's meaning from its `rep_...` label, and never leave a body unnamed just because it is a "replica" — it needs a body-level read. Known wrong examples: `0x140184430` (`..._atoi64` that is really `LinkVector_InsertAt`), `0x14025ecf0` (`..._free` that is a ~1.5 KB string builder), `0x140324330` (`..._FastFail?` that is `b2Island::SolveTOI`), `0x14016cd50` (`..._MessageBoxA` that is `Texture_Load`). A body-level re-match pass and its audit table are in `data/rep-audit-2026-10-29.tsv` (batch 6).
* **`/EH` funclets are owner-attributed, not individual functions.** The ~926 cleanup clones in `0x140337000–0x14034b77f` all have the shape "test a mask bit in the frame, clear it, destroy/free one member at frame+OFF, or deallocate and rethrow". The owning class is not recoverable from the funclet's own body or its own unwind record (all of them share one generic 6-byte-prolog `UNWIND_INFO`); it comes from the parent's FH4 `FuncInfo4` funclet list, reached from the `.pdata` `RUNTIME_FUNCTION` array (`0x148078000–0x14808c1ff`, 6869 × 12-byte records). The `0x1480xxxx` data xrefs are unwind records, **not** vtables, and the image has no FH3 data at all. Batch 6 parsed those tables and wrote `data/funclet-ownership-2026-10-29.tsv` (`funclet -> owner -> member offset`); funclets are named `<Owner>_EhCleanup_<member>` (e.g. `Body_EhCleanup_Mass`, `ShaderBloom_EhCleanup_0x30`) only where ownership is proved, and ownerless clones keep a family anchor and stay catalogued. Result [code]: **all 926 funclets in `0x140337000–0x14034b77f` have a proved owner** — 347 distinct owning functions, 829 with exactly one owner and 97 ICF-shared by 2+ owners (one body serving up to 34 classes); 761 have a Ghidra function object, 165 do not. 448 were renamed (112 distinct owners — the 83 funclets whose base label is still `SomethingWithLevelSerias` (now `Screen_UpdateLevelSeria`), `lootBoxCoins` 37, `Dialog_ExecuteChoiceActions` 35, `TarkhanGUIDispatchOperator` 26, `salvageMiniGame?` 23), 124 of them needing an `_sz<hex>`/`_b<bit>` disambiguator because one owner destroys the same frame slot under several guards. 176 `FUN_*` keep a proven owner but stay unnamed: 73 are ICF-shared (naming after one owner would be wrong), 72 have an owner that is itself a `rep_*` replica label, 27 have an uncertain owner name (`GUI_ClickFunc`). Family split of the 926: string 382, freeField 369, rethrow 104, linkFree 40, vdtor 16, vector 6, captain 3, other 5, nobody 1. The range now holds 762 function objects (176 `FUN_*`, 82 untouched `rep_*`, 504 named). Batch 8 then proved 7 more owners from their bodies (all stale-`rep_*` game classes: `Fleet_CreateEscadraFromShips`, `Moral_BuildMiniFigPanel`, `Escadra_AddIntelEntry`, `Escadra_CopyFrom`, `Creature_AddLandingLights`, `Gui_CopyConstructor`, `Shader_AddParam`) and named/plated their 7 funclets, leaving **66 open** — 31 generic container/allocator helpers, 2 FX spawners, 23 subsystem procedures, 5 edge cases and 5 with no function object. The split and every owner→member→funclet row are in [data/ghidra-sweep-2026-10-29-b8-agent3.md](ghidra/2026-10-29/ghidra-sweep-2026-10-29-b8-agent3.md) §3. Batch 9's funclet agents are working that 66; their notes, not this paragraph, are the live count.

**The five `_CxxThrowException` bodies are funclets, not primaries.** `0x140336c80`, `0x140336d20`, `0x140336df0`, `0x140336ea0` and `0x140336f00` sit inside the funclet range and carry stale `rep_..._CxxThrowException` labels from the 1.151 signature DB. Batch 8 read their own prologues/`UNWIND_INFO` and called them primaries; batch 9 reversed that from the `FuncInfo4` lists: no CALL xref, establisher frame in RDX, `UNWIND_INFO` flags 0, `_CxxThrowException(0,0)` rethrow epilogue, in the funclet-only band [code, 2026-10-29]. Each is a container rethrow guard — destroy/free a range at the frame fields `+0x28/+0x38/+0x40/+0x48/+0x50/+0x58/+0x70/+0x78/+0x80/+0x88/+0xd0` (one of `Array_DestroyRange24`, `DeleteArray32`, `DeleteArray56`, `deallocate`), or `memmove` the saved begin/end back. Three are named after their proved owners — `0x140336c80` = `Vector24_InsertReallocate_EhCleanup_0x70`, `0x140336d20` = `VectorString56_InsertReallocate_EhCleanup_0xd0`, `0x140336df0` = `VectorString_InsertReallocate_EhCleanup_0x70`; `0x140336ea0` / `0x140336f00` are the `+0x98` family of the same owner `0x140013160` (still a stale `rep_*`), which batch 10 agent 9 owns.

**Batch-10 funclet owners (pending).** Batch 10 agents 1–2 close the last 52
open funclets in `0x140336730–0x140350510` by proving the owner first and then
naming the funclet. Any new owner class they prove (and the funclet→owner pairs)
belongs here; at the time this section was written the agents had not posted
their results. **TODO (parent):** fold the proved owner classes from
`data/ghidra-sweep-2026-10-29-b10-agent1.md` / `-agent2.md` into this
paragraph, and update the funclet counts in the bullet above (52 open at the
start of the wave). Do not treat this paragraph as a result.

## Post-sweep additions (2026-10-30) [code]

From the classification/family pass; see
[data/ghidra-changes-2026-10-30.md](ghidra/2026-10-30/ghidra-changes-2026-10-30.md).

### `__CxxFrameHandler4` (no 0x19930520)

The binary uses FH4 exclusively. Funclet ownership walk:
`.pdata` RUNTIME_FUNCTION → `UNWIND_INFO` with `UNW_FLAG_EHANDLER` → handler-data
`FuncInfo4` (RVA from the handler tail) → header byte → compressed
`UnwindMap` / `TryBlockMap` → type-3 unwind actions and handler
`dispOfHandler` / continuation offsets. Handler RVAs `0x334494`, `0x334510`,
`0x336594`, `0x3365ca` all share this encoding.

### `ConstantBuffer<T>` vtables (shader layer)

Slot 1 is the scalar-deleting destructor; it calls `ShaderData_ResetVTable`
then frees. Class names come from `CompleteObjectLocator` →
`pTypeDescriptor` (`.?AV?$ConstantBuffer@…@@@@`). Nine single-owner trees:

| vtable | class |
|---|---|
| `0x140356ad8` | `ConstantBuffer<CBMatrix@Effect>` |
| `0x140356c38` | `ConstantBuffer<CBConstants<ShaderBackground>>` |
| `0x140356da0` | `ConstantBuffer<…Bloom…>` |
| `0x1403572f8` | `ConstantBuffer<…DeferringClose…>` |
| `0x140357478` | `ConstantBuffer<…DeferringCloseAndPrebloom…>` |
| `0x140358a10` | `ConstantBuffer<…RainDrops…>` |
| `0x140358c18` | `ConstantBuffer<…Shockwave…>` |

Five destructors are MSVC ICF folds serving 2–9 of these instantiations
(`ConstantBuffer_ScalarDeletingDestructor_SharedA–E`); the plate lists every
owning vtable.

### `std::_Tree` node layout

`+0x00` left, `+0x08` right, `+0x10` parent, `+0x18` colour, `+0x19` isnil;
value starts at `node + 0x20` unless the plate says otherwise. Node sizes seen:
0x28, 0x30, 0x40, 0x48, 0x68. `RbTreeStride<N>` uses N = decimal byte size.

### `std::list` node (this build)

`+0x00` next, `+0x08` prev, payload at `+0x10`; most instantiations allocate
0x18 or 0x20 bytes (`List_PushBackNode24*`, `ListStride24_PushBack`).

### Field blockers for the next pass (from P2e)

These offsets are used by 300+ remaining `needs structures` bodies and are not
yet in the sections above. Recording them here so the next pass can promote
whole families.

**Gui** (blocks ~40 bodies): `+0xa34`, `+0xa39`, `+0xa3c`, `+0x91c`, `+0x929`,
`+0xee8`, `+0xcc8` (second string), `+0xc98`, `+0xab8..+0xad0`, `+0xd70`,
`+0xd74`, `+0xdbc`, `+0xdc0`.

**Sprite**: `+0x78` owner, `+0x90` name, `+0xdc`, `+0x114..+0x124`, `+0x160`
part list (7 bodies).

**Property / linked map-object record**: key `+0x28`, name string
`+0xc8/+0xd8/+0xe0`, tiebreak `+0x108`, owner-node list `+0x100`, payload dword
`+0x2b4` (15 bodies).

**Body** (missing from the §Body table): `+0x80c` enabled/armed flag (used by
5 renames), `+0x808` `m_mdl_side`, `+0x818/+0x814/+0x844` power factor/flags,
`+0x92c`, `+0x1c0` flag word, `+0x7ac`, `+0x100` dependant list.

**Creature** lists: `+0x1378/+0x1380` launch items, `+0x1498/+0x14a0` sensors,
`+0x1348/+0x1350` power consumers, `+0x1540/+0x1548` (stride 0x30),
`+0xc80` double fuel quantity, `+0xc18`.

**Profile**: `+0x3f0` tutorial trigger value; `+0x1f8/+0x200` is the fleet list
also reached through `Get_Profile_`.

## NPCs (`Profile+0x2c0` = `m_npcs`) and the hire screen [code, 2026-10-30]

`m_npcs` is a `DLL<NPC>` head at Profile `+0x2c0`, count at `+0x2c8`. The name
comes from the serializer, which registers the property as `"m_npcs"` at
`profile+0x2c0` (`0x140297a60`), so the list is part of the save.

Population chain:

* `Profile::Profile` `0x140289530` creates it **empty**: `New(0x18)` sentinel,
  self-linked, stored at `+0x2c0` (object size 0x5e8).
* `NPC_ConstructRecord` `0x14028b960` allocates a 0x158-byte NPC, constructs it,
  appends a node and increments `+0x2c8` (`_Xlength_error("list too long")` on
  overflow).
* Callers: event/prologue setup `0x1402a37c0` (16 sites), `Prologue_SpawnEventGroups`
  `0x1402a7f60`, endgame spawn `0x140261a20`. Event data sets NPC flags, e.g.
  `*(npc+0xf9)=1`.

NPC record (`NPC`, 0x158 bytes, serialized by `Npc_RegisterProperties` `0x14023fbd0`):
`+0x00` vftable, `+0x08` class name, `+0x48` `m_loyalty` (stars = `loyalty / 3`),
`+0x50` `m_name`, `+0x70` `m_fullname`, `+0x90` `m_description`,
**`+0xb0` `m_location` (city name)**, **`+0xd0` `m_ship_first` (ship design name)**,
`+0xf0` `m_ship_first_seed` (int RNG seed), `+0xf6` `m_joined`,
**`+0xf9` `m_tarkhan`** (`0` = hireable merc ship, `1` = Tarkhan). All five strings
are `EscadraName` (0x20 bytes).

Hire screen: `somethingHireShips_` `0x140266100` (called from `0x140265d80`
with `CURRENT_LOCATION`) iterates `m_npcs`, keeps NPCs whose `+0xb0` string
equals `Location+0xc8`, spawns a pier preview of `+0xd0`, reseeds from `+0xf0`,
prices `floor(Creature+0x15d0 / 100) * 100` and draws the `for_hire` / `for_join`
(endwar) / `for_tarkhan` (`+0xf9 != 0`) card. `Prologue_SpawnEventGroups`
(`0x1402a7f60`) assigns city types `2..6` into `Location+0x25c` and stocks
type-6 (mercenary) cities with up to 5 `m_tarkhan == 0` ship cards from
`Fleet_SpawnRandomShips` pool 2; `spawnEndgameShips?` (`0x140261a20`) stocks
endgame cities with up to 3 free `for_join` cards from pool 4.
**There is no per-ship mercenary flag**: after hiring (`GUI_ClickFunc` `0x140136cfe`),
the pier `Creature` is linked directly into the player's `Escadra`; nothing marks it.

Full write-up: [findings/mercenary-ships.md](findings/strategy/mercenary-ships.md).
