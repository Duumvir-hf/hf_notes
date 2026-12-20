# GUI button states: normal, focus, clicked and checked

[Index](README.md) · [Calling guide](calling-guide.md) · [Native GUI cookbook](native-gui.md) · [Click routing](click-func.md) · [Strategic map](strategic-map-gui.md)

Steam 1.163, image base `0x140000000`. Everything below is **[code]**, read in the
`Highfleet.exe.unpacked.exe v1.163` program on 2026-12-07 with read-only decompiles and
bounded instruction scans. No name, comment or bookmark was written for this page; see
[the 2026-12-07 change log](../docs/ghidra/2026-12-07/ghidra-changes-2026-12-07.md).

## The two layers that make a button look pressed

A button that uses `detachment_button` art has **no pressed texture of its own** — the plate is the
same quad in every state. The pressed look is two independent layers on top of it, and they are
applied by different code:

**Layer 1 — the state mesh (the one that actually reads as "pressed").** The element's
`backnameUse` (`+0xaf8`) names a `Distortion` resource; on a press `Gui_StartElementDrag`
(vtable `+0x110`) resolves it into `mediaHandle` (`+0xb78`), and every frame
`TextGrid_LayoutProjected` (vtable `+0x2c8`) stretches that 4x4 mesh over the element's own
rectangle. The three standard cells of `Media/Dst/distortion.png` are:

| state | name | cell | look |
|---|---|---|---|
| normal | `gui_std` | 1,1,32x32 | light frame, **dark** interior |
| hover | `gui_std_focus` | 67,1,32x32 | **bright** frame, dark interior |
| **pressed** | `gui_std_click` | 34,1,32x32 | **light grey filled** interior |

The rectangle is the element's, not the sprite's: `MAPMODE_MISSION_SHIP_CANVAS` is 75x50 under a
96x85 plate, so the grey fill covers only the card's inner area. That is the "pressed effect on a
smaller area" a mod sees when it compares its own whole-sprite tint with the game's.

**Layer 2 — the frame sprite swap (a separate, checked state).** `Sound_UpdateRadioBandNoises`
(`0x14013e9da` to `0x14013ea0f`) points the canvas's frame sprite at `button_03_check`
(Static1 4011,3766,80x54) through `Gui_SetSpriteAnimation`; `handleRadioPanelSounds?`
(`0x140159095`) points it back at `button_03_on`. Both are **frames with a transparent interior**
(`button_03_check` is 71% opaque, centre alpha 0), designed to sit over a plate.

The two layers are not alternatives: a mission card pressed by the player shows the grey
`gui_std_click` fill from layer 1, and the frame art of layer 2 changes only when the click handler
runs. A map-panel button such as `MAPMODE_INTERCOM` has **no `backnameUse` at all**
(`GUI_initializeFleetMapGui` `0x1401e450e` sets only `backname` and `backnameFocus`), so for those
buttons layer 2 *is* the whole pressed look.

### A button painted into a panel texture

Static buttons need no sprite of their own: the game bakes them into the panel art. A mod button can
do the same — paint it into `fleet_panel_04` (`Media/Tex/Mapmode2.png`, rect 3445,3411,461x660,
hotspot 230,330), which `GUI_initializeFleetMapGui` adds to `MAPMODE_FLEET` with `Body_AddSprite`.
Nothing in any `.res` changes, because the art is inside an animation that already exists.

