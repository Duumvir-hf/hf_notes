# Fleet altitude controls radar range on the strategic map

Status: read in Ghidra against `Highfleet.exe.unpacked.exe` (1.163) on 2026-12-04, plus one in-game
measurement (see "Observed").
The practical result: **a fleet's map altitude is the dominant term in its radar range**, so editing
it (or forcing it to 0) changes how far contacts are detected in a way no radar stat can override.

## Fields

`Escadra` (the map fleet):

| Offset | Meaning |
|---|---|
| `+0x168` | **altitude**, metres (float) |
| `+0x368` | altitude target, metres (float) |
| `+0x370` | cruise altitude, metres (float, `9000.0` from `Escadra_InitBaseFields`) |
| `+0x188` | unknown float, tested against 0 in the takeoff branch |
| `+0x190` | set to `4.0` when the fleet is at altitude 0 and `+0x188 != 0` |
| `+0x461` | detach flag (cleared by the landing branch) |
| `+0x464` | cleared by the landing branch |

## Writers

`UpdateStrategicFleet` (`0x140111ff0`) is the map tick.

* **Arrival** `0x140112d3a`: `[RSI+0x368] = 0`, then `JMP 0x140112d98`.
* **Takeoff** `0x140112d8a`: `EAX = [RSI+0x370]`; `0x140112d90`: `MOV [RSI+0x368], EAX` — the target
  becomes 9000 m whenever the fleet is moving with fuel and is not already grounded-and-busy.
  The branch before it (`0x140112d5e..0x140112d88`) sets `[RSI+0x190] = 4.0` instead when the fleet
  already sits at altitude 0 and `+0x188 != 0`.
* **Altitude** `0x1401134a1`: `MOVSS [RSI+0x168], XMM6` — the frame's altitude, lerped toward the
  target elsewhere in the same function.
* **Landing / arrived** `0x14011338f`: zeroes `+0x168`, `+0x368`, `+0x464` and clears `+0x461`. This is
  the vanilla "altitude 0" state; there is no separate landed flag.
* `Escadra_MergeAdjacentFleet` and `Escadra_DetachShips` also write `+0x168`.

## Detection

`Fleet_DetectionStrength` (`0x1402378a0`):

```text
0x140237956  XMM2 = observer +0x168 / 1000       altitude metres -> km
0x140237969  XMM1 = target   +0x168 / 1000
0x14023797c  CALL 0x14021a990                    horizon(observer, target)
0x140237981  COMISS distance, horizon ; JA -> 0  out of horizon, no contact
```

The horizon is the usual `sqrt((h + 0.02 + R)^2 - R^2)` per side with `R = 6000` km, so:

| Observer altitude | Target altitude | Horizon |
|---|---|---|
| 9 000 m | 9 000 m | **~657 km** |
| 0 m | 9 000 m | **~329 km** |
| 0 m | 0 m | **~31 km** |

The radar stat `R` (`+0x4d0`) and the gate `min(R, R*S/2500)` only matter below the horizon, which is
why raising `m_mdl_radar` in `OL.seria` past ~700 km does nothing.

## Observed

In play (2026-12-04): a fleet at cruise showed ~700 km and a landed one ~350 km, matching the table.
A walker mod that keeps a fleet at altitude 0 therefore gets the landed range automatically, and
walker-vs-walker detection drops to ~31 km.

## Related

* `m_tele_dynamic_landing`, `m_tele_thrust_left_landing` and `m_tele_thrust_right_landing` exist as
  registered `Creature` properties but have no gameplay reader in 1.163 (only
  `Creature_RegisterProperties` references them), so they are ship-card telemetry only.
* `hf_notes/docs/findings/ships/sensors-and-crew.md` covers the per-sector sensor arrays.
