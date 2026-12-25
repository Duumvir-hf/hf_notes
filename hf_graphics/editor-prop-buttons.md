# Editor PROPERTIES toggle buttons (`ED_PROP_LEFTTHRUST` .. `ED_PROP_EVAC`) — 1.163

Status: read in Ghidra 2026-12-22 against `Highfleet.exe.unpacked.exe` 1.163 [code]; data read from `Libraries/parts.seria`, `Objects/Designs/*.seria` [file]. Nothing was patched or called live.
Scope: the 7 buttons in Extended Editor `EDIT -> PROPERTIES`, row `L. THRUST`, `R. THRUST`, `LEG`, `CANNON #1`, `CANNON #2`, `MISSILE`, `EVAC`. The `1..12` layer buttons are not covered here.

## Short answer

* **5 of the 7 are real `m_spasmcode` toggles** (plus a few companion fields): `L. THRUST`, `R. THRUST`, `LEG`, `CANNON #1`, `CANNON #2`.
* **`MISSILE` and `EVAC` are dead buttons in 1.163.** The native panel builder creates them, but `GUI_ClickFunc` has no name branch for either and `setupPropsSecondaryMapModes` has no checked-state branch for either: clicking them does nothing, writes nothing, never changes appearance. Their strings (`ED_PROP_MISSILE` `0x14035cee0`, `ED_PROP_EVAC` `0x14035cef8`, labels `MISSILE` `0x14035ced8`, `EVAC` `0x14035cee8`) are referenced only from the builder (`0x1400c9110` / `0x1400c91eb`).
* **`CANNON #1` and `CANNON #2` are exact duplicates** in 1.163 (same codes, same flags, same checked predicate). Both toggle `{200, 210}` and the `m_meta` bit mask `0x1801`.
* Old note "`ED_PROP_CANNON_01/02 {200,0xd2} (logic 200/0xd2)`" is wrong on the logic part: these buttons **never touch `m_logic` / `m_logic_active`**; vanilla cannons have no `m_logic`. Also code `210` (`0xd2`) has **no handler** (it is not "the same handler, gated"); see below.

## Native click branches (`GUI_ClickFunc` `0x14012f120`)

Common shape (each branch copies the selected-link vector, loops 0x18-byte links, takes `node = entry+8`, skips non-Body via `0x140049e00(node, 0xf)` = `(*(u64*)(node+0x28)&0xf)==0xf`, then edits each selected Body independently; one click can turn some selected parts on and others off):

* selection vector: `0x1400db090` (`DAT_1403ef3a0` if `DAT_1403ef370 != 0` else `DAT_1403ef3d0`), copied with `0x14012a4b0`, sized by `0x1400530e0`, indexed by `0x1400188e0`.
* helpers: `0x140053d10` = `IntVector_Contains(owner, value)` on the int vector at `+0x370`; `0x140053d50` = `IntVector_RemoveValue(owner, value)` (removes **every** equal element, memmoves tail); `0x1400741c0` = `VectorUInt32_PushBack(vector header, &value)` (no dedupe); `0x14001dab0` = `Part_HasAllFlags(body, mask)` = `(qword at +0x1c0 & mask) == mask`.
* `R15D` is zeroed once at `0x14012f1bc` and never changed on the path into these branches, so the LEG clear-path store `[part+0x3c4] = R15D` writes `0`.
* All branches jump to the common epilogue `0x14013e3fe`.

