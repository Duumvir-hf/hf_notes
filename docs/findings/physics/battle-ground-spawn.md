# Battle ground spawn: putting a ship on the terrain with its gear deployed (1.163)

Status: read in Ghidra 2026-12-05 [code], verified in play the same day [game] (`hf_walkers` 0.8.2: a
walker spawns standing on the ground, legs down, one rigid ship).
Related: [landing-legs.md](landing-legs.md), [ship-bodies-fixtures-and-breakup.md](ship-bodies-fixtures-and-breakup.md),
[strategy/fleet-altitude-and-detection.md](../strategy/fleet-altitude-and-detection.md).

## Where a battle spawn ends up

Every battle spawner creates the creature and then folds its gear:

```text
Creature_SpawnFromTemplate 0x1402672c0      (RCX template Property, RDX Vec2 *position)
  -> Roster_GetBounds(&roster, position)     centres the volume's bounds on the point (translates
                                             every roster entry's +0x128/+0x12c by the same delta)
  -> APP_MoveVolume(&roster, Level_m_world)  the bodies enter the level under GlobalNode_, and the
                                             template object is destroyed
  -> Creature::CalculateStats, and the caller's enable passes
then, per spawner:
  ShipLink_SnapAllBodies 0x1401bccb0         folds every leg, sets creature+0xb48 = 1   [fold path]
  or Creature_BroadcastCommand19A(creature,3)  animated deploy, 3.1-3.9 s                   [deploy path]
```

Callers of `ShipLink_SnapAllBodies` and their `call+5` return addresses:

| caller | return address | spawn path |
|---|---|---|
| `SCR_COMBAT_SpawnPlayerShip` | `0x1402c9f12` | the player's initial battle spawn |
| `BattleSpawner_SpawnShips` | `0x1402d21f5` | enemy ships, **fallback only** (no free span found) |
| `Battle_DeployFromReserve` | `0x1402d2bde` | reserve → battle |
| `Reserve_SpawnShipsOnGround` | `0x1402d305c` | landing/ground scene (`SCR_BOMBERS`) |
| `deployFromReserve` | `0x1402d6fc8` | a ship joining an ongoing battle |
| `Battle_SpawnQueuedShipForSlot` | `0x1402d725e` | queued slot |
| `Screen_UpdateLevelSeria` (formerly `SomethingWithLevelSerias`) | `0x1402b3e8d`, `0x1402be185`, `0x1402c0757`, `0x1402c23e7` | **not a battle**: level/ship set-up, leave alone |

`BattleSpawner_SpawnShips`' normal path does not fold at all: it picks a surface with
`Landscape_MinSurfaceHeightInRange` + `Bodies_FindFirstHitOnSegment`, spawns at `surface - 1.5 r`, and
sends command 410/3 (the animated deploy). So AI ships are already ground-placed; only their legs
unfold slowly.

## The fold itself

`ShipLink_SnapAllBodies(creature, heavy) -> void` (`0x1401bccb0`): `Node_GetRootPart` gives the Frame,
then for every active type-1 joint whose A side is a Frame child it calls
`ShipLink_SnapBodyToAnchor(joint, weight)`, and finally writes the gear aggregate:

```text
1401bcded  41 c7 86 48 0b 00 00 01 00 00 00   MOV dword [R14+0xb48], 1     (R14 = creature)
1401bcdf8                                     epilogue
```

Frame layout at that store: entry `RSP` = S, `PUSH R14` (-8) and `SUB RSP,0x30` → `RSP = S - 0x38`,
so the caller's return address is `[RSP+0x38]`; `RSP` is 0 mod 16 there (no `SUB RSP,8` needed).

`ShipLink_SnapBodyToAnchor(Joint *link, float weight)` (`0x1401bcab0`) is the pose code, and it only
acts on a B-side body with `logic == 400`:

```text
limit = m_cw (+0x110) ? m_angle_max (+0x100) : m_angle_min (+0xfc)
Body_SetAngle 0x140051850 (bodyB, frame_angle (or nodeA angle, +0x138) + limit + m_angle_reference (+0xf8))
bodyB->logicState (+0x3cc) = 1
move bodyB so the two pins coincide: shiftA/shiftB (+0xe4..+0xf0) each transformed by the node's
  vtable slot +0xe8 (`Body::get_world_pos`), then setXposYpos 0x1400520b0
strut (type 0, linkA = nodeA, linkB = bodyB): Joint_UpdateLength + b2 frequency (+0x80) = 10.0
recurse into type-1 joints whose A side is bodyB
```

## Forcing the deployed pose instantly

The deployed pose is the **same call with the opposite limit**: the deploy state machine's target is
`m_cw ? min : max`. So:

