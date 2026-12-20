# `Body` logic slots: `m_logic_i1..i4`, `m_logic_f1..f4`, `m_logic_s1` (1.163 + 1.151 check)

Tag **[V]** (every offset, name and reader below was read from the program) unless marked **[code]** (one disassembly pass, no second source). All addresses are 1.163, image base `0x140000000`.
Question answered: where the game uses `m_logic_i1`, and whether other `m_logic_*` fields exist.
Related: [creature logic ID map](creature-logic-id-map.md), [ship serializer](../ships/ship-serializer.md), [logic 120](../combat/logic-120-delayed-airbrake-warhead.md).

## Summary

`m_logic_i1` is **`Body + 0x3e4`**, one of nine generic per-logic scratch slots on a part body.
It is a real registered property (that is why the name exists in the image), but **the only gameplay code that reads it is `creatureLogic` (`0x140033b90`)**, and only for a handful of logic ids.
Vanilla `parts.seria` not mentioning it is expected: `Body_InitDefaultFields` zeroes all nine slots for every body and vanilla data never writes them.
Outside `creatureLogic` only three functions touch the field: `Body_InitDefaultFields` (zero), `Body_DeserializeHeaderProperty` (property applier: name -> field) and `SerializeHeader` (save).

## The family (same 14 names in both builds)

String tables: 1.163 `m_logic` `0x1403530d8`, `m_logic_active` `0x1403530e0`, `m_logic_editor` `0x1403530f0`, `m_logic_i1..i4` `0x140353458/68/78/88`, `m_logic_f1..f4` `0x140353498/a8/b8/c8`, `m_logic_s1` `0x1403534d8`, `m_logic_l1_saved.id` `0x140353590`; 1.151 has the same set at `0x140326fc0..0x140327478`.

| property | 1.163 offset | type | who uses it |
|---|---|---|---|
| `m_logic` | `+0x3c4` | i32 | dispatch key of `creatureLogic` (`Part_UpdateDispatch` `0x140054b20`); also written from the ammo record (`BulletImpact__`) and by missile launch code |
| `m_logic_active` | `+0x3c8` | u8 | gate: `creatureLogic` runs only while non-zero; one-shot cases clear it to stop themselves |
| `m_logic_editor` | `+0x4f0` | std::string | serialized and settable, **no gameplay reader** (only `SerializeHeader` `0x14004ffa1`, applier `0x14002639f`, string assign `0x140027b80`) |
| `m_logic_i1..i4` | `+0x3e4 / 3e8 / 3ec / 3f0` | i32 | scratch, see the reader table below |
| `m_logic_f1..f4` | `+0x3d0 / 3d4 / 3d8 / 3dc` | f32 | the busy slots: countdown timer, rocket burn time/drag, arming power, missile terminal turn-rate scale |
| `m_logic_s1` | `+0x3f8` (size `+0x408`) | std::string | serialized name -> field assign at `0x1400276cc`; no reader found |
| `m_logic_l1_saved` | Link, serialized as `m_logic_l1_saved.id` | Link | a saved link, only the serializer (`0x1400513d3`), the applier (`0x140027ab8`) and the relink error string (`0x140352dc8`) use it |

Only `Body` registers these names: a byte-pattern search for `6d5f6c6f6769635f` ("`m_logic_`") has exactly one instruction hit, the name compare `MOV RCX,0x5f6369676f6c5f6d` at `0x14002745a`; every other hit is a string constant.
No Ammo, Stats, Creature or Level record parses `m_logic_*`.

## How a value gets in

* `Body_InitDefaultFields` zeroes them: qword stores at `0x1400498ff` (`+0x3cc`, i.e. the state counter plus `f1`), `0x140049906` (`+0x3d4`), `0x14004990d` (`+0x3dc`), `0x140049914` (`+0x3e4`), `0x14004991b` (`+0x3ec`), and the `+0x3f8/+0x418/+0x438` strings to empty.
  So every body starts with state 0, `f1..f4 = 0`, `i1..i4 = 0` and empty strings.
* `Body_DeserializeHeaderProperty` is a name-dispatched property applier: it compares the incoming name with the `m_logic_` literal plus the suffix and stores the value (`i1` `0x140027495`, `i2` `0x1400274df`, `i3` `0x140027529`, `i4` `0x140027573`, `s1` string assign `0x1400276cc`).
  Values arrive as `double` and are converted: `CVTSD2SS` -> `CVTTSS2SI` -> int store (`0x14002748a..0x140027495`), so `m_logic_i1=3.9` becomes 3.
  This is why a hand-written `m_logic_i1=` line in a ship or part file works even though the editor never offers it.
* `SerializeHeader` (`0x14004f010`) saves them back when non-default (`i1` read at `0x140050e9b`, `i2..i4` at `0x140050ee5/0x140050f2f/0x140050f79`), so a slot survives a ship save/load and a design copy.