| Button (id string) | Click branch (compare..end) | Edit (per selected Body) |
|---|---|---|
| `ED_PROP_LEFTTHRUST` (`0x14035ce38`) | `0x14013bcc9..0x14013bdcc` | if `Contains(100)` or `Contains(102)`: `Remove(100)`, `Remove(102)`; else `Push(100)`, `Push(102)` |
| `ED_PROP_RIGHTTHRUST` (`0x14035ce60`) | `0x14013bdd1..0x14013bedc` | if `Contains(101)` or `Contains(103)`: `Remove(101)`, `Remove(103)`; else `Push(101)`, `Push(103)` |
| `ED_PROP_LEG` (`0x14035ce78`) | `0x14013bee1..0x14013c00f` | if `Contains(400)`: `Remove(400)`, `Remove(410)`, byte `+0x7b0 = 0`, dword `+0x3c4 = 0`, byte `+0x3c8 = 0`. Else: `Push(400)`, `Push(410)`, byte `+0x7b0 = 1`, dword `+0x3c4 = 400`, byte `+0x3c8 = 1` |
| `ED_PROP_CANNON_01` (`0x14035ce98`) | `0x14013c014..0x14013c14b` | if `Contains(200)` or `Contains(210)`: `Remove(200)`, `Remove(210)`, then `if Part_HasAllFlags(+0x1c0, 0x1801) qword[+0x1c0] ^= 0x1801`. Else: `Push(200)`, `Push(210)`, `qword[+0x1c0] \|= 0x1801` |
| `ED_PROP_CANNON_02` (`0x14035cec0`) | `0x14013c150..0x14013c28b` | **identical to CANNON_01** (same `200`/`210` tests in the same order, same `0x1801` meta OR/XOR) |
| `ED_PROP_MISSILE` (`0x14035cee0`) | none | nothing (no compare in `GUI_ClickFunc`; only builder ref `0x1400c9110`) |
| `ED_PROP_EVAC` (`0x14035cef8`) | none | nothing (no compare in `GUI_ClickFunc`; only builder ref `0x1400c91eb`) |