**What is left for a mod is the interaction area and the pressed look, and the pressed look has to be
an art swap like the game's — not anything drawn over the button.** A painted-in button has no art of
its own to swap, so it needs a second drawing supplied for it: either its own art set, which is what
`hf-ccu` does since v0.3.33 (see
[Every vanilla button family ships one art per state](#every-vanilla-button-family-ships-one-art-per-state)),
or a variant of the whole panel, which is the route described in
[Swapping the panel instead of the button](#swapping-the-panel-instead-of-the-button) and which
`hf-ccu` used in v0.3.31 / v0.3.32.

Converting sheet coordinates to screen coordinates for that panel, at 1920x1080:

* `MAPMODE_FLEET` is created at `(graphicsFrameWidth * 0.5 - 414.5, 540 - graphicsFrameHeight * 0.5)`
  — the first argument at `0x1401e2f6d`, the second at `0x1401e2edf`, both passed to the vtable
  `+0x2c0` call at `0x1401e2f7d`.
* `Body_ProjectPointToScreen` (`0x14004ec80`) adds the screen centre (`DAT_14801fd10` / `_14`) for a
  GUI root, so GUI coordinates are centre-origin: the element sits at (1505.5, 540).
* `Body_AddSprite` places the `fleet_panel_04` sprite at (-187, -410) (`0x1401e32a5`), and
  `Sprite_PrepareRenderQuad` (`0x1402e02c0`) adds the sprite position to the base position, so the
  art's hotspot point is at (1318.5, 130) and its top-left corner at (1088.5, -200).
* An art pixel at panel-rect offset (ax, ay) therefore lands at (1088.5 + ax, -200 + ay).

The button's inner panel was `Mapmode2` x 3615..3681 and y 3881..3905 (67x25) while it was painted in,
which is both its hit box and the only region a pressed variant of the panel has to differ in. The
button has since been removed from the panel art and lives in `Media/Tex_Extra` instead; the panel
coordinates above are still how a sprite placed at the old spot is positioned — its art's top-left
corner at sheet (3606, 3871), screen (1249.5, 260).

`MAPMODE_FLEET` is one of the panels `Gui_ApplyMapModePanelShake` moves with factor 0.5, the same
factor as `MAPMODE_INSTRUMENTS`. A mesh or quad drawn from a seam at a fixed position plus the
instrument panel's applied shake stays on the painted button — but see below for why that is the
wrong tool.

### Every vanilla button family ships one art per state

A button's pressed look is not a tint and not an overlay: **each family has three drawings of the
same rect and hotspot**, and the game swaps between them. Measured on the 1.163 atlases:

| family | base | `_on` (hover) | `_check` (pressed) | size / hotspot |
|---|---|---|---|---|
| red | `button_red` Static2 4018,696 | `button_red_on` Static2 4018,812 | `button_red_check` Static2 4018,754 | 54x54 / 27,27 |
| orange | `button_orange` Static2 87,4038 | `button_orange_on` Static2 4018,638 | `button_orange_check` Static2 4018,580 | 54x54 / 27,27 |
| std | `button_std` Static2 4018,870 | `button_std_on` Static2 4018,986 | `button_std_check` Static2 4018,928 | 54x54 / 27,27 |
| 01 | *(none — the plate it sits on)* | `button_01_on` Static1 4035,1268 | `button_01_check` Static1 4035,1210 | 55x54 / 27,27 |
| 02 | *(none)* | `button_02_on` Static1 4011,3708 | `button_02_check` Static1 4011,3650 | 80x54 / 40,27 |
| 03 | *(none)* | `button_03_on` Static2 3,4038 | `button_03_check` Static1 4011,3766 | 80x54 / 40,27 |

The `01` / `02` / `03` families have no base art because their base is the plate they are drawn over
(`detachment_button` for `03`); their `_on` art is the resting frame and `_check` the pressed one.
`01_on` / `01_check` and `03_on` / `03_check` are frames with a **transparent interior** (55% and 71%
opaque), `02_on` / `02_check` are filled.

What changes between the three, for the families that have a base art — pixel counts and the mean
per-channel delta over the changed pixels:

| pair | changed px | bbox | mean delta (r, g, b) |
|---|---|---|---|
| `button_red` -> `_on` | 321 | x 8..44, y 9..42 | -55, -24, -20 |
| `button_red` -> `_check` | 519 | x 8..44, y 9..43 | -69, -30, -25 |
| `button_orange` -> `_on` | 413 | x 8..44, y 8..44 | -70, -52, -11 |
| `button_orange` -> `_check` | 611 | x 8..45, y 8..44 | -102, -74, -14 |
| `button_std` -> `_on` | 344 | x 8..44, y 9..42 | -39, -38, -33 |
| `button_std` -> `_check` | 542 | x 8..44, y 9..43 | -50, -48, -41 |

Three things follow, and they are the whole of the pressed illusion:

* **Only the inner panel changes.** Every bbox sits inside x 8..45, y 8..44 of a 54x54 art; the frame
  outside it is byte-identical between the three states.
* **`_on` is a lighter press than `_check`**: both darken the same region, `_check` touches roughly
  1.6x the pixels and goes deeper.
* **Nothing is drawn on top of anything.** Because the three arts share rect and hotspot,
  `Gui_SetSpriteAnimation` alone produces the whole effect, and no pixel of the button can move.

For a mod this is the requirement: a button needs **its own art set** — base, `_on` and `_check` of
one size and hotspot — and a swap between them. A button painted into a panel texture has no art set
of its own, which is why every attempt to *simulate* the state with something drawn over it read as an
overlay; the fix is to supply the missing drawings, not to shade the panel.

`hf-ccu` v0.3.33 does exactly that. The button is a sprite of its own again, and its three states are
three `Animation`s of one sheet in `Media/Tex_Extra`:

| animation | rect | hotspot |
|---|---|---|
| `button_artillery` | `0,0,86,41` | `43,20` |
| `button_artillery_check` | `86,0,86,41` | `43,20` |
| `button_artillery_on` | `172,0,86,41` | `43,20` |

`hf_dev_tools/ccu_button_artillery_states.py` generates the two states from the base art: it measures
the inner shadow of the vanilla `button_std` trio and applies each profile to the button's inner panel
(art x 9..74, y 10..31, detected from the dark ring around it). Against the shipped art `_check`
changes 1004 pixels and `_on` 698, all inside that rectangle, and every other pixel is copied byte for
byte — so a state change cannot move or recolour the frame. The overlay draws the base art at rest,
`_on` while the pointer is over the button and `_check` while the press is held and for six frames
after a click. Re-run the tool whenever the base art is re-exported: the states are copies of it.

### Swapping the panel instead of the button

*Superseded in `hf-ccu` — kept because the mechanism and the coordinates are still useful, and
because it is the only route for a button that genuinely has to stay inside the panel art.*

`genericPressButton` is `Gui_SetSpriteAnimation` (`0x140052a10`), and this is the whole of it:

```c
Sprite * Gui_SetSpriteAnimation(Gui *element, char *name, int index, bool asFileName, float speed)
{
  if (index < (element->sprites.end - element->sprites.begin) >> 3) {   /* +0x8c0 / +0x8c8 */
    Sprite *sprite = element->sprites.begin[index];
    if (sprite) {
      Sprite_SetAnimationName(sprite, name, asFileName);                     /* 0x1402e2030 */
      Sprite_Load(sprite);                                              /* 0x1402dfef0 */
      if (speed != 0.0) sprite->animationSpeed = speed;
      return sprite;
    }
  }
  return 0;
}
```

It rewrites the sprite's animation name (`+0x90`, length `+0xa0`, capacity `+0xa8`) and reloads the
animation (`+0x78`); position (`+0x58` / `+0x5c`), scale (`+0x68` / `+0x6c`), rotation and marker id
are untouched. That is why a swap between two arts of the same rect and hotspot cannot move anything:
**the pressed look is a property of the art pair, not of anything drawn on top.**

`MAPMODE_FLEET` carries four sprites, all appended by `Body_AddSprite` with `insertIndex = -1`:

| sprite | call site | art | position |
|---|---|---|---|
| 0 | `0x1401e2fb9` | `detachment_back` | 257, 238 |
| 1 | `0x1401e3090` | `fleet_panel_01` | 338, 2 |
| 2 | `0x1401e3198` | `fleet_panel_03` | -109, 230 |
| **3** | **`0x1401e32a0`** | **`fleet_panel_04`** | **-187, -410** |

`0x14036db50` (`fleet_panel_04`) has exactly one xref in the program (`0x1401e31f2`), so nothing else
re-points that sprite. A mod does not have to hardcode index 3: walk `Body.sprites` and match
`Sprite.animationName`, the three fields `Sprite_Load` itself reads.

So a button painted into `fleet_panel_04` gets its pressed look the same way the game gives one to
its own buttons — by pointing the sprite at a **pressed variant of the art** and putting the previous
name back afterwards. For a panel-sized art that means a second animation whose image is identical
outside the button's inner panel. `hf-ccu` v0.3.31 / v0.3.32 did exactly this:

* The pressed variant was `Media/Tex_Extra/CCU_FLEET_PANEL_04_PRESSED.png` with an
  `Animation CCU_FLEET_PANEL_04_PRESSED` block (rect `0,0,461,660`, hotspot `230,330` — the same
  hotspot as `fleet_panel_04`, so nothing shifts), installed at startup next to the HGBB shop icon.
* It was generated from the live sheet by `hf_dev_tools/ccu_fleet_panel_pressed.py`, which measures
  the inner shadow of the vanilla `button_std` / `button_std_check` pair and applies that profile to
  the button's inner panel. Against the art it was built from it differed in 1043 pixels, all inside
  panel-rect x 170..236, y 470..494 — the 67x25 inner panel and nothing else.
* The mod resolved the name before swapping: `Sprite_PrepareRenderQuad` (`0x1402e02c0`) starts with
  `if (DAT_1403c0e23 == 0 || sprite->animation == 0) goto skip`, so a name the registry does not know
  would drop the whole panel for a frame rather than crash.
* The art is registered on the launch *after* it is written, so the pressed look appears from the
  second launch — the same rule as `HGBB_BLANK`.
* A stale pressed copy would change the whole panel on press, so `install_media` compared the live
  `Animation fleet_panel_04` rect and hotspot with the ones the variant was generated from and turned
  the pressed look off with a log line when they differed. **That guard is what silently disabled the
  pressed look in v0.3.31**: it matched the `Animation` header with its line break, and the shipped
  `.res` files use CRLF, so the block was never found. v0.3.32 matched the header without the line
  break and accepted the block only when the next non-space byte is the opening brace. A parser that
  reads a `.res` file has to tolerate CRLF.

**Language.** `GUI_initializeFleetMapGui` appends `_eng` to the sprite names when `coreLanguage == 2`
(`0x1401e3225`), and `fleet_panel_04_eng` is `Media/Tex/Mapmode6.res` rect 3152,3431,461x660. A
button painted into the `Mapmode2` art therefore does not exist in the English variant at all, and a
swap has to match the exact name `fleet_panel_04`. A button with its own art set has no such
constraint.

### What does not work, and why

* **A `Distortion` state mesh laid out from a faked body.** `Media_FindByNameAndApply`
  (`0x140170270`) is `ResManager_FindRecord(media, 0xb, name)` followed by the found object's vtable
  `+8`; the function itself decompiles as `void`, and what that virtual returns for a `Distortion`
  was never established. A pointer obtained that way and written to body `+0xb78` is not known to be
  a `TextGrid`, and `TextGrid_LayoutProjected` then lays out whatever it is — in `hf-ccu` it produced
  a white overlay. The game's own resolver is `Gui_ResolveMediaName` (`0x14016bc70`), which stores
  the handle at `+0xb78`.
* **A frame art drawn over the button.** A frame's interior is transparent, so it either leaves a
  hole (if it replaces a filled art) or, when its rect and hotspot differ by a pixel from the art
  under it, reads as the button shifting rather than being pressed. It is also still something drawn
  on top.
* **A translucent quad over the inner panel.** It can be made to darken only the inner panel, and it
  still reads as a rectangle laid over the button, because the vanilla look is not a darkening at
  all — it is a different drawing of the same rect.

### What a mod-drawn button has to do

A sprite submitted from a render seam has neither layer. The reliable answer is the one the game
uses: **give the button its own sprite and swap that sprite's art** between two animations of the
same rect and hotspot, through `Gui_SetSpriteAnimation` (`0x140052a10`). `hf-ccu` did exactly that
from v0.3.18 to v0.3.22 and the look was accepted: the `detachment_button` plate stayed and the frame
on top went from `button_03_on` to `button_03_check`. Since v0.3.33 it does it again with an art set
of its own — `button_artillery`, `button_artillery_on` and `button_artillery_check`, three animations
of one sheet in `Media/Tex_Extra`.

If the mesh is used instead, these are the constraints — and the first one is a trap:

* **Resolving the mesh.** `Media_FindByNameAndApply` (`0x140170270`) is *not* a resolver that hands
  back the built `TextGrid`: it is `ResManager_FindRecord(media, 0xb, name)` plus the found object's
  vtable `+8`, it decompiles as `void`, and what that virtual returns for a `Distortion` was never
  established. `Gui_ResolveMediaName` (`0x14016bc70`) is the function that stores a handle at
  `+0xb78`; anything else written there is unverified.
* `TextGrid_LayoutProjected` (`0x140168410`) reads only `+0x218`/`+0x21c` (size),
  `+0x91c`/`+0x91d`/`+0x91e` (`gui`/`scalable`/`shakeEnabled`), `+0x95c`/`+0x960` (projected
  position), `+0x98c` (opacity), `+0xb78` (the grid) and `+0xb80`/`+0xb84`/`+0xb88` (colour, three
  floats packed as `ARGB(opacity*255, b80*255, b84*255, b88*255)`), so a scratch buffer carrying
  those fields is enough — *given* a real grid.
* **The frame art** must be drawn *over* the button, never in place of it: its interior is
  transparent, so replacing a filled button with it leaves a hole. And the two arts have to agree
  in size and hotspot, or the frame visibly shifts — `button_03_check` is 80x54 with hotspot 40,27
  against an 80x53 art with hotspot 40,26, so overlaying one on the other moves the frame by a pixel
  and reads as "the button shifted" rather than "the button was pressed".

## The short answer

**A button's background art never changes, and there is no "clicked" texture in any `Mapmode`
atlas.** What changes is a **mesh overlay** drawn on top of the button: the element's
`mediaHandle` (`+0xb78`) is a `TextGrid` object built from a `Distortion` resource in
`Media/Dst/distortion.res`, and the state functions swap *which* distortion is loaded. Each
frame the element's vtable slot `+0x2c8` lays that mesh out over the element's rectangle and
submits its cells.

| state | who switches to it | name field | resource |
|---|---|---|---|
| normal | `Gui_DeactivateElement` `0x14012ece0` (vtable `+0x320`) | `backname` `+0xab8` | `gui_std` |
| focus / hover | `Gui_OnHoverEnter` `0x14012da30` (vtable `+0x120`), also `GUI::_HandleClick` | `backnameFocus` `+0xad8` | `gui_std_focus` |
| **clicked / pressed** | `Gui_StartElementDrag` `0x14012cf20` (vtable `+0x110`) | `backnameUse` `+0xaf8` | `gui_std_click` |
| checked / on | `Gui_ActivateElement` `0x14012d210` (vtable `+0x318`) | `backnameChecked` `+0xb18` | set by the builder |

The field names are the ones the program already carries (`resetGuiStrings` `0x14015cc30`
clears `mediaHandle` and the four strings, in that order).

## The state art is a Distortion resource, not a texture

`Media/Dst/distortion.res` declares one 256x256 texture, `Media\Dst\distortion.png`, and its
`Distortion` blocks. The three standard-button states are three 32x32 cells of it with the same
4x4 mesh:

```text
Distortion gui_std        rect = 1,1,32,32     mesh=4,4
Distortion gui_std_click  rect = 34,1,32,32    mesh=4,4
Distortion gui_std_focus  rect = 67,1,32,32    mesh=4,4
```

The same file holds `gui_std_hat`, `gui_std_text`, the `gui_mil*` family (with its own
`_focus` / `_click` pair), the `slider_*` family and the `editor_*` / `hud_*` sets. Visually the
`gui_std` and `gui_std_focus` cells are rounded-rectangle frames with a dark interior; the
`gui_std_click` cell is the same frame with a **light grey interior** — that lighter fill is the
whole "pressed" look. The art is authored in `Media/Dst`, which is why no clicked button can be
found in `Media/Tex`.

The `.res` keyword table at `0x1403be8f0` maps `Distortion` to id `0x16` (`Sprite` `0x12`,
`Animation` `0x13`, `Font` `0x14`, `Particle` `0x15`, `StringTable` `0x17`); it is read by
`Resource_ParseNextToken` `0x140173e20`.

## The element fields

`Body_ConfigureGuiShell` `0x14016a350` (GUI vtable `0x140360ed8` slot `+0x2c0`) writes them.
Its signature is `(body, name, width, height, x, y, id, link2, owner, routeSlot, errorText,
slotType)`, and the writes are:

| offset | field | written from |
|---|---|---|
| `+0xa40` | identifier (`std::string`) | `name` |
| `+0xca8` | id string | `id` |
| `+0xab8` | `backname` | `link2` |
| `+0xad8` | `backnameFocus` | `owner` |
| `+0xaf8` | `backnameUse` | `routeSlot` |
| `+0xd88` | font name | `errorText` |
| `+0xda8` | font scale (float) | `slotType` |
| `+0x1c0` | `meta` | `0x8000000000000` |
| `+0x91c` / `+0x91d` / `+0x91e` | `gui` / `scalable` / `shakeEnabled` | `1` / `0` / `0` |
| `+0xa14` | `ambient` | `1.0` |
| `+0xa34` | `helpIndex` | `1` |
| `+0x1f0` | `layer` | `0` |

It finishes with `CreateShell` (`0x14004edd0`), which builds the element's own quad.

`Gui_CreateStdChild` `0x140202e30` is the standard button: it creates the child and calls that
slot with

```text
name        = the caller's name
id          = &DAT_140352962
link2       = "gui_std"
owner       = "gui_std_focus"
routeSlot   = "gui_std_click"
errorText   = "flash_large_shadow"
slotType    = 1.0
```

so a standard button's three states are the `gui_std`, `gui_std_focus` and `gui_std_click`
resources, and its label font is `flash_large_shadow` at scale 1.0. Other builders pass
different triples — `setMissionBackground?` (`0x1402743b0`) uses `button_03_top`,
`button_03_on` and `detachment_button` for `MAPMODE_MISSION_SHIP`, `MAPMODE_MISSION_SHIP_CANVAS`
and `MAPMODE_MISSION_SHIP_EMPTY`.

## How a state change is applied

Every switch goes through the same two helpers:

```text
Gui_ResolveMediaName(element, name)                     0x14016bc70
    compares `name` with the cached string at +0xa98 (length at +0xaa8);
    on a mismatch: handle = Media_FindByNameAndApply(Media_res, name); element->mediaHandle (+0xb78) = handle

Media_FindByNameAndApply(media, name)                   0x140170270
    record = ResManager_FindRecord(media, 0xb, name)        0x140178950   (bucket 0xb, name compare at record +0x8)
    if (record) return record->vtable[+8](record, media) ; the "create object" slot
```

`ResManager_FindRecord` returns the resource **descriptor**; slot `+8` of that descriptor's vtable
creates and returns the live object. For a `Distortion` block the descriptor's vtable is
`0x140366d00` (set in `TextGrid_ParseResourceBlock` `0x1401794b0`, which allocates the 0x158-byte
descriptor and parses `rect` into `+0x120..+0x13c` and `mesh` into `+0x140` / `+0x144`), and slot
`+8` is **`TextGrid_CreateObject` `0x140178ed0`**:

```text
TextGrid_CreateObject(record, media)                     0x140178ed0
    if (record->object /* +0x90 */ == 0)
        grid = New(0x1a8); TextGrid_InitCellGrid(grid, record->cols /* +0x140 */, record->rows /* +0x144 */)
        TextGrid_SetTextureHandle(grid, URTexture_EnsureCreated(media, record->textureName /* +0xa0 */, record->resgroup /* +0x88 */))
        TextGrid_SetCellUVs(grid, rect...)               0x14016df00
        SetIntField1a0(grid, record->+0x148); TextGrid_InitSlots(grid, record->+0x14c, record->+0x150)
        record->object = grid
    return record->object
```

`TextGrid_InitCellGrid` `0x14016d5b0` allocates `cols * rows` cells of **0x58 bytes** each, stores
the column count at `+0x8` and the row count at `+0xc`, and sets the global
`DAT_1439e8228 = CreateHGE(0x180)` — the HGE instance the grid quads are submitted through.

The state functions, in the order the game reaches them:

1. **Press.** `GuiElement_HandleMouseButton` `0x14012d370` (vtable `+0x100`) validates the
   element (`+0x78` IsActive, `+0xca0`, `+0xca2`) and calls `Gui_SetActiveElement` `0x14025f1f0`
   on a press, `Gui_ClearActiveElement` `0x14024c660` on a release. The drag virtual
   `Gui_StartElementDrag` then runs and, when `+0xc7d == 0` and `+0xc98 == 0`, resolves
   `backnameUse` — **this is the clicked state**.
2. **Hover.** `Gui_OnHoverEnter` resolves `backnameFocus` under the same two flag tests.
3. **Toggle.** `GUI::_HandleClick` `0x14012d050` calls vtable `+0x318` (`Gui_ActivateElement`)
   when `+0xc7d == 0` and `+0x320` (`Gui_DeactivateElement`) when it is set, then resolves
   `backnameFocus`. `Gui_ActivateElement` sets `+0xc7d = 1` and resolves `backnameChecked`;
   `Gui_DeactivateElement` clears `+0xc7d` and resolves `backname`. Both also walk the child
   vector `+0xc80..+0xc88` and switch the flagged children.
4. **Reset.** `resetGuiStrings` `0x14015cc30` clears `mediaHandle` and empties all four names;
   it runs after `Body_AddSprite` when an element is built.

## What draws it

The element's own draw chain never looks at the state. The mesh is drawn by **vtable slot
`+0x2c8`**, which is a different function per body kind:

| vtable | slot `+0x2c8` |
|---|---|
| GUI `0x140360ed8` | `TextGrid_LayoutProjected` `0x140168410` |
| Body `0x1403615c8` | `Slider_DrawTextGrids` `0x140168c00` |

Both do the same job on `element->mediaHandle` (`+0xb78`):

```text
size   = (+0x218, +0x21c)                    ; GUI: as is. World body: / 0.142857, or / shadow * ZOOM_LEVEL
origin = (+0x95c, +0x960) - size * 0.5       ; the body's projected render position, floored
for row in 0..3, col in 0..3:
    TextGrid_SetCellPosition(grid, col, row, ...)     0x14016de30   ; cell stride from TextGrid_SetCellUVs
    TextGrid_SetCellColour(grid, col, row, argb)      0x14016de00
TextGrid_DrawCells(grid, origin.x, origin.y)          0x14016da50
```

`TextGrid_LayoutProjected` builds the cell colour from the element's own colour
**`+0xb80` / `+0xb84` / `+0xb88`** (three floats) and its accumulated opacity `+0x98c`;
`Slider_DrawTextGrids` uses plain white with the same opacity. `TextGrid_DrawCells` copies each
cell's 0x58-byte layout into the four corners of a quad and submits it through
`(*DAT_1439e8228->vtable[+0x2e0])(DAT_1439e8228, quad)` — the same submit slot
`Hud_DrawSpriteAt` uses, but on the grid's own HGE object.

`Gui_RenderElementPass` `0x14014f370` does not decompile (see the oversized-function list in the
workspace `AGENTS.md`), so it was read by instruction scan. It touches **none** of the state
fields: no read of `+0xad8`, `+0xaf8`, `+0xb18`, `+0xb78` or `+0xc7d` anywhere in its 6,642
instructions. What it does read is `+0xd88` (the font name, at `0x14014fca5` and
`0x140150898`, passed to the font helper `0x1401a8710`), `+0xda8` (the font scale),
`+0xca0` (twice) and `+0xab8` (at `0x1401509aa` and `0x140150e65`, where it *overwrites* the
string with a 12-character constant before drawing a scaled shape — a branch that belongs to
another element kind, not to the standard button).

## The mission panel's ship card, and what "pressed" means there

`setMissionBackground?` (`0x1402743b0`) builds the mission panel, and it is the one place that
shows how a card with a `detachment_button` plate is wired:

| element | sprites | state names | rect |
|---|---|---|---|
| `MAPMODE_MISSION_SHIP` | `button_03_top` (Static1 4018,3313,63x36) | — | position only |
| `MAPMODE_MISSION_SHIP_CANVAS` | `detachment_button` (Mapmode6 3994,3,96x85) and `button_03_on` (Static2 3,4038,80x54) | `gui_std`, `gui_std_focus`, `gui_std_click` | **75 x 50**, at 0,0 of the card |
| `MAPMODE_MISSION_SHIP_EMPTY` | `detachment_button` | `gui_std`, `gui_std_focus`, `gui_std_click` | 75 x 50 |

The canvas is created through GUI vtable `+0x2c0` (`Body_ConfigureGuiShell`) at `0x1402747c2` with
`width = 75.0` (`0x140354850`) and `height = 50.0` (`0x140352824`); `Body_ConfigureGuiShell`'s
signature is `(body, name, x, y, width, height, id, backname, backnameFocus, backnameUse, font,
fontScale)`, so `R8`/`R9` carry the position and the two floats after them the size.

**So the pressed look of a ship card is the `gui_std_click` mesh over a 75 x 50 rectangle**, not
anything drawn over the whole 96x85 plate. `button_03_on` is part of the card's *base* art — it is
created with `Body_AddSprite` alongside the plate and only re-applied on a click by
`handleRadioPanelSounds?` (`0x140159095`) and `Gui_ApplyMissionShipMapMode` (`0x1401bc500`) — so
drawing it on top of a plate as a "pressed" state reads as a second frame inside the plate's own.

`Body_AddSprite` (`0x14001be50`) is `(gui, markerId, name, scale, isFile, insertIndex)`: it stores
the second argument in the new sprite's `+0x114` and appends (or inserts at `insertIndex`) into the
vector at `+0x8c0`. `+0x114` is a sort key (`Sort_IntrosortBy114` `0x140129a10`, used by
`Gui_SetShipPreviewDesign`) and a HUD-marker id (`Hud_RegisterMarkerForBody` `0x14011c7f3`); it does
not gate drawing, so both canvas sprites are drawn from creation.

## What a map-panel button does when it is clicked

The technique is a **sprite swap through `Gui_SetSpriteAnimation`** (`0x140052a10`, called
`genericPressButton` from `GUI_ClickFunc`), and the art has to come from the button's own family.

**The mission panel's ship card**, which is the family `detachment_button` belongs to:

| art | source | rect / hotspot | look |
|---|---|---|---|
| `detachment_button` | Mapmode6 3994,3 | 96x85 / 48,42 | the plate, with the `МОРАЛЬ` label |
| `detachment_button_plain` | Mapmode6 3991,474 | 92x43 / 46,21 | a custom wide plate with a filled inner panel, no `МОРАЛЬ` label |
| `button_03_on` | Static2 3,4038 | 80x54 / 40,27 | frame, transparent interior — **base art** |
| `button_03_check` | Static1 4011,3766 | 80x54 / 40,27 | same frame, dark recessed interior — **pressed** |
| `button_03_top` | Static1 4018,3313 | 63x36 / 31,18 | the inner panel of the card itself |

`detachment_button_plain` is not a vanilla resource: it is art added to `Mapmode6.png` for the mod,
declared in `Media/Tex/Mapmode6.res` as `Animation detachment_button_plain`. It has **no pressed
counterpart of its own** — it is not the `button_03` frame with the interior filled, but its own
plate (currently 92x43 at Mapmode6 3991,474), so the pressed look for it has to be layer 1, the
`gui_std_click` mesh over its inner panel. The art is re-exported from time to time, so the rect in
the `.res` and the inner-panel rectangle of the mesh both have to be re-measured from the PNG when
it changes: the opaque bounds of the art and the run of non-dark pixels inside its dark ring.

`setMissionBackground?` creates the canvas with the plate and the `button_03_on` frame, and
`Sound_UpdateRadioBandNoises` at `0x14013e9da` to `0x14013ea0f` does this for the pressed state:

```text
element->sprites[0]->field_0x114 = 0;
canvas = element->guiL2;                     /* +0xbd8 */
if (canvas) Gui_SetSpriteAnimation(canvas, "button_03_check", spriteIndex, 0, 0.0);
```

`button_03_on` and `button_03_check` share their rect and hotspot, so the swap changes only the
interior. `handleRadioPanelSounds?` (`0x140159095`) points the same sprite at `button_03_on`
instead, which is the same art it already had.

**The map panel's smaller buttons** use the `button_std` family — `button_std` (Static2 4018,870),
`button_std_check` (4018,928) and `button_std_on` (4018,986), all 54x54 with hotspot 27,27. The
`button_02` family is 80x54 like `button_03` (`button_02_check` Static1 4011,3650,
`button_02_on` 4011,3708) but with a filled panel. `GUI_ClickFunc`'s `MAPMODE_INTERCOM` branch
(`0x140134d30`, cached decompile `hf_ml/analysis/clickfunc/clickfunc_1.163.c` lines 2920-2946) is:

```text
genericPressButton(element, "button_std_check", 0, 0);
playSFXSound(0xb, "switch_press", GlobalNode_, 80.0);
if (profile->enigmaKey9[1] == 0) {
    if (element->field_0xc00 == 0) { TarkhanGUIDispatchOperator(); element->field_0xc00 = 1; }
    else { free("TARKHAN_HELP"); element->field_0xc00 = 0; }
}
```

`MAPMODE_INTERCOM` is built in `GUI_initializeFleetMapGui` at `0x1401e450e` with `backname = gui_std`
and `backnameFocus = gui_std_focus` but **no `backnameUse`**, so the `gui_std_click` mesh is not
what these buttons show when pressed either.

## What this means for a mod

* To give a mod-drawn button the vanilla pressed look, swap its art for the **check** art of the
  same family, at the same rect and hotspot: `button_03_on` to `button_03_check` for a
  `detachment_button` plate, `button_std` to `button_std_check` for a 54x54 map button. Do not tint
  the sprite, do not add a frame on press, and do not lay a `gui_std_click` mesh over it.
* Picking the wrong family is visible at once: `button_std_check` is 54x54 and replaces a 96x85
  plate with a smaller button.



* To give a mod-drawn sprite the vanilla pressed look, do not tint the sprite and do not add a
  frame art. Resolve `gui_std_click` with `Media_FindByNameAndApply` (`0x140170270`) — for a
  `Distortion` that returns the `TextGrid` built by `TextGrid_CreateObject` — and lay it out with
  `TextGrid_LayoutProjected` (`0x140168410`) over the element's own rectangle. That function reads
  only `+0x218`/`+0x21c` (size), `+0x91c`/`+0x91d`/`+0x91e` (`gui` / `scalable` / `shakeEnabled`),
  `+0x95c`/`+0x960` (projected position), `+0x98c` (opacity), `+0xb78` (the grid) and
  `+0xb80`/`+0xb84`/`+0xb88` (colour), so a mod can call it with a scratch buffer carrying those
  fields instead of a real element.
* `TextGrid_LayoutProjected` lays the 4x4 mesh out as a nine-slice: the outer cells keep a fixed
  11.66 px (`(int)(index * 11.66)`), index 2 sits at `size - 10.666667` and index 3 at `size`, on
  both axes (`0x140168580` to `0x14016864d`), then floors the origin and submits through
  `TextGrid_DrawCells` (`0x14016da50`).
* `Gui_StartElementDrag` is the press latch, but it is a *virtual*: a mod that wants the clicked
  look for its own element must either build a native `Gui` element (so the game's own vtable
  slots run) or re-apply `backnameUse` itself on press.
* A seam-drawn sprite has no state at all — it is the same quad every frame, which is why a mod that
  draws its own button has to give it the state arts itself and swap between them. `hf-ccu` v0.3.33
  does that with its own sheet; see
  [Every vanilla button family ships one art per state](#every-vanilla-button-family-ships-one-art-per-state).
  The mesh route was tried for a button painted into `fleet_panel_04` and produced a white overlay —
  see [What does not work, and why](#what-does-not-work-and-why).

## Unknowns

* Which of `+0xc7d` (on/off) and `+0xc98` (drag in progress) gate which state on a *held*
  button: both tests appear in every state function, and the exact combination that keeps the
  clicked mesh while the button is held was not traced.
* Who writes the element colour `+0xb80` / `+0xb84` / `+0xb88` that
  `TextGrid_LayoutProjected` tints the mesh with. `Gui_ResetButtonDefaults` `0x1401bc600` writes
  the ARGB `0xffff9900` to `+0xe50` and calls `Gui_SetSpriteAnimation`; the path from that colour
  to the mesh tint was not followed.
* The `TextGrid` cell layout: `TextGrid_SetCellUVs` derives the per-cell UV step from the grid
  dimensions and the source rect, and `TextGrid_SetCellPosition` offsets by the cell stride, but
  the exact vertex placement of the 4x4 mesh over the element rect was not re-derived.
* `Gui_RenderElementPass` is only partly read, so an unread branch could still touch a state
  field through an offset this scan did not filter on.
