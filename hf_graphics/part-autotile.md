# Ship-part dynamic sprites (autotile), 1.163

Written 2026-12-13 from the live `Highfleet.exe.unpacked.exe` Ghidra program.
This is the mechanism behind the "hull truss changes with its neighbours" look of
`MDL_FERMA2X2_01` and `MDL_FERMA4X4_01`, and the different, rectangle-based look of
`MDL_FUEL_02`.

## The short answer

It is **not** hard-coded to those part names. The game does this to **every part** with:

1. a non-zero `m_tile_group` (`Body+0x9bc`), and
2. at least one sprite with `tile != 0` (`Sprite+0x70`) whose animation name is
   `<base>_<suffix>`.

`Ship_RefreshPartAutotiles` walks the ship's part list, samples neighbours with the same
`tileGroup`, and `Sprite_ApplyAutotileFrame` rewrites the sprite name to `<base>_<new suffix>`.
The only hard-coded part name in this path is `MDL_FUEL_02`, which chooses the rectangle pass instead
of the per-part pass.

## Call chain

`Ship_RebuildAfterPartEdit` `0x14023a2e0` (called after a part edit and from
`Creature_FinalizeNewCreature` `0x1401b5e60`):

1. `Ship_UpdatePartElevation` `0x140256a90`
2. `CALL Ship_RefreshPartAutotiles` `0x14023a325` -> `0x14025f270` (5 bytes `E8 46 4F 02 00`,
   resume `0x14023a32a`)
3. `Ship_RestoreBackdropsAndThrust` `0x14026abc0`

## `Ship_RefreshPartAutotiles` `0x14025f270`

- Requires the body at `param_1` to be a ship: `(byte[+0x28] & 0x1f) == 0x1f` and
  `qword[+0x108] != 0`.
- Walks the child list at `Body+0x100`: `sentinel = *(Body+0x100)`, `cell = *sentinel`,
  data at `cell+0x10`, next at `cell+0`, stop at sentinel.
- `group = body[+0x9bc]`; skip when zero.
- `oid = body+0x190` (SSO string: data `+0x190`, length `+0x1a0`, capacity `+0x1a8`).
- `oid == "MDL_FUEL_02"` -> append body to a vector, later
  `Grid2D_EmitAutotileRectangles` `0x140234a50`.
- Otherwise:
  - `floor = (int)body[+0x9b8]`.
  - `Body_CollectNeighbourParts(body, group, dx, dy)` `0x140053df0` at `(-1,0)`, `(0,-1)`,
    `(1,0)`, `(0,1)`, `(-2,0)`, `(0,-2)`, `(2,0)`, `(0,2)`, `(-3,0)`, `(0,-3)`, `(3,0)`,
    `(0,3)`; returns a float (the decompiler says `void`, but `XMM0` is used), compared with
    `floor + 0.5`.
  - Four diagonals `(-1,-1)`, `(-1,1)`, `(1,-1)`, `(1,1)` compared for **equality** with the part's
    floor (they feed the corner flags).
  - `Sprite_ApplyAutotileFrame(body, 12 flags)`.

`Body_CollectNeighbourParts` only follows **enabled slots** (`slot+0xb8 & 4`) and only considers
bodies with the **same `tileGroup`** (`body+0x9bc`), recursing through `slot+0x58` in the requested
direction. It is a graph walk, not an AABB overlap test. The `tileGroup` is a free integer key: any
non-zero value forms a group, there is no table of valid group ids.

## `Sprite_ApplyAutotileFrame` `0x140252dc0`

Maps the 12 booleans to a suffix:

- `00` isolated;
- `01` .. `09` for the cardinal/corner combinations;
- `011`, `031`, `051`, `061`, `071`, `081`, `091` for the variants that need the extra digit.

Then, for each sprite in `Body+0x8c0 .. +0x8c8`:

- only if `sprite+0x70` (`tile`) is non-zero;
- copy `sprite+0x90` (`animationName`, `EscadraName`);
- find the **first** `'_'`, delete everything from there to the end;
- append `'_'` + the suffix;
- `Sprite_SetAnimationName`, `Sprite_Load`.

So `hull2x2_01` -> `hull2x2_00` etc., and the base name is everything before the first
underscore. A part needs art siblings for the suffixes it will be asked for.

`Sprite` layout used here: base `0x00` (72 bytes), `type 0x50`, `position 0x58`, `angle 0x60`,
`z 0x64`, `scale 0x68`, `tile 0x70`, `adjust 0x71`, `animation 0x78`, `animationName 0x90`,
`stage 0x114`, `opacity 0x128`, `ambient 0x12c`.

