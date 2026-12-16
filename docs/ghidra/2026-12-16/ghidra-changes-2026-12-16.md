# Ghidra changes, 2026-12-16 (`Creature` bounding-box fields)

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`),
image base `0x140000000`. The program was saved after these edits.

These are the hull-size fields CCU shelling reads for the per-ship hit model
(`highfleet-allies/ccu/src/shelling/encounter.rs` uses `+0x1848/+0x184c` as the
full bounding-box width/height in metres, 1 world unit ≈ 1 m). The values were
checked in `Creature_CalculateStats` (`0x14007fcf0`) and
`Body_ComputeSubtreeExtent` (`0x140070cc0`).

## Struct field renames (`Creature`)

| offset | old field | new field | type | evidence |
|---|---|---|---|---|
| `+0x1840` (`6208`) | unnamed `Vec2` (decompiler `field202_0x1840`) | `m_bounds_center` | `Vec2` | `Creature_CalculateStats` stores the average of the accumulated part min/max x/y at `0x14007ff7b` (`MOVSD [RSI+0x1840],XMM0`). Midpoint of the parts' world box, not the mass-weighted centre. |
| `+0x1848` (`6216`) | `Vec2 m_tele_b` | `m_bounds_size` | `Vec2` | `0x14007ff8a` calls `Body_ComputeSubtreeExtent`, which returns `out.x = maxX - minX` and `out.y = maxY - minY`; `0x14007ff93` stores the returned `Vec2` at `+0x1848`. So `+0x1848` is the full width and `+0x184c` the full height. |
| `+0x1850` (`6224`) | `float m_tele_r` | `m_bounding_radius` | `float` | `0x14007ffa5` calls `Creature_CalculateBoundingRadius(this, &m_bounds_center)`; `0x14007ffaa` stores the result at `+0x1850` (`MOVSS [RSI+0x1850],XMM0`). |

The MCP `modify_struct_field` validator prefixed the float rename to
`flM_bounding_radius`; the exact `m_bounding_radius` name was applied with a
bounded `run_script_inline` transaction (`try/finally`) matching the existing
`m_*` naming in the struct. The two `Vec2` fields passed through the MCP tool
unchanged. `Creature` size and all neighbouring offsets are unchanged.

## Plate comments updated

Old field names are kept in the plates.

| address | function | change |
|---|---|---|
| `0x14007fcf0` | `Creature_CalculateStats` | Added a `BOUNDS FIELDS (renamed 2026-12-16)` paragraph naming `+0x1840 m_bounds_center` (was unnamed `field202_0x1840`), `+0x1848 m_bounds_size` (was `m_tele_b`) and `+0x1850 m_bounding_radius` (was `m_tele_r`), with the write sites and `Body_ComputeSubtreeExtent` / `Creature_CalculateBoundingRadius` sources. |
| `0x140070cc0` | `Body_ComputeSubtreeExtent` | Added `Callers`: `Creature_CalculateStats` stores the returned `Vec2` in `Creature +0x1848 m_bounds_size` (formerly `m_tele_b`). |

## Verification

- Live `Creature` layout after the edits: `6208 Vec2 m_bounds_center`,
  `6216 Vec2 m_bounds_size`, `6224 float m_bounding_radius`.
- `save_program` returned `Program saved successfully`; `currentProgram.isChanged()`
  was `false` afterwards and `currentProgram.getName()` was
  `Highfleet.exe.unpacked.exe`.
- `hf_notes/docs/structures.md` updated with the width/height fields and the
  local-only gap in highfleet-rs revision `05c6207` (`unknown_1848h`).