1. flip `m_cw` (`+0x110`) on every leg revolute joint (all of them first: the snap recurses),
2. call `ShipLink_SnapBodyToAnchor(joint, 1.0)` for each leg part's revolute joint,
3. flip `m_cw` back,
4. write what the state machine writes on arrival: `logicState = 3` per leg part, and the strut's b2
   `m_frequencyHz` (`b2joint +0x80`) = `clamp(creature + 0x15b8 / (Stats.m_mdl_leg_force + 0x104 *
   1000), 3.0, 10.0)`,
5. set the creature aggregate `+0xb48 = 3`.

A leg part is `logic (+0x3c4) == 400`; its revolute joint is the `type == 1` joint in the part's own
joint list (`Body + 0x230`, `DLL<Joint>`: `next` at `+0`, joint at `+0x10`) whose `linkB` node
(`+0x88`) is that part and whose `state` (`+0x48`) is non-zero. The strut is the `type == 0` joint
with the same B side.

`FUN_14022bc90` is **not** the deploy routine: it is `Ship_RecomputeMountedPose(Joint *, float)` and
only re-derives a mounted child's angle from its parent (`angle = parent + angleOffset * m_angle_reference`).
The old note that it "sets state 3 for the landing scene" is wrong.

Reusing `ShipLink_SnapBodyToAnchor` (rather than writing angles by hand) matters: it also moves the
body so the joint pins coincide, so the b2 solver has nothing to fix on the first step.

## Putting the ship on the terrain

`Landscape_GroundHeightAt 0x1402ee0c0(out Vec2, at Vec2, int *segment)` samples the level's sorted
breakpoint table; only `at.x` is read, and `segment` may be null (pass 0 to start from the first
segment). `y` grows **downwards** in the world, so "above the ground" is a smaller `y`: the vanilla
ground spawner uses `y = terrain_y - rand(200..800)`, the enemy spawner `y = surface - 1.5 r`.

**Position fields are local to the master.** `Body + 0x128/+0x12c` is **not** a world position unless
the master chain is the identity: `world = R_master * p + pos_master`, recursively, and mounted parts
(no b2 body, fixture on the Frame) carry a *local* offset (in practice `0.0`, the mesh centre at
`+0x210/+0x214` provides the real offset). The game's own world point is vtable slot `+0xe8`
(`Body::get_world_pos(part, &Vec2)`), which `Creature_ComputePartBounds 0x140070f20` uses on the part
centre.

To move a whole spawned ship:

* measure the lowest point as `max(world_y + oriented_height / 2)` over the parts, with
  `Frame_GetOrientedSize 0x140045700` for the size pair at `Body + 0x218` (it swaps width/height when
  the body is within 0.1 rad of +-90 degrees),
* move **only parts that own a b2 body** (`+0x178 != 0`: the Frame and the free bodies - legs, guns,
  engines) with `safeSetBodyPosition 0x1400521f0(body, x, y)`, which writes the fields and calls
  `b2Body_SetTransform(0.05 * position)`,
* move the creature's hull centre `+0x1844` by the same delta.

A measured example (`hf_walkers` 0.8.2, probe line, one walker, `delta = 2182.9`):

```text
                       field y      b2 y      world y     +delta
frame                 -1882.1    -1887.6    -1885.7     300.8 / 295.3 / 297.2
leg part              -1874.9    -1875.1    -1875.0     308.0 / 307.8 / 307.9
free body (gun)       -1869.1    -1869.4    -1869.2     313.8 / 313.5 / 313.7
mounted hull block       0.0        -      -1882.1       0.0 /  -   / 300.8
```

The mounted part's field stays `0.0` and its world follows the Frame exactly; 7 of the ship's parts
own bodies (1 Frame + 4 legs + 2 guns). Terrain at that x was `330.3`, the placed lowest point
`320.3` = terrain - 10.

**Traps**

* Adding the delta to a mounted part's `+0x128` displaces it twice (its own field *and* its master's
  body): the hull blocks end up far below the legs and the battle camera chases the average of the
  displaced parts. `hf_walkers` 0.8.1 did this.
* `Creature_SpawnFromTemplate` sets the creature's **own** `+0x128/+0x12c` to `0, 0`; it is a
  container, not the hull. `Node_GetRootPart 0x140048fc0` gives the Frame.
* After the fold the parts are already attached (local fields), so a `Roster_GetBounds`-style
  "translate every roster entry" (which the spawner uses on a *detached* volume) is wrong here.
* `handleLandingGUI? 0x1402a07f0` tests `[creature+0xb48] & ~2`: gear states 0 and 2 draw a blinking
  prompt, state 3 is silent. `AiShip_RunDriver` only compares the state with `1`; nothing else in the
  build gates gameplay on it.
* A shipped function pointer with one hex digit too few (`0x1_4048_fc0` = `0x14048fc0`, not
  `0x140048fc0`) still looks like a plausible image address and faults *inside* the wrong function;
  pin every game address in a unit test.
