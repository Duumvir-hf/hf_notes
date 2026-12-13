# Ghidra changes, 2026-12-03 (supplies-room depth)

Program: `Highfleet.exe.unpacked.exe` v1.163 (project `HighfleetServer`),
image base `0x140000000`. This pass records the supplies-room depth findings
in [supplies-room-hover-tooltip.md](../../findings/engine/supplies-room-hover-tooltip.md#depth-and-the-rooms-art-layers).
No code bytes were changed; only names, comments and one bookmark. Each address below was
read in the live listing before it was written.

## Rename

| address | old name | new name | evidence |
|---|---|---|---|
| `0x1402dfc60` | `createSprite?` | `Sprite_InitDefaultFields` | Initialises an existing node and allocates nothing: writes the class name `Sprite`, clears `+0x58..+0x60`, sets `+0x64` to `1.0` (`0x1402dfca3`), `+0x68` (`0x1402dfcaa`) and `+0x6c` (`0x1402dfcb1`) to `1.0`, copies the default animation and texture names to `+0x90` / `+0xb0`, then calls `Array_DestroyObjectVector`. The name follows `Body_InitDefaultFields`, `Dialog_InitDefaultFields` and `NPC_InitDefaultFields`. |
| `0x1401cbb30` | `buyAmmoChangeBG?` | `Gui_BuildAmmoPurchasePanel` | Creates the `AMMO_BUY_PNL` GUI under the parent at the supplied position times `0.142857`, sets the `ammo_register` background at sprite scale `0.8`, writes `z` (`+0x90c`) = `0.8` at `0x1401cbd69` and clears `dragable` (`+0xa39`, `0x1401cbd74`), `gui` and `scalable`. It then adds one `AMMO_BUY_ENTRY` with three text children per profile item. Nothing changes a background. |

The old names are preserved in the plate comments.

`Gui_BuildAmmoBuyPanel` was not used. It has the same token set as
`Gui_BuildBuyAmmoPanel` (`0x1401cc2a0`, which builds the `SUPPLIES_AMMO`
panel), and the two names would be easy to confuse.

## Plate comments

| address | function | change |
|---|---|---|
| `0x14004ec80` | `Body_ProjectPointToScreen` | Depth note appended. The function was renamed from `SetShipZoom???` in an earlier pass, and that plate already said "formerly SetShipZoom???". The accumulated scale is the product of `Body.z` (`+0x90c`, `MULSS` at `0x14004ec95`) over the body and its `Body` ancestors. The point is divided by it at `0x14004ed4b` / `0x14004ed4f`, before the pivot `0x14801fd10` / `0x14801fd14` is added at `0x14004eda7`. A four-line check-in note follows it: the in-game result at hf_ccu v0.2.67 and the rule to keep the old name in the plate when renaming. |
| `0x14004dd50` | `Body_UpdateRenderTransform` | Rewritten; the old name `rep_14004b960_..::cosf` is kept. The render position `+0x95c` is the position chain summed through master vtable `+0xe8` (`0x140055af0`, rotation only), then projected by `Body_ProjectPointToScreen(this, &+0x95c, true, 1.0, true)`. `+0x980` / `+0x984` = `scale / z_eff`. `+0x988` = `ZOOM_LEVEL * 0.142857` when `scalable`, else `1.0`. |
| `0x1402e02c0` | `Sprite_PrepareRenderQuad` | Note appended: sprite `+0x64` is an offset divisor, not a depth. This function is its only reader, and `1.0` skips the division. |
| `0x1402dfc60` | `Sprite_InitDefaultFields` | Now names `+0x64` as the offset divisor and `+0x68` / `+0x6c` as the scale pair. |
| `0x1401cbb30` | `Gui_BuildAmmoPurchasePanel` | Now records the position rule, the `0.8` depth and the cleared flags. |

## EOL comments

| address | note |
|---|---|
| `0x14002e0a4` | `Body_PickAtPoint`: `DIVSS XMM0,[RBX+0x90c]` divides the pick factor by the body's own `Body.z`. It is reached only when `gui` (`+0x91c`) and `scalable` (`+0x91d`) are both `0` (tests at `0x14002e078` / `0x14002e081`). |
| `0x1402e04b8` | `Sprite_PrepareRenderQuad`: loads sprite `+0x64`. The division around the panel centre is at `0x1402e04ee` / `0x1402e050c` and is skipped when the value is `1.0`. |
| `0x1401cc47c` | `Gui_BuildBuyAmmoPanel`: `Body.z` (`+0x90c`) = panel scale, the same value stored as sprite scale at `0x1401cc3cf` / `0x1401cc3d4`. Sprite `+0x64` is never written here. |

## Bookmark

| address | category | comment |
|---|---|---|
| `0x14004ec80` | `depth = Body.z (verified v0.2.67)` | Depth is `Body.z` (`+0x90c`), not sprite `+0x64`. In game at hf_ccu v0.2.67 the HGBB crate icon at `Body.z = 1.8` stays on the painted crate while the room pans. Points to the findings page. |

## Not changed

- `0x14004ec80` was not renamed again. `Body_ProjectPointToScreen` is accurate and already carries the old name.
- `Body_PickAtPoint` (`0x14002de30`) and `Gui_BuildBuyAmmoPanel` (`0x1401cc2a0`) kept their names and plates. Only the EOL comments were added.

## Caveats

- Two constants are still unread: `0x140354698`, assumed to be `1 / 7`, and `0x1403527a4`, assumed to be `0.5`. Whether `+0x218` / `+0x21c` are full or half extents depends on the second one.
- The caller that passes the position to `Gui_BuildAmmoPurchasePanel` was not read.
- The in-game result (CCU v0.2.67: the crate icon sits on the 1.8 layer and hovers and clicks) was reported by the mod session. This pass did not run the game.