## Where `m_logic_i1` is read

All 29 body accesses live inside `creatureLogic` (`0x140033b90..0x140045128`).
State (`+0x3cc`) is **not** one of these slots; see the correction at the end.

| logic id | site(s) | meaning of i1 |
|---|---|---|
| **130** rocket | `0x1400349ae` | state 2, after the `+0x3d0` burn timer expires: `CMP i1,2 / JNZ exit`. Only `i1 == 2` runs the proximity scan over creatures and calls `Cluster_SpawnRocketBomblets` `0x14001c890` (airburst / cluster variant flag) |
| **132** 300 mm rocket | `0x140034e55` | identical `i1 == 2` test before a 10-argument cluster call (`R13D = 0xa`) |
| **500** plane part | `0x140039128` read, `0x14003939a` write | state 2 proceeds only if `i1 != 0`; `i2 == 0` is the second half of the gate, and a `HGE.Random_Float(0,1)` roll against `0x140354738` then sets `i2 = 1` (one-shot latch). The launch state writes `i1 = (int)scalar` from the BSS global `0x147fc735c` (`CVTTSS2SI` `0x140039392`), a level/scene value written by the level loader (`Screen_UpdateLevelSeria`, formerly `SomethingWithLevelSerias`; `Level_ResetGlobalState`) |
| **800** self-firing gun | `0x14003aea5`, `0x14003aeb2` | this is the block with the previously unidentified `FireGun` call (`0x14003ae82`, target `0x140032e60`). When `+0x3d0` hits 0 it sets `+0x860 = 1.0` and fires, then `CMP i1,6 / JL exit`: at `i1 >= 6` it does `i1 := 0` and **`m_logic_active := 0`** (the part switches itself off). i1 is a shot budget |
| **3000** | `0x14003b87c` | state 0 only: when the `+0x3d0` timer goes negative, `Body.layer (+0x1f0) := i1` and `m_logic := 0` (delayed layer assignment) |
| **3400-3700, >3700, 4300/5100/10110 chains** | `0x14003e838`, `0x1400405e6`, `0x140041247`, `0x14004131f/327`, `0x140041439`, `0x140042f85`, `0x140043059/0d2`, `0x14004351b`, `0x140043713/719`, `0x1400437b9`, `0x140043806/80c`, `0x140043986`, `0x140043a52/ac2`, `0x140044880`, `0x140044acf` (`DEC`), `0x140044bbf` | counters and state, including a comparison of two bodies' i1 (`0x140043713`) and a decrement (`0x140044acf`) |

**No `+0x3e4` access at all** in the blocks for logic 0 (inert part), 200 (hull stabiliser/engine), 400 (leg), 550 (debris), 210, 702, and the projectile ids 1/3/4, 100, 110, 120, 135, 137, 140, 150, 160, 190.
A part with logic 0, an engine or a leg therefore never has `i1` read by the game.

### Reachability

Nothing in 1.163 stores the value `2` into `+0x3e4`: the complete store list is the property applier plus `0x14003939a` (500), `0x14003aeb2` (800), `0x140041327`, `0x140041439`, `0x140043059`, `0x140044bbf`, and `Body::InitDefaultFields`.
So the `i1 == 2` cluster arms of 130/132 are **data-gated** and never run with vanilla data; treating them as "the vanilla airburst path" would be wrong.

## The other slots

* `m_logic_i2` (`+0x3e8`): six references — four in the 500 plane block (compares at `0x140038fa2`, `0x140038fec`, `0x140039135` and the `i2 = 1` latch write at `0x14003915d`), a compare at `0x14003bba4` in a state handler reached from the 3300 dispatch table (`0x14003b894`), and a state-3 test at `0x14004309e`.
* `m_logic_i3` (`+0x3ec`): one reference, `0x14003ecfd` (`CMP i3,0` then `CMOVNZ` picks `GlobalNode_` as a parent).
* `m_logic_i4` (`+0x3f0`): **no gameplay reference in 1.163**. The `0x3f0` "hit" at `0x14004434e` is the immediate `0x3f000000`, a substring artefact of the operand search.
* `f1..f4` are the slots the game really uses: `+0x3d0` is the countdown/timer in almost every case (88 references), `+0x3d4` the rocket burn timer and the logic-120 drag (this is the field `hf_tuning` patches), `+0x3d8` arming power (logic 120) and a plane angle copy (500), `+0x3dc` the missile terminal-phase turn-rate scale (`0.2` at `0x1400370d4`).

## Dispatch structure below/above 400 (for the id map)

Verified while tracing the readers; complements [creature-logic-id-map.md](creature-logic-id-map.md), whose "all other ids -> nothing" row is incomplete.