## `Grid2D_EmitAutotileRectangles` `0x140234a50` (the fuel path)

Takes a three-pointer `std::vector<Body*>` header (`begin`, `end`, `capacity`):

1. Insert every body into an RB tree keyed on the pointer.
2. For each body, `Body_FindSideNeighbourAtStep(body, body[+0x9bc], dx, dy)`
   (`0x140054040`) finds the four side neighbours in the same tile group; missing neighbours
   become the tree sentinel.
3. Derive a depth per cell (`+0x54`), merge adjacent equal-depth cells
   (`Grid2D_MergeAdjacentCells`), emit one `Sprite_ApplyAutotileFrame` per merged rectangle with
   edge flags.
4. Free the input vector buffer with the game's `free` and zero the header.

The function takes ownership of `begin`; an external caller must allocate it with the game's
allocator (`New` `0x140334094`, which is `operator new` -> `malloc`) or the `free` is invalid.
This is why `MDL_FUEL_02` looks like one connected tank instead of per-cell pieces.

## Where `m_tile_group` comes from

`bodySecondaryInit` `0x140025240` parses `m_tile_group` -> `Body+0x9bc` and
`m_tile_script` -> `Body+0x9c0` from `parts.seria`.
`m_tile_script` has no gameplay reader in 1.163 (only the serializer `SerializeHeader` and the
Shipworks property editor `Shipworks_CommitPropertyEdit` touch it), so setting only `m_tile_group`
is enough.

Vanilla parts that already have this path:

| OID | group | tile sprite |
|---|---|---|
| `MDL_COMBRIDGE_01` | 1 | `block2x2_00` |
| `MDL_FERMA2X2_01` | 1 | `hull2x2_01` |
| `MDL_FERMA2X2_WALKER` | 1 | `hull2x2_01` |
| `MDL_FERMA4X4_01` | 1 | `block4x4_01` |
| `MDL_FUEL_02` | 3 | `fuel4x4_00` (rectangle pass) |
| `MDL_MISSILE_DRUM_01` | 1 | none |
| `MDL_WHEEL_01` | 1 | none |

Tile families in `Media/Tex/Ships1.res`: `hull2x2_*` and `block2x2_*` (70x70), `block4x4_*`
(140x140), `fuel4x4_*` (180x180). The 2x1/1x1 trusses and hardpoints do **not** use this path:
1x1 uses `Part_ApplySideBackdrops` `0x140269fe0` (`ferma1x1_0N_back/front`, `hard1x1_0N_back/front`),
and `MDL_FERMA2X1_01` has no tile group.

## How a mod can inherit it

`hf_autotile` (workspace `AI funnies\hf_autotile`) does this at the call site `0x14023a325`:

- wrap the `CALL Ship_RefreshPartAutotiles`;
- before the original call, for configured OIDs, write `Body+0x9bc` and, if there is no tile sprite,
  add one with `Body_AddSprite` `0x14001be50` (`stage=3`, `speed=-1.0`, `flag=false`, index `-1`),
  set `Sprite+0x70 = 1` and the scale (`Sprite+0x68/+0x6c`);
- call the original;
- for `fuel`-mode bodies, build a `begin/end/capacity` buffer with `New` and call
  `Grid2D_EmitAutotileRectangles`.

`Body_AddSprite(Body*, int stage, char* name, float speed, bool flag, int insertIndex)` allocates
the `Sprite`, sets its animation name and stage and loads the media; no manual `Sprite` construction
is needed.

## Traps

- `Body_CollectNeighbourParts` / `Body_FindSideNeighbourAtStep` match `tileGroup`, not OID. All
  configured parts you want to connect must share a group; use a fresh group number to keep them
  away from vanilla hull (group 1) or fuel (group 3).
- `Sprite_ApplyAutotileFrame` cuts at the **first** underscore. A name without an underscore, or an
  art family without the required suffixes, produces a blank tile.
- `Grid2D_EmitAutotileRectangles` frees the vector buffer with the game's `free`; a Rust `Vec`
  allocation is not safe there.
- `m_tile_group` is serialized with the ship/design. A part changed in memory keeps the group after
  the mod is removed, and the vanilla `Ship_RefreshPartAutotiles` will still retile its saved tile
  sprite.
- The call site is unowned in `docs/hooks.md` as of 2026-12-13.
