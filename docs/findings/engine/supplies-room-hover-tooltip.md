# Supplies-room hover chain, HGBB tooltip and depth (1.163)

[All findings](../README.md) · [Engine index](README.md) · [GUI shell initializer frame](gui-shell-initializer-frame.md) · [Native GUI cookbook](../../../hf_graphics/native-gui.md) · [Images and sprites](../../../hf_graphics/images-and-sprites.md)

Why a custom supplies-room item can be visible and clickable yet never hover, how the HGBB shop offer was rebuilt so the native hover pass shows its tooltip, and which field places an element on one of the room's painted layers. Steam 1.163, image base `0x140000000`.

Status: hover addresses re-checked read-only in Ghidra 1.163 on 2026-12-02; a later static review corrected the tooltip construction and text-rendering claims. The depth paths were read on 2026-12-03. **The depth result is confirmed in game at CCU v0.2.67: the crate icon sits on the 1.8 layer, stays there while the room pans, and hovers and clicks.** The hit-box edges and the tooltip text scale were not measured. The v0.2.55 CCU source and media were read locally; the v0.2.67 values are the ones confirmed in game. Tags: legend in [`../../README.md`](../../README.md).

> **Correction, 2026-12-03 (depth).** Earlier text called sprite `+0x64` the panel's "z / parallax" and left the sprite-draw `z` question open. Depth is `Body.z` (`+0x90c`). Sprite `+0x64` is a separate offset divisor that moves one sprite quad and that the native ammo panels never write. See [Depth and the room's art layers](#depth-and-the-rooms-art-layers).

> **Corrections in the 2026-12-02 revision.** Earlier text said `ISerializable::Serialize` cloned a native `SUPPLIES_AMMO_ICON` child. That is wrong: `Serialize` is the save-stream writer and returns immediately when the serializable gate at `+0x40` is clear. The native tooltip is a plain GUI built by the shell initializer at `0x1401cc56c`; v0.2.55 builds a manual `140 x 85` quad instead. The affected sections below carry inline **Correction** notes.

## The native hover chain

| Stage | Address | What it does |
|---|---|---|
| Mouse move | `Input_HandleMouseMove` `0x140187260`, call site `0x140187377` | feeds the current cursor into the hover refresh |
| Hover refresh | `Scene_UpdateHoveredNode` `0x14018d8c0` | converts the cursor position, runs the pick query and updates the global hover links |
| Spatial pick | `Scene_PickNodeAtScreenPoint` `0x14021b240` | walks the pick cells at `0x143a531c0` / `0x143faa4c0`, calls the candidate's pick virtual |
| Cell rebuild | `GuiMapMap_RegisterHudMarkers` `0x14015de50` | rebuilds the cells and registers only elements with `focusable` (`+0xa38`) != 0 |
| Body test | `Body_PickAtPoint` `0x14002de30` | state `+0x48` through vtable `+0x78`; skips the held node `+0x9e1`; requires `helpIndex` `+0xa34` when asked and a positive radius `+0x20c`; tests the rect at `+0x218`/`+0x21c` |

`Body_PickAtPoint` converts the cursor into room space only when the body is **not** a GUI element and **not** scalable:

```text
point *= ZOOM_LEVEL * (1 / 7) / z(+0x90c)    when gui (+0x91c) == 0 and scalable (+0x91d) == 0
```

That conversion is the reason a room item with `gui = 1` can be visible but unhoverable: its screen-pixel cursor is compared against room-space extents.

The division by `z` is the instruction at `0x14002e0a4`. It is what makes an element pickable at depth; see [Depth and the room's art layers](#depth-and-the-rooms-art-layers). The `1 / 7` factor is the constant at `0x140354698`, assumed to be `1 / 7` and not read from the image. `ZOOM_LEVEL` is 7 in the supplies room.

### Enter and leave

* **Enter:** `Gui_OnHoverEnter` `0x14012da30` calls `mainMap` `0x140140630`. The branch at `0x1401432a0` compares the hovered identifier with `"SUPPLIES_AMMO"` (string at `0x1403641a8`). On a match it walks the element's child DLL at `element+0x100` (each child at `node+0x10`) and writes `1.0f` to every child's opacity `+0x8f8`.
* **Leave:** `Gui_DrawMiscLabelsIntelBadges` `0x14012dad0` (slot `+0x128`) calls `miscLabelsIntelBadges` `0x1401436c0`. The branch at `0x140145f69` repeats the same `SUPPLIES_AMMO` test and child walk, writing `0.0f` to the same `+0x8f8` fields.

The native ammo shelf uses that pair to keep its `SUPPLIES_AMMO_ICON` child invisible until the shelf item is hovered. The tooltip is a child, not a separate world pick.

## Why a manually built room item never hovered

The CCU `add_shop_element` path initially set `Body.gui = 1` on the offer. `Body_PickAtPoint` then compared screen pixels with the element's room-space extents, so the pick never matched. The tooltip child also started at opacity `1.0`, so the hover-enter write of `1.0f` was a no-op and there was no visible change.

The fix is two field values:

* clear `Body.gui = 0` on the room parent, so `Body_PickAtPoint` converts the cursor into room space;
* start the tooltip child at `opacity = 0.0`, so hover-enter can raise it and leave can lower it.

`focusable` must also be non-zero for the item to enter the pick cells at all. The native registration at `0x14015de50` checks `+0xa38` before adding an element.

## `Body_AddSprite`, `Gui_DrawScaledShape` and pick geometry

`Body_AddSprite` `0x14001be50` does **not** size or position anything. It creates a `0x1a8` sprite, sets its name, and appends it to the body's sprite vector at `+0x8c0`. The pick and draw geometry must be built separately.

The mesh path is:

```text
Body_AddSprite 0x14001be50          creates and appends the sprite
Gui_DrawScaledShape 0x140052070         width/height -> handleBodyMesh_
handleBodyMesh_ 0x14001c300         builds the polygon mesh and calls vtable +0x1f8
Body_ComputeMeshBounds 0x140054720  writes the bounds used by draw and pick
```

`Body_ComputeMeshBounds` sets:

* `+0x218` / `+0x21c` - width / height (full or half extents is **unverified**; see [Readings to treat with care](#readings-to-treat-with-care));
* `+0x210` / `+0x214` - centre;
* `+0x20c` - half-diagonal radius.

Without that step the radius at `+0x20c` stays zero and `Body_PickAtPoint` rejects the body [code]. The sprite also draws at the origin. That half is an in-game observation whose mechanism is not traced: `Sprite_PrepareRenderQuad` does not read `+0x20c` to `+0x21c`.

Sprite fields involved:

| Field | Meaning |
|---|---|
| `+0x58` / `+0x5c` | sprite position |
| `+0x68` / `+0x6c` | sprite scale |
| `+0x64` | sprite-only offset divisor, default 1.0; **not** the depth (see [Depth and the room's art layers](#depth-and-the-rooms-art-layers)) |
| `+0x188` / `+0x18c` | animation's natural pixel size |

The pick rect identity for a non-GUI, non-scalable room body is:

```text
mesh_units * 7 * z = pixels
```

It describes the pick rect only. The v0.2.67 icon follows it: rect `53 / (7 * 1.8)` by `54 / (7 * 1.8)` at depth 1.8, and it hovers and clicks in game. If the art looks the wrong size but picks correctly, check the sprite scale before changing the mesh. At depth `z` the sprite needs its scale multiplied by `z` to keep its size.

### Native shelf icon geometry

The native ammo parent sets the sprite scale and `Body.z` (`+0x90c`) both to the panel scale: **1.8 for shells**, **1.4 for rockets**. It sets the sprite rect to animation pixels / 7, and the position to screen pixels / 7 * scale + anchor.

The native panel keeps the default `scalable = 1`, so `Body_PickAtPoint` does **not** divide its pick point by `z`. Its rect stays at animation pixels / 7. The draw path does apply the depth, which is why the sprite scale is raised to the same value; see [Sprite size at depth](#sprite-size-at-depth).

## Depth and the room's art layers

The supplies room is one view that pans across several painted layers. An interactive element stays on its painted art only if its depth equals that layer's value. The depth field is `Body.z` (`+0x90c`, listed as `m_z` in [`structures.md`](../../structures.md)). Sprite `+0x64` looks like the same thing and is not.

### Two fields

| Field | Default | Readers | What it moves |
|---|---|---|---|
| `Body.z` `+0x90c` | `1.0`, written by `Body_InitDefaultFields` `0x140049570` at `0x1400495ca` | the room transform (`Body_ProjectPointToScreen` `0x14004ec80`, called by `Body_UpdateRenderTransform` `0x14004dd50`) and `Body_PickAtPoint` `0x14002de30` | the whole body: its position, its sprite and, when the pick gate below is open, its pick box |
| Sprite `+0x64` | `1.0`, written by `Sprite_InitDefaultFields` `0x1402dfc60` at `0x1402dfca3` | only `Sprite_PrepareRenderQuad` `0x1402e02c0` | one sprite quad |

`Sprite_PrepareRenderQuad` is the only reader of sprite `+0x64` in defined code. Between `0x1402e04b8` and `0x1402e0511` it divides the sprite's base offset by `+0x64` around the pivot `0x14801fd10` / `0x14801fd14`, and it skips the division when the value is `1.0`. The body's render position, pick box, mesh, text and children do not read it.

### The room transform

`Body_UpdateRenderTransform` `0x14004dd50` builds the render position at `+0x95c`. It sums the position chain through `0x140055af0` (rotation only, no scaling) and hands the result to `Body_ProjectPointToScreen` `0x14004ec80` (Ghidra name `SetShipZoom???` until 2026-12-03), which applies the camera and the depth:

```text
screen = (p - TARGET) * ZOOM / product(Body.z over the parent chain) + pivot
```

* `TARGET` is the camera target `TARGET_SCREEN_X` / `TARGET_SCREEN_Y` at `0x148075ce8` / `0x148075cec`.
* `ZOOM` is `ZOOM_LEVEL` at `0x1403c11c4`. `UpdateZoom` `0x14026af80` forces it to 7 in the supplies room, so one room unit is 7 screen pixels at depth 1.
* The depth divisor is the product of `Body.z` along the parent chain, so an element also inherits its parent's depth. `MULSS XMM3,[RCX+0x90c]` at `0x14004ec95` accumulates it.
* The camera, zoom and depth steps run only when the topmost `Body` of the chain is not a GUI element: `gui` (`+0x91c`) is tested at `0x14004ecb3`. A GUI root gets only the shake offset and the pivot.
* The pivot is `0x14801fd10` / `0x14801fd14`. `DrawBattleShipPanel` writes `(175, 150)` there for the ship panel. Its value in the supplies room is **unverified**.

`City_EnterSuppliesScreen` `0x140268de0` sets the camera on entry. It zeroes the target at `0x140268fa3`, calls `supplyRoom` at `0x14026903f`, then writes `TARGET_SCREEN_X = -75` at `0x14026904c` and `TARGET_SCREEN_Y = 0` at `0x140269054`. In the supplies room `UpdateZoom` keeps `TARGET_SCREEN_Y` at 0 and steps `TARGET_SCREEN_X` by 30 when a hovered element is dragged past the screen edge [code]. That is the camera side of the room pan; what the player drags to trigger it was not traced.

The order of the steps is read from the instructions: the division at `0x14004ed4b` / `0x14004ed4f` runs before the pivot is added at `0x14004eda7`. An earlier plate on the function listed the pivot first. That plate has been replaced.

### Art layers

The room art is five sprites on the `SUPPLIES_ROOM_BACK` GUI, created at the start of `supplyRoom` `0x1401f99f0`. Their sprite `+0x64` values are the layer depths:

| Sprite | Sprite `+0x64` | Sprite position |
|---|---|---|
| `supplies_back2` | 2.6 | `(-1000, 0)` |
| `supplies_back2` | 2.2 | `(-100, 0)` |
| `supplies_back` | 1.8 | `(-50, -50)` |
| `supplies_mid` | 1.4 | `(600, 0)` |
| `supplies_front` | 1.0 | `(0, 0)` |

Painted layers can keep their depth in sprite `+0x64` because nothing picks them. The painted ammo crate that holds the HGBB icon is in the **1.8** layer, `supplies_back` [game].

The native ammo panels put the same numbers in `Body.z`. `Gui_BuildBuyAmmoPanel` `0x1401cc2a0` writes:

| Address | Write |
|---|---|
| `0x1401cc3cf` / `0x1401cc3d4` | sprite scale `+0x68` / `+0x6c` = panel scale |
| `0x1401cc46a` | `gui` (`+0x91c`) = 0 |
| `0x1401cc473` | `dragable` = 0 |
| `0x1401cc47c` | `Body.z` (`+0x90c`) = panel scale |

It never writes sprite `+0x64`. The panel scale is 1.8 for shells and 1.4 for rockets, so `Body.z`, not sprite `+0x64`, is what puts a native panel on an art layer. A mod log that reads "native parallax = 1.0" has read sprite `+0x64`, the untouched default on every native panel.

### Picking at depth

`Body_PickAtPoint` divides the pick point by the body's own `z` at `0x14002e0a4`. The division runs only when `gui` (`+0x91c`) is `0` **and** `scalable` (`+0x91d`) is `0`:

```text
point *= ZOOM_LEVEL * (1 / 7) / z(+0x90c)     when gui == 0 and scalable == 0
```

Before that step the point is moved into the body's frame along the world position chain (`0x14004a100`, vtable `+0xf8`, called at `0x14002dfcd`) and the centre `+0x210` / `+0x214` is subtracted at `0x14002dfe4` / `0x14002dfec`.

* A native ammo panel keeps the default `scalable = 1`. It skips the division, so its pick rect is animation pixels / 7 at any depth.
* The mod's elements set `scalable = 0` and `gui = 0`. They take the division, so their pick rect must be `pixels / (7 * z)` for a hit box of `pixels`.

For such an element the pick rect identity is:

```text
mesh_units * 7 * z = pixels
```

It describes the pick rect only. The `1 / 7` factor is the constant at `0x140354698`. It is assumed to be `1 / 7` because it is paired with `ZOOM_LEVEL`, and it was not read from the image.

### Sprite size at depth

The draw path divides the body scale by the effective depth. `Body_UpdateRenderTransform` writes `+0x980 = Body.scale / z_eff` (`0x14004df11` to `0x14004df29`), and `Sprite_PrepareRenderQuad` scales the quad by `+0x988 * sprite scale(+0x68) * +0x980`. `+0x988` is `ZOOM * 0.142857` when `scalable` is set and `1.0` otherwise (`0x14004df0a` to `0x14004df53`).

With `Body.scale = 1` and `scalable = 0`, an element at depth `z` draws `z` times smaller than its sprite scale says. Multiplying the sprite scale by `z` restores the size. Confirmed in game: at `Body.z = 1.8` a sprite scale compensated by 1.8 keeps the 53 x 54 px icon at its size.

A native panel reaches the same result with `scalable = 1`: `+0x988` is `7 * 0.142857`, about 1, and the sprite scale of 1.8 or 1.4 cancels the depth. The native panels' on-screen size was not measured.

### Working values (CCU v0.2.67, in game)

| Property | Value |
|---|---|
| Icon depth | `Body.z = 1.8`, the `supplies_back` layer |
| Sprite scale | compensated by 1.8, so the 53 x 54 px icon keeps its size |
| Pick rect | `53 / (7 * 1.8)` by `54 / (7 * 1.8)` room units (about 4.21 x 4.29), for a 53 x 54 px hit box |
| Anchor | room `(110.4, 41.2)` |
| Tooltip | `140 x 85` px box, `meshRender = 1`, `meshColor = 0x77000000`, `centered = 1`, text grid laid out from the native markup |

The icon sits on the painted ammo crate and stays on it while the room view pans. Hover shows the tooltip and click works.

### Rule

For an interactive element that must sit on painted art:

1. Set `Body.z` to the art layer's value.
2. Multiply the sprite scale by the same value, so the sprite keeps its size.
3. Divide the pick rect by the same value: `pixels / (7 * z)`.

Do not use sprite `+0x64`. It moves the quad alone, so the picture follows the layer while the hit box stays behind. That split was seen in game at CCU v0.2.63, before the switch to `Body.z`.

### Readings to treat with care

The static pass behind this section also produced the leads below. None of them is confirmed. Do not build on one without checking it.

* **Decompiler field names do not match live offsets.** In `supplyRoom` `0x1401f99f0` the decompiler shows sprite `+0x64` as `(pBVar8->base).allNodesCell + 4`, sprite `+0x58` / `+0x5c` as `linkCount` / `linkCount + 4` (the second also as `velocityY`), and the sprite scale as `field6_0x68` / `field7_0x6c`. In `Body_UpdateRenderTransform` the two master calls appear as `vfTable[3].Deserealize` and `vfTable[3].SerializeHeader`. The real instructions are `CALL [RAX+0xe8]` at `0x14004de3e` (position, target `0x140055af0`) and `CALL [RAX+0xe0]` at `0x14004de55` (angle, target `0x140055ab0`, not read). Trust the disassembly and the writes in `0x1402dfc60`, not the decompiler's field names.
* **Early return in `Body_ProjectPointToScreen`.** The function returns without applying any transform when the body has no master (`0x14004ec8a`) or when a `Body` master has no master of its own (`0x14004ecb2`). The transform does reach the mod's room child [game], so neither return is taken there. The likely reason, that the room's root node is not a `Body`, is not read.
* **Two constants were not read.** `0x140354698` multiplies the zoom in the pick and in the level bounds and is assumed to be `1 / 7`. `0x1403527a4` multiplies `+0x218` in the pick and is assumed to be `0.5`. Until they are read, whether `+0x218` / `+0x21c` are full extents or half-extents is **unverified**, and the exact hit-box edges of the working icon are unmeasured.
* **The cursor-to-room conversion is not traced.** The caller that turns the cursor into the point `Body_PickAtPoint` receives was not located. The function has no static callers other than itself and `Gui_DrawStatsLabel`, and the vtable slot that holds it was not found.
* **Not measured in game.** The tooltip's text scale under its parent's depth: the tooltip has `scalable = 0`, so `Text_DrawRichLabel` `0x140169450` should use `Body.scale` and ignore the depth.
* **Other `+0x64` reads.** `0x1400373df` and `0x1400384c7` multiply `+0x64`, `+0x68` and `+0x6c` by constants. Both sit in undefined code with no function object and an unidentified structure, and neither is on the draw path. `Hud_MarkerSetTextFields` `0x1402e21b0` does not touch `+0x64`: it writes its float argument to `+0xdc`, `+0x108` and `+0x10c`, and `1.0` to `+0x110`. `Body_AddSprite` `0x14001be50` calls it with `-1.0` and stores an index at `+0x114` (`0x14001beb1`).

### Ghidra record (2026-12-03)

Applied in the 1.163 program and listed in [ghidra-changes-2026-12-03.md](../../ghidra/2026-12-03/ghidra-changes-2026-12-03.md). Renamed functions keep their old names in the plate.

| Address | Change |
|---|---|
| `0x1402dfc60` | Renamed `createSprite?` to `Sprite_InitDefaultFields`. The plate names `+0x64` as the offset divisor and `+0x68` / `+0x6c` as the scale pair |
| `0x1401cbb30` | Renamed `buyAmmoChangeBG?` to `Gui_BuildAmmoPurchasePanel`. It builds the `AMMO_BUY_PNL` purchase window at the supplied position divided by 7, with `z = 0.8` |
| `0x14004ec80` | `Body_ProjectPointToScreen`, renamed from `SetShipZoom???` in an earlier pass. The plate gained the depth note and a four-line check-in. Bookmark: `depth = Body.z (verified v0.2.67)` |
| `0x14004dd50` | Plate of `Body_UpdateRenderTransform` rewritten with the `+0x95c`, `+0x980` and `+0x988` writes |
| `0x1402e02c0` | Plate of `Sprite_PrepareRenderQuad` gained the `+0x64` note. Comment at `0x1402e04b8` |
| `0x14002de30` | Comment at `0x14002e0a4` on the `Body.z` division and its `gui` / `scalable` gate |
| `0x1401cc2a0` | Comment at `0x1401cc47c`: `Body.z` is the panel scale and the depth field |

## Custom icon texture

The 4096 `Midground7` atlas route produced a **black square** for the custom HGBB icon. The same art as a plain **64 x 64 PNG** in `Media/Tex_Extra` rendered correctly. `Media/Tex_Extra` is the plain 2D texture folder, not the `Media/Tex` 4096 atlas scan, and `Extra.res` is already included from `media.res` line 1. Append the blocks there:

```text
Texture HGBB_TEX
{
 filename = Media/Tex_Extra/HGBB_ICON.png
 resgroup = 0
}

Animation HGBB_ICON
{
 texture = HGBB_TEX
 rect = 1,1,53,54
 hotspot = 26,27
 zorder = 0.000000
 resgroup = 0
 frames = 1
}
```

The 64 x 64 animation is drawn at its texture size, so scale it by `53 / 64` to match a native 53 px icon, then by the icon's depth so it keeps that size (see [Sprite size at depth](#sprite-size-at-depth)). At the crate's depth of 1.8 the pick rect is `53 / (7 * 1.8)` by `54 / (7 * 1.8)` room units. The earlier `53 / 64 * 1.4` scale and `10.6 x 10.8` control box are superseded.

## Native `SUPPLIES_AMMO_ICON` construction

> **Correction:** this is not a clone. `ISerializable::Serialize` `0x140190820` is the generic save-stream writer. At `0x14019082a` it does `CMP byte [RCX+0x40],0`; when the gate is clear it returns `1` at `0x140190836` without touching the destination. It cannot copy a GUI, and a clone attempt built this way silently produces nothing.

The native `SUPPLIES_AMMO_ICON` child is a plain GUI built by the shell initializer (vtable `+0x2c0`) at `0x1401cc56c`:

* position `(0,0)`;
* width `140.0` (constant `0x14035486c`) and height `85.0` (constant `0x140372380`);
* `meshRender = 1` (`+0x8ec`);
* `meshColor = 0x77000000` (`+0x8f0`);
* `opacity = 0.0` (`+0x8f8`);
* font `flash_large`;
* `focusable = 0`.

`Body_DrawMeshPolygon` `0x14004d8e0` draws the `140 x 85` quad at scale `1.0`. Its alpha is `0x77 / 255` times the effective opacity at `+0x98c`.

## Rich-text tooltip grid

> **Correction:** earlier text described the tooltip as a separate sprite plus a label. The text is one rich-text grid, and the icon is an inline animation cell inside it.

`Gui_BuildBuyAmmoPanel` builds the tooltip text as one four-line rich-text grid, not a sprite plus a label:

```text
{font=flash_large}{color=4293514025}{align=2}<display_name2>@00<milimeterage>@5 {animation=<sign_ammo>} @ <rightPadInteger(count)>
```

The final count field ends with a trailing space (constant `0x140352a18`). The pieces are:

* prefix `{font=flash_large}{color=4293514025}{align=2}` (constant `0x14036cb78`);
* ammo `display_name2` (`Ammo+0x48`);
* `@00` (constant `0x140355bd8`);
* ammo `milimeterage` (`Ammo+0x68`);
* `@5 {animation=` (constant `0x14036cb68`);
* ammo `sign_ammo` name (`Ammo+0xa8`);
* `} @ ` (immediate `0x2040207d`) plus `rightPadInteger(count)` `0x14016c1c0` and a trailing space (constant `0x140352a18`).

Colour `4293514025` is `0xFFE9D329` (golden yellow). The `{animation=...}` part is an inline animation text cell drawn at natural size, not a separate sprite.

`Text_ProcessAtDirectives` `0x1401626e0` implements the syntax:

* `@` is a line break (branch at `0x1401628b5`); one or two following digits add that many pixels of vertical gap.
* `{key=value}` is split at `=` and dispatched through vtable `+0x2e0` (`0x140164180`). `animation` loads the media by name into the GUI vector at `+0xd28` and emits an inline cell; `font`, `color` and `align` switch the font, line colour and alignment.

### Text vertical origin

The GUI draw `0x140166420` computes:

```text
y = screen.y - rect_height(+0x21c) / 2 + (+0xdc0)    when gui == 1 and scalable == 0
```

so the text top edge is the box's top edge. `+0xdc0` is the vertical offset added after centring.

### Two independent text renderers

* The rich grid is `Gui.str` at `+0xd08`, length `+0xd18`; it is filled only by `Gui_LayoutText` `0x1401636d0`, which clears it first.
* The plain label is `Gui.text` at `+0xca8`, consumed by `Gui_RenderElementPass` `0x14014f370` (call site example `0x140154595`).

Setting both draws the label twice. Use the rich grid for the tooltip markup and leave `Gui.text` empty.

## Child position and stage

> **Correction:** earlier text treated the child position as independent of the parent. Both position and stage are relative to the parent; the native tooltip uses local `(0,0)` and relative stage `0`.

**Position is relative.** A child created at local `(0,0)` sits at the parent's anchor. Passing the parent's absolute anchor to both the parent and the child doubles the offset and pushes the child a full panel away. This was observed in game.

**Stage is relative.** `Body::Add` `0x140019ab0` stores a child's stage relative to its parent through `Body_GetInheritedStage` `0x140033b00`. The native tooltip's relative stage is `0`. The in-game draw-order consequence is **unverified**.

## Listing and name lookup

The GUI element list count is only bumped in `LoadAllGuiElementsIntoGlobal` (`0x140224ba3` and `0x140224c08`). Same-frame siblings may therefore not be listed yet while `supplyRoom` is still building the room. That is why a scan for a native `SUPPLIES_AMMO_ICON` during the shop build seam finds nothing.

`FindGuiElement` `0x1401a9170` returns the first element with a given name, and every native ammo tooltip is named `SUPPLIES_AMMO_ICON`, so a filtered name lookup can return a native child. The reliable route is the parent's child list: `Node.children` is a `SentinelList` at `+0x100` (head at `+0x100`, list node `next` at `+0`, stored child at `+0x10`); a sentinel head means an empty list.

## Current shape (v0.2.67)

The offer is a direct room child at depth 1.8, with the values in [Working values](#working-values-ccu-v0267-in-game). Its tooltip is a manual `140 x 85` px quad with `meshRender = 1`, `meshColor = 0x77000000` and `opacity = 0.0`. The tooltip markup includes `@5 {animation=HGBB_ICON} @ `, so the tooltip shows the icon as a text cell.

Confirmed in game: the icon sits on the painted crate and keeps its place while the room pans, and it hovers and clicks. Not measured: the hit-box edges and the tooltip text scale.

## Diagnostic lessons

* **A custom animation renders black while the native one works.** Isolate texture/resource failure from transform failure by swapping only the animation's `texture` and `rect` while keeping the same sprite and control. If the native texture draws, the problem is the resource/atlas path, not the transform.
* **No hover and the sprite at the origin have the same root cause.** Both point at missing mesh bounds: `+0x20c` stays zero for the pick, and `+0x210..+0x21c` stay zero for the draw. Run `Gui_DrawScaledShape` after `Body_AddSprite`, then verify `+0x20c`, `+0x218` and `+0x21c`.
* **A visible item that never reacts to the cursor.** Check `gui` and `scalable` first; a room item with `gui = 1` is tested in screen space, not room space.
* **An item slides across its painted art when the room pans, or its picture follows the art but its hit box does not.** The depth is wrong, or it was set in sprite `+0x64`. Set `Body.z` to the layer value and compensate the sprite scale and pick rect; see [Rule](#rule).
* **A log line "native parallax = 1.0".** It read sprite `+0x64`, the untouched default. The layer value is in `Body.z`.
* **A tooltip lands a panel away.** Check whether the child position is local; do not add the parent's absolute anchor twice.
* **Duplicated or missing label.** Check both text paths: `Gui.str` (`+0xd08`) and `Gui.text` (`+0xca8`). Set only one.
* **A tooltip lookup returns the wrong child.** Use the parent's `Node.children` list at `+0x100`, not a global name lookup.

Local source: [`highfleet-allies/ccu/src/hgbb_shop.rs`](../../../../highfleet-allies/ccu/src/hgbb_shop.rs). The initializer and direct-field context is in the [GUI shell initializer frame](gui-shell-initializer-frame.md).