* `id > 400` -> `0x140038d27`: `4100` -> `0x14003ee66`; `>4100` -> `0x14003f093` (chain: `10110` `0x1400422de`, `5100` `0x140040a2a`, `4300` `0x14003fb11`, `4110` `0x14003f75c`, `4120` `0x14003f522`, `4170` `0x14003f32a`, `4180` inline at `0x14003f0e7`, whose state is a 7-entry table at `0x1400455a0`); `3300` -> `0x14003b894`; `>3300` -> `0x14003bab7` (`3700` -> `0x14003e7e7`, `3400..3600` byte table `0x1400453a0` + dword table `0x140045364`, `>3700` -> `0x14003e8c1`); `702` -> `0x14003ac1d`; `>702` -> `0x14003acc4` (`750` -> `0x14003aec5`, `800` -> `0x14003ae2b`, `820` inline, `1000` -> `0x14003b373`, `>1000` -> `0x14003b4e3` with `3000` -> `0x14003b84e`, `3100` -> `0x14003b79c`, `3200` inline).
* `500..701` uses byte table `0x140045264` (index `id-500`) into dword table `0x140045244`. Non-default entries: `500` -> `0x140038ea4` (plane), `550` -> `0x140038d8d` (debris), `600` -> `0x140039ffc`, `610` -> `0x14003a92f`, `620` -> `0x14003aa4b`, `700` -> `0x14003aaae`, `701` -> `0x14003ab6f`; every other id in the interval goes to the empty tail `0x14004501f`.
  `700` is reachable and important: all 11 vanilla sensor parts (`MDL_LRRADIO_01`, `MDL_RADAR_01/02`, `MDL_FCR_01/02/03`, `MDL_IRST_01`, `MDL_SPO_01/02`, `TEST_RADAR_02/04`) carry `m_logic=700`, and the block gates on `+0x818` (power) and `+0x80c` (enabled) before walking the `+0x8c0` vector. `600`, `610`, `620` and `701` are not set by any vanilla part and their blocks were not read.
  *(Corrected 2026-12-13: an earlier revision listed only 500/550 as non-default and missed the sensor block. The byte/dword table was re-read directly.)*

## Corrections to earlier notes

* `logic-120-delayed-airbrake-warhead.md` labels `+0x3cc` as `m_logic_i1`. **Wrong:** `+0x3cc` is the per-logic state counter, is not serialized and has no registered name; `m_logic_i1` is `+0x3e4`.
* `hf_walkers/docs/DESIGN.md` says `m_logic_i1` is "read by `Body_DeserializeHeaderProperty`". It is **written** by it; nothing in the leg logic reads it, which is what makes the editor leg tag safe.
* The `creatureLogic` call to `FireGun` at `0x14003ae82` ("logic id not identified" in `weapons-index.md`) belongs to **logic 800**.
* `creature-logic-id-map.md` rows 130/132 should be read with the `i1 == 2` gate from above.

## Method and traps

* Names: `search_strings m_logic` in both programs (identical 14-name set), then `get_bulk_xrefs` on each string address to find the serializer and applier sites.
* Field offsets: `get_assembly_context` on each string xref returns the `MOV` next to the `LEA` of the name.
* Readers: `search_instructions operand_pattern=0x3e4` (133 matches) filtered to operands ending in `0x3e4]`. **The operand search is a substring match**, so `0x3e4ccccd` (0.2f) and `0x3f000000`/`0x3e800000` produce false hits for `0x3e4`, `0x3f0` and `0x3e8`; always inspect the operand text.
* `0x1400349ae`, `0x140034e55`, `0x140039128`, `0x14003939a` report "No function found" from `get_function_by_address` even though they sit inside `creatureLogic`'s `0x140033b90..0x140045128` range; trust the range, not the per-address lookup.
* The scene scalar `0x147fc735c` lives in BSS and cannot be read from the static image (`read_memory` fails). Its value at runtime and its level-property name are open.

## Practical note

* Any `Body` record may carry `m_logic_i1..i4`, `f1..f4` and `s1`; on a part whose logic is 0, 200 or 400 they are dead, saved storage (this is what `hf_walkers` uses `m_logic_i1` for).
* On a part carrying logic 130/132/500/800/3000/34xx-41xx they change behaviour, so do not reuse those slots as free tags there.
* Runtime-only writes do not survive `Creature_ResetToDesign`, which rebuilds parts from their `parts.seria` prototypes; a tag that must survive a battle return has to live in the design prototype.

## Open

* What `0x147fc735c` is (level property name and typical value); it decides whether the logic-500 `i1 != 0` gate is normally open.
* Who ever increments `i1` for logic 800: no store was found, so the "6 shots then switch off" exit looks data-only.
* Whether the `i1 == 2` cluster arms of 130/132 are leftover code or used by a scripted/scenario part.