Details/quirk notes:
* L/R: the decision is `contains(first) || contains(second)`; a stray single code triggers removal of both, and add only happens when neither is present.
* LEG: decision depends on `400` only. If `400` is absent but `410` is present, the add path `Push(410)` duplicates it (no dedupe in `Push`). Off/on also overwrites `+0x3c4`/`+0x3c8` (an engine's `m_logic=200`/active is wiped if LEG is toggled off on it).
* CANNON: the remove path only clears `m_meta` bits when **all three** bits of `0x1801` are set. On a part whose initial `m_meta` is `0x2801` (hull/FERMA parts), toggling CANNON on then off gives `0x2801 -> 0x3801 -> 0x2000` (bits `0x1` and `0x800` are lost). On a normal cannon part (`0x1801`) it round-trips cleanly.
* The `IsStateActive` check (`vtable+0x78`) seen in `Part_HandleCommand` is not in the editor branches; only the class-0xf check is.

## Checked state (`setupPropsSecondaryMapModes` `0x140146840`)

Called with RCX = a GUI element whose class is `0x4000f`; it reads the element's own name (`RCX+0xa40`), and for a match loops the same selected-link vector with the same class-0xf filter. The predicate is **OR across selected Bodies** (loop stops as soon as a match is found: `if (found) break`). On a match it sets the element's background media name to `backnameChecked` (`element+0xb18`), otherwise to `backname` (`element+0xab8`), via `EscadraName_GetBuffer 0x140023940` + `Gui_ResolveMediaName 0x14016bc70`.

| Button | Checked predicate (one selected class-0xf Body satisfies) | Refresh branch |
|---|---|---|
| L. THRUST | `Contains(100) && Contains(102)` | `0x14014e8de..0x14014e9b8` |
| R. THRUST | `Contains(101) && Contains(103)` | `0x14014e9bd..0x14014ea97` |
| LEG | `Contains(400) && Contains(410) && *(int*)(body+0x3c4)==400 && *(u8*)(body+0x7b0)!=0` | `0x14014ea9c..0x14014eb8f` |
| CANNON #1 | `Contains(210) && Contains(200)` | `0x14014eb94..0x14014ec6a` |
| CANNON #2 | `Contains(210) && Contains(200)` (same) | `0x14014ec6f..0x14014ed43` |
| MISSILE | no branch (appearance never updated by refresh) | — |
| EVAC | no branch (appearance never updated by refresh) | — |

Note checked state does not test `m_meta` (a part with `200+210` but cleared meta still shows checked), and LEG checked requires all four fields even though click removes on `400` alone.

## Serialization (Body::SerializeHeader `0x14004f010`, `Log_WriteIntVector 0x140051420`)

Keys are written only when non-default:

| Field | Offset | Key (string addr) | Format |
|---|---|---|---|
| `m_spasmcode` | `+0x370` int vector | `0x140353410` | one line per int: `m_spasmcode=<dec>` (repeated, order preserved); omitted when empty |
| `m_meta` | `+0x1c0` u64 | `0x140352fec` | `m_meta=<unsigned decimal>`; omitted when 0 (`0x1801` -> `m_meta=6145`) |
| `m_logic` | `+0x3c4` int | `0x1403530d8` | `m_logic=<dec>`; omitted when 0 |
| `m_logic_active` | `+0x3c8` u8 | `0x1403530e0` | `m_logic_active=true`; omitted when 0 (no `false` written) |
| `is_leg` | `+0x7b0` u8 | `0x14035313c` | `is_leg=true`; omitted when 0 (no `false` written) |

In vanilla `Libraries/parts.seria`:
* engines `MDL_ENGINE_01..05` (+ `MDL_ENGINE_041`): `m_logic=200`, `m_logic_active=true`, `m_spasmcode=1,3,100,102`.
* legs `MDL_LEG_01..04` and `MDL_LEG_WALKER_*`: `m_logic=400`, `m_logic_active=true`, `is_leg=true`, `m_spasmcode=27,400,410`.
* guns (`MDL_CANNON_*`, `MDL_RSZO_220`, `MDL_PROTECTOR_01`, `MDL_CANNON_IRONWORKSLUX`): `m_meta=6145`, `m_spasmcode=6,5,15,26,200,210`; no `m_logic`.
* `MDL_EVAC`: `m_logic=210`, `m_spasmcode=500`, `m_meta=2199023255552` (`0x20000000000`), no `m_logic_active`, no `is_leg`.
* Saved ship designs (`Objects/Designs/*.seria`) carry the same fields per part block, e.g. `Egida.seria` has cannon blocks with `m_meta=6145` and `m_spasmcode=200` / `m_spasmcode=210`, and leg blocks with `m_logic=400`, `m_logic_active=true`, `is_leg=true`. 79 stock designs contain bank-2 codes `101/103` (`Yars`, `Courageous`, `Meteor Mk2`, ...); the library templates are all bank 1 (`100/102`).

## What the codes actually do (1.163)

`Part_HandleCommand 0x1400533f0`: returns false only if `command.count (+0xC) < 1`; if part active (`vtable+0x78`) scans `part+0x370` ints and runs the first matching handler (exact code match); unknown codes fall through; returns true.

| Code | Handler | Effect |
|---|---|---|
| 100 (0x64), 101 (0x65) | `Engine_ServoUpdate 0x140053690` | Swivel-engine servo for bank 1 / bank 2. Command value `+4` = target angle; error = wrap(target - `part+0x138`), linear gain `P * Stats+0x108 * P` (P = power `+0x818`, x0.25 under arcade flag `0x147fc6fd4`), max torque `mass/100`, applied by `Joint_SetMotor` to each joint in `part+0x230`. Requires power != 0. Player `Player_SendThrustCommands 0x1402a9300` sends 100/101 every tick (even idle: angle 0) for bank 1/2. |
| 102 (0x66), 103 (0x67) | `Engine_ApplyThrustForce 0x140028360` | Thrust for bank 1 / bank 2. Value `+4` = strength, angle at `+0x10`. Gates: power `+0x818 != 0`, `+0x848 == 0` (uncovered), owner is a creature, `cos(cmd_angle - part_world_angle) > 0`, temperature `+0x2ec < 500`, lockout `+0x810 == 0`, fuel (player). Force = `Stats.m_mdl_thrust(+0xf8) * strength * g` (plus perks/ramp/f(X)); adds heat dose; adds to bank sums creature `+0x17fc` (if list has 0x66; 0x66 wins over 0x67) or `+0x1800`. `Creature_AccumulatePartStats 0x1400714b0..` classifies engines into banks from the same list (`+0x848 == 0`, codes 0x66/0x67 and 0x64/0x65). |
| 200 (0xC8) | `Part_HandleRotateCommand 0x140053870` | Gun/turret traverse servo. Value `+4` = target angle. Returns if power `+0x818 == 0`, or if `Stats.m_mdl_ammobox_need != 0` and `part+0x820 == 0`. Optional parallax: if owner has target link `+0xb00` (or `+0xb18` when `part+0x84c` `m_weapon_type == 1`), aim ray from ship centre and turn the gun to point at the ray point at target range from the gun's own position. Error = wrap(target - `part+0x138`), deadband 0.01 rad, `sqrt` easing, motor speed `P*P*Stats+0x108*e`, torque `mass/100`, via `Joint_SetMotor` on `part+0x230`. AI `AiWeaponController 0x14007a8d0` sends `{200, angle}` to every gun in both groups (`+0x13a8`, `+0x13c0`); player path `UpdateShipsAndMapFrame` (`0x1402aa351`, `0x1402aa380`) sends `{200, angle}` to both gun lists. |
| 210 (0xD2) | **none** | If the list contains 210, the dispatcher compares `(float)command.value` with `(float)part->m_weapon_type (+0x84c)`; equal or not, it then falls through the shared tail (which only handles 200/400/410) and returns true. No write, no call, no state change. No caller of `Part_HandleCommand` in 1.163 constructs a code-210 command (all callers send 100/101/102/103, 200, or 410). It is an inert legacy entry in vanilla cannon lists. (Corrects earlier note calling it "same handler, gated".) |
| 400 (0x190) | joint loop in `Part_HandleCommand` | Value `+4` = speed. For every joint in `part+0x230`: type 0 (distance strut) -> `Link_UpdateDistance 0x140192f50`; otherwise `Joint_SetMotor(joint, (cw? +1 : -1) * speed * 1.5, torque = (speed != 0 ? Stats.m_mdl_leg_force : 0))`. No sender of code 400 exists among `Part_HandleCommand` callers in 1.163; the leg motion itself is driven directly by `creatureLogic` case 400, so this command is a legacy/manual motor hook. |
| 410 (0x19A) | gear switch in `Part_HandleCommand` | Only when `part+0x3c4 == 400`. Value < 0 toggles state `+0x3cc` (0/1 -> 2 deploy, 2/3 -> 0 retract); value 1 -> state 0 (retract); value 3 -> state 2 (deploy). Sender: `Creature_BroadcastCommand19A 0x140079b20` builds `{0x19a, value}` and sends it to every Body part of the creature, skipping when `creature+0xb48 == value`; callers include `Input_KeyUp` GEAR action 0x1007 with value -1, `aiShipDriver`, spawners. The state machine in `creatureLogic` case 400 then drives the leg revolute/strut joints. |

Companion fields:
* `+0x7b0` (`is_leg`): read by contact processing `Physics_ProcessContactRecord 0x1402849a0` (no contact damage for arcade-battle legs, etc.). Needed for a part to behave as a leg.
* `+0x3c4 == 400` + `+0x3c8 != 0`: `creatureLogic` leg state machine runs (state in `+0x3cc`, 0 retract/1 retracted/2 deploy/3 deployed; motor target = joint limit chosen by cw flag; strut frequency 10 Hz retracted, `clamp(mass/(legforce*1000),3,10)` Hz deployed, 1 Hz moving).
* `+0x1c0 & 0x1801 == 0x1801`: the only reader of the **full mask** is `Body_DieExplode 0x140023bc1..0x140023bcc`: it chooses the `GUN_MSG` localized string for the part's death message instead of the category-based message (hull/armor/fuel/engine/...).
* **But `0x1801` is not otherwise isolated — bit 0 (`0x1`) is shared with two other meta tests**, so changing a gun from `m_meta=0x1801` to plain module meta `0x20000000000` changes more than the death text:
  1. **Rupture debris on death.** `Body_SpawnRuptureDebris 0x140019d60` returns immediately when `(meta & 0xd) != 0`. A `0x1801` body has bit 0 set, so it skips the rupture-debris spawn (logic-550 debris bodies + `ruptur` sprites; called from `Body_DieExplode` at `0x140024eed` with `zoomGate=1`, which itself requires `ZOOM_LEVEL >= 3.5000036` and `_DAT_1403c0de8 > 0.33`). With `0x20000000000` (`meta & 0xd == 0`) that debris is spawned (when the zoom gate passes).
  2. **Blast / inverse-square force scale.** `Body_ApplyBlastForce 0x14002d287` and `Body_ApplyInverseSquareForce 0x14002d4a4` both do `TEST meta, 0x40d`; when any of those bits is set they replace the force multiplier `body->radius` (`+0x20c`) with the constant `0.01` (`0x14035466c`). `0x1801` qualifies via bit 0; `0x20000000000` does not, so the force on the body becomes `radius / 0.01` times larger (e.g. roughly 300x for radius 3, 1000x for radius 10). `Body_ApplyBlastForce` is called for every candidate body in `Body_Explode` (and from `FireShell 0x140032344`); `Body_ApplyInverseSquareForce` is called from `creatureLogic` at `0x140040cde`.
  3. Other meta tests that include bit 0/`0x800`/`0x1000` are **equality** tests whose full mask neither `0x1801` nor `0x20000000000` satisfies, so their outcome is unchanged: `0xd`, `0x405`, `0x205`, `0x2801`, `0x105`, `0x20005`, `0x5` (byte), exact `0xd` / `0x10015` / `0x205`. `0x2801` equality in `Physics_ProcessContactRecord 0x1402851e6/0x1402852b2` (structural/hull handling) is false for both `0x1801` and `0x20000000000`. Bit 12 (`0x1000`) appears in no other mask; bit 11 (`0x800`) appears in `0x2801`/`0x1801`/`0x8001` (the `0x8001` is only an OR write for rupture debris, not a test).
  4. `0x20000000000` itself has no reader found in 1.163 (only literal occurrence is `Editor_GenerateSlots 0x14020c069`, which sets/clears it for slot category 2 MODUL); swapping `0x1801 -> 0x20000000000` therefore mainly loses the gun death text, un-skips rupture debris and removes the 0.01 force multiplier. Swapping to hull meta `0x2801` would additionally flip the `0x2801` equality tests (contact handling etc.).
* Firing does **not** depend on `m_spasmcode`: `Creature_AccumulatePartStats 0x140071748..` sorts guns into lists `+0x13a8` (group 0) / `+0x13c0` (group 1) when `Stats+0x144 != 0`, `Stats+0x140 != 0` and by `m_weapon_type (+0x84c) == 0` / nonzero. Removing code 200 stops the gun from traversing (AI aim-tolerance 0.025 rad then usually blocks AI fire; player can still fire along the fixed barrel angle). Removing 210 changes nothing in 1.163. Removing 102/103 means no thrust/bank contribution for that engine; removing 100/101 stops swivel servo updates.

## Data / verification commands

* `parts.seria` counts (2026-12-22): 173 Body parts total, 63 with `m_spasmcode`; 12 gun-type parts with `{6,5,15,26,200,210}` and `m_meta=6145`; 9 legs with `{27,400,410}`, `m_logic=400`, `m_logic_active=true`, `is_leg=true`; 6 engines with `{1,3,100,102}`, `m_logic=200`, `m_logic_active=true`.
* Ghidra key addresses: `GUI_ClickFunc 0x14012f120`, `setupPropsSecondaryMapModes 0x140146840`, `Part_HandleCommand 0x1400533f0`, `Part_HandleRotateCommand 0x140053870`, `Engine_ServoUpdate 0x140053690`, `Engine_ApplyThrustForce 0x140028360`, `Creature_AccumulatePartStats 0x140071380` (gun list at `0x140071748`, engine bank scan at `0x1400714b1`), `Creature_BroadcastCommand19A 0x140079b20`, `Body_DieExplode 0x140023ac0`, `Body::SerializeHeader 0x14004f010`.
* The two `CANNON` branches can be diffed byte-for-byte in `0x14013c014..0x14013c14b` vs `0x14013c150..0x14013c28b`: same compares/orders/constants.
