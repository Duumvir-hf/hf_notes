# Images and sprites

> See [current calling rules](calling-guide.md) for shared-state restoration.
> Hotspots are resource-defined, not necessarily centred. Later code identifies
> `0x140172ee0` as the sprite Z setter; the old unknowns below are historical.

How the game stores and draws images (Steam 1.163). Sprite **drawing is confirmed in game** (probe run 2, see "Sprite drawing confirmed" below); a sprite drawn from the editor label-pass hook is hidden behind the palette buttons ([probe-run-1.md](../docs/runs/probe-run-1.md)).

## Every image is an `Animation` resource [code+file]
Image definitions live in `Media/Tex/*.res` (included from `media.res`). A `Texture` resource names the atlas, then each image is an `Animation` (stock `hgeAnimation`, a sprite subclass):
```
Texture Fnt1
{
 filename = Media/Tex/Fnt1.png
 resgroup = 0
}
Animation dinpro_200_black
{
 texture = Fnt1
 rect = 3,1031,1024,512
 hotspot = 512,256
 zorder = 0.000000
 resgroup = 0
 frames = 1
}
```
* The **hotspot is declared by each resource**. In the example it is the centre of the rect, so `Render(x, y)` places that centre; other resources can use another anchor.
* Font glyph atlases are Animations too (`Fnt1.res`: `pollock_100` rect `3,3,2048,1024`; `dinpro_200_black` as above).
* Editor art is in `Editor1.res`: `shpwrk_back` 1920x1391, `shpwrk_back_eng`, `shpwrk_inv_frame` 1659x239, `shpwrk_slide` 1659x58.
* About 1100 Animations over `Background1`-`6`, `Hall3`-`8`, `Static4`-`7`, `Midground1`-`3`, `Desk1` (43), `Mapmode7` (87), `Fnt2` (3) and others.

## `Media/Tex` PNGs use indexed texture bindings and a 4096 x 4096 coordinate space [code+file+game, 2026-11-29]

`Init_HGE` (`0x1401ad080`) creates the media manager, parses `Media/media.res` and its includes, then calls
`Texture_LoadAllFromFolder` (`0x140170e30`) with `Media_res` (`0x143a119e8`), the folder string `Media/Tex`
(`0x14036aeb8`) and the D3D engine (`0x143a13950`). That is the **only** call site of that function (one xref to
the folder string). It enumerates **`Media/Tex/*.png`** (non-recursive), then runs an OpenMP worker
(`0x140170b90`, passed to `_vcomp_fork` at `0x1401718b2`) which loads each image through
`TextureSingle_CreateFromMemory` (`0x1400852b0`). That helper passes a null load-info pointer to
`D3DX11CreateTextureFromMemory` and creates a shader resource view of the resulting texture.
The loader strips the filename's last character, parses that single character with `atoi`, subtracts
one, and collects the individual texture pointers and shader resource views in parallel arrays
(`0x140171ae7`–`0x140171b10`); the tree key is the stem before that last character.

* all 42 files in the reported 2026-11-29 sample were **4096 x 4096**, including mod art.
  `TextureArray_GetFixedDimension` (`0x140170b80`) returns
  `4096.0f` (`0x45800000`) from *both* the width and the height slot of the `TextureArray` vtable
  (`0x140366628`, class COL `0x14037e898`). This is the size exposed to sprite code; it does not establish
  that the underlying PNG is resampled.
* per loaded PNG the scan allocates a **0x28-byte wrapper**: the shader resource view array pointer at
  `+0x08` and `+0x18`, binding count at `+0x20`, binding index at `+0x24`, and `+0x10 = 1` marks the indexed form.
* `ShaderDefault_EmitVerticesA` (`0x14008ce70`) reads `+0x10` and then uses `*(int*)(texture + 0x24) + 0.5` as the
  vertex's third coordinate. `Shaders/Default_ps.hlsl` uses it to select a binding in `Texture2D _base[32]`
  and samples that texture with `tex.xy`. A texture with no array membership gets `0.5`, selecting binding 0.
* a sprite built from such a wrapper reports the fixed size to `Gfx_GetTextureWidth/Height` (`0x14016cd30` /
  `0x14016cd10`) - `hf-dynamic-hud` logged `texture size used 4096x4096` for its 1060 x 338 art, and the
  `TextureArray` getters return the same 4096 constant, regardless of the backing file size.

Consequence for a mod that ships its own art: an `Animation` whose `rect` is written in *art* pixels is turned into
UV `rect / 4096`, so a 1060 x 338 PNG dropped in as `Media/Tex/<name>.png` drew as a **~4x magnified crop of its own
top-left corner** (`hf-dynamic-hud` v1.1.0, two play builds, 2026-11-29). One working recipe and one candidate:

* **ship the art as a 4096² canvas with the picture at 1:1 in the top-left corner** - this is what
  `hf-dynamic-hud` 1.1.0+ does (`art/build_atlas.ps1`); the file matches the sprite coordinate space and `rect = 0,0,<w>,<h>` is
  correct in art pixels, and it is verified in play;
* **candidate, untested:** keep the PNG **out of `Media/Tex`**. `Media/Tex_Extra/` holds the engine's standalone
  textures (`Post_lamp`, `Post_lamp_02`, `tv_screen_01/02` at 33 KB - 1.2 MB, i.e. *not* 4096², declared by
  `Media/Tex_Extra/Extra.res` and included from `media.res` line 1), the exe contains no `Tex_Extra` string, and
  the one `Texture_LoadAllFromFolder` call site scans `Media/Tex` only - so a `Texture` block there *should* give a
  plain 2D texture, but nobody has drawn one yet.

## A free `media.res` include slot: `Media/Tex/Midground6.res` [file, 2026-11-29]

`Media/media.res` line 50 is `Include Media/Tex/Midground6.res`, and **vanilla 1.163 ships no such file** - the
include simply fails silently. A data mod can therefore add `Media/Tex/Midground6.res` (plus its PNG) and have it
parsed like vanilla art, **without editing any game file**. That is the cleanest way to add a texture to 1.163:
`Texture Midground6 { filename = Media/Tex/Midground6.png }` + `Animation <name> { texture = Midground6 ... }`.
Point `filename` at any path - the file only has to exist where the HGE file loader can read it.

## Custom icons: prefer `Media/Tex_Extra` over the 4096 atlas [game, 2026-12-02]

`Midground6` can be claimed by another mod, and the next free `Media/Tex` include, **`Media/Tex/Midground7.res`**, was tried for the HGBB icon with a 4096 x 4096 atlas. That route produced a **black square**. The same art in **`Media/Tex_Extra`** as a plain 64 x 64 PNG (`Texture HGBB_TEX` + `Animation HGBB_ICON`, `rect = 1,1,53,54`, `hotspot = 26,27`) rendered correctly; `Extra.res` is already included from `media.res` line 1. The 64 x 64 animation draws at texture size, so scale it by `53 / 64` for a native 53 px icon, multiplied by the icon's depth so it keeps that size (1.8 for the supplies-room crate, in game at CCU v0.2.67; see [Depth fields](#depth-fields-bodyz-and-sprite-0x64)). See the [supplies-room hover/tooltip note](../docs/findings/engine/supplies-room-hover-tooltip.md#custom-icon-texture) for the resource block and why a black custom animation is a texture/resource failure, not a transform failure.

## What an `Animation` block sets on the live object [code, 2026-12-14]

`ResManager_GetAnimation` (`0x140170230`, the game's `loadMediaByName_`) is
`CopyNameIntoMedia_(media, 8 /*RES_ANIMATION*/, name)` followed by the descriptor's vtable `+8` =
`URAnimation_CreateObject` (`0x140178d50`): `New(0x1c8)`, then
`URTexture_EnsureCreated(media, descriptor+0xa0 /*the texture name*/, descriptor+0x88 /*resgroup*/)`, then
`hgeAnimation_Constructor(quad, texture, frames descriptor+0x158, fps descriptor+0x15c, rect/hotspot
floats)`, then:

| write | from |
|---|---|
| `Gfx_QuadSetColour(quad, colour, -1)` | descriptor `+0x14c` |
| quad `+0x16c` (the "ambient"/glyph float) | descriptor `+0x150` |
| **quad `+0x168` (the blend flags, [sprite-blend-byte.md](sprite-blend-byte.md))** | descriptor `+0x148` |
| `originX` / `originY` (the hotspot) | descriptor `+0x140` / `+0x144` |
| `Gfx_QuadSetFlip` | descriptor `+0x154` / `+0x155` |
| `hgeAnimation_SetMode` | descriptor `+0x160` |

The object is cached at descriptor `+0x90`, so every later lookup of the same name returns the same
live animation: a mod that appends a handle to an element vector keeps a pointer to *this* object, and
releasing the resource (`URAnimation_Release 0x1401789a0`) invalidates it. Descriptor layout:
`+0x88` resgroup, `+0x120..0x13c` the rect, `+0x140/+0x144` hotspot, `+0x148` blend, `+0x14c` colour,
`+0x150` glyph float, `+0x158` frames, `+0x15c` fps, `+0x160` mode, `+0xa0` texture name, `+0x90`
cached object.

Consequence: blend and colour are **data**, not code defaults. A block with the vanilla key set gives
the vanilla blend; a two-frame or reverse-mode block would change `hgeAnimation_SetMode`'s argument,
which nothing in the vanilla `Media/Tex` art seems to exercise beyond `frames = 1`.

## A `Media/Tex` `Texture` name ending in a two-digit number gives an unusable animation [game, 2026-12-14]

A new `Media/Tex/Static10.png` (a purpose-made 4096² canvas with the art at 1:1, exactly the recipe
above) plus a `Texture Static10` block and six `Animation` blocks pointing at it produced **nothing on
screen and no error**: `GUI_LayoutText` laid the cells out with the correct 80 x 54 metrics (so the
animation object existed and its extents were read), the cell's quad was submitted, and no
`MessageBoxA("Texture not found")` appeared. Moving the *same six blocks* onto the shipped **`Static9`**
(pasting the art into `Static9.png` at the same coordinates) made them draw immediately, with no code
change and no other edit [game].

That is not "new files are banned": `hf-dynamic-hud` ships its own 4096² canvas in `Media/Tex` and draws
it (see above), and `Midground7` + a 4096 atlas drew a **black square**, i.e. a texture that existed but
sampled wrong. The distinguishing property here is the **name**. Two separate parses key on it:

* `Texture_LoadAllFromFolder` (`0x140170e30`) keys its tree by the file stem with the **last single
  character stripped** (`Static9.png` → `Static`), and takes only that last character as the numeric
  suffix: `atoi(<last character>) - 1` indexes its parallel texture/SRV arrays
  (`0x140171ae7`-`0x140171b10`);
* the runtime getter `URTexture_EnsureCreated` (`0x140170420`) does **not** simply return the loaded
  wrapper: on its hit path it strips the name's last character, searches the texture tree for the
  stripped key, and returns `node->+0x40[atoi(<last character>) - 1]` with **no bounds check**
  (`0x1401704ca`-`0x14017052d`).

So the arithmetic is pinned down: the suffix is **one character**, not the full trailing integer. A
two-digit suffix such as `Static10` parses as suffix `0` → index `-1`; names with the same stripped key
and last digit (`Static1`/`Static11`, or anything ending in `0`) collide or go negative. (`Background10`
and `Static10` are listed as `Include`s in `Media/media.res`, but vanilla 1.163 ships no such files, so
they never reach this code.) The practical rules are solid:

* **do not invent a `Media/Tex` `Texture` name that ends in a multi-digit number or in `0`**; reuse a
  shipped atlas name (paste the art into its PNG), use an unused single-digit `1..9` suffix, or use a
  name with no trailing digits (the `hf-dynamic-hud` route);
* `Media/Tex_Extra` is the other working route and is now confirmed twice (CCU's `HGBB_ICON` in a rich
  label, 2026-12-02, and the correction above: the "candidate, untested" line there is now tested);
* if a cell draws nothing while the animation's `rect` metrics are correct, suspect the texture wrapper
  before the label — see [rich-text-cells.md](rich-text-cells.md).

## `hotspot = 0,0` is replaced by the rect centre [game, 2026-11-29]

The 2026-11-29 scan found no `0,0` among 2254 `hotspot` entries in `Media/Tex/*.res`. In the play test,
an `Animation` with `rect = 0,0,1060,338` and `hotspot = 0,0` drew shifted by exactly `(-530,-169)`,
half its size. The observed behaviour is therefore "the hotspot defaults to the rect centre"; *where* that happens -
the `.res` parser filling the field, or `Gfx_QuadRenderEx` treating a zero hotspot as centred - is not pinned down,
only the effect. Declare a real hotspot (the centre is the vanilla convention) and remember that `Gfx_QuadRenderEx`
(`0x140172aa0`) places the **hotspot**, not the top-left corner.

## Resource getters [code]
Looked up by resource type through `ResManager_FindRecord` `0x140178950` (stock enum: `RES_TEXTURE` 2, `EFFECT` 3, `TARGET` 6, `SPRITE` 7, `ANIMATION` 8, `FONT` 9, `DISTORT` 11); each calls virtual `Get` (slot 1) on the found `ResDesc`.

| Address | Type | Role |
|---|---|---|
| `0x140170230` | 8 | `GetAnimation(manager, name)` (Ghidra name `loadMediaByName?`) |
| `0x1401703e0` | 9 | `GetFont` |
| `0x140170270` | 0xb (11) | `GetDistort?` |
| `0x1401702b0` | 3 | `GetEffect`; falls back to loading a file through HGE slot `+0x138`; returns the effect handle |
| `0x140170420` | 2 | `GetTexture`; parses a mipmap suffix, falls back to HGE `Texture_Load` slot `+0x310` |

A `GetSprite` (type 7) wrapper was **not found**; the game seems to use Animations for everything. The manager is the global `Media.res` `0x143a119e8`.

## Sprite object layout (the game's modified `hgeSprite`) [code]
| What | Where |
|---|---|
| quad: 4 vertices, stride `0x58` | start of the object |
| vertex colour | `+0x18` of each vertex (`SetColor` `0x140172ae0`: all four when index is -1, writes `+0x18`, `+0x70`, `+0xc8`, `+0x120`; else `index*0x58+0x18`) |
| blend | `+0x168`, 32-bit flags (also set by `hgeFont::SetBlendMode`) — see [sprite blend flags](sprite-blend-byte.md) |
| width / height | `+0x188` / `+0x18c` |
| hotspot x / y | `+0x198` / `+0x19c` |

Drawing:
* `Render(sprite, x, y)` is `0x1401725c0`: fills the four vertices from hotspot and size, then calls HGE vtable `+0x2e0` (`Gfx_RenderQuad`) on `newValidHGE` `0x1439e8670`.
* `RenderEx(sprite, x, y, rot, hscale, vscale)` is `0x140172aa0`: a sinf/cosf helper, then the same `+0x2e0` call. The decompiler lost its parameters; they are as in the stock helper [guess].
* Animations are shared objects: save and restore the vertex colour if you tint.

## Depth fields: `Body.z` and sprite `+0x64` [code+game, 2026-12-03]

The engine's `Sprite` node (the `Sprite` class, 0x1a8 bytes, that `Body_AddSprite` appends to a body's sprite vector) carries three floats that the quad layout above does not show: position `+0x58` / `+0x5c`, an offset divisor at `+0x64`, and scale `+0x68` / `+0x6c`. `Sprite_InitDefaultFields` `0x1402dfc60` (formerly `createSprite?`) initialises them, writing `1.0` to `+0x64` at `0x1402dfca3` and to `+0x68` / `+0x6c`. These are fields of the `Sprite` node, not of the HGE sprite in the table above: a quad at the start of the node would overlap the node's name at `+0x90`.

`+0x64` has one reader in defined code, `Sprite_PrepareRenderQuad` `0x1402e02c0`. It divides the sprite's base offset by `+0x64` around the pivot `0x14801fd10` / `0x14801fd14` (`0x1402e04b8` to `0x1402e0511`) and skips the division when the value is `1.0`. That moves this one sprite quad and nothing else. The body's render position, pick box, mesh, text and children ignore it.

That is enough for painted scenery, and the supplies room's art layers keep their depth in `+0x64`:

| Sprite | `+0x64` | Sprite position |
|---|---|---|
| `supplies_back2` | 2.6 | `(-1000, 0)` |
| `supplies_back2` | 2.2 | `(-100, 0)` |
| `supplies_back` | 1.8 | `(-50, -50)` |
| `supplies_mid` | 1.4 | `(600, 0)` |
| `supplies_front` | 1.0 | `(0, 0)` |

An **interactive** element must not use `+0x64`. It puts the layer value in `Body.z` (`+0x90c`), which the room transform and the pick both read, and compensates twice. The sprite scale is multiplied by the layer value, because the draw divides the body scale by the depth. The pick rect becomes `pixels / (7 * z)` when `scalable = 0`. With `+0x64` the picture moved but the hit box did not (CCU v0.2.63, in game). With `Body.z = 1.8` and both compensations, the HGBB crate icon sits on the 1.8 layer and stays there while the room pans (CCU v0.2.67, in game).

The native ammo panels do the same. `Gui_BuildBuyAmmoPanel` `0x1401cc2a0` writes the sprite scale and `Body.z` together (`0x1401cc3cf` / `0x1401cc3d4` and `0x1401cc47c`) and never touches `+0x64`. A mod log that prints "native parallax = 1.0" has read the untouched `+0x64` default.

Formulas, addresses and the readings that are still unverified are in [Depth and the room's art layers](../docs/findings/engine/supplies-room-hover-tooltip.md#depth-and-the-rooms-art-layers).

## Sprite drawing confirmed [game, 2026-10-14]
The probe's sprite test **draws**: `GetAnimation("shpwrk_slide")` (`0x140170230`) returned a non-null object and `RenderEx` (`0x140172aa0`) with scale 0.3 and a centre hotspot, called from the editor label-pass hook `0x140303fb4`, put it on screen. The user confirmed it from screenshot `20261014133349_1.jpg`: at frame `(1300,980)` it is **hidden behind the editor's palette buttons** (bottom bar, frame y about 990-1100), with fragments of the sprite and of its label text visible in the gaps between the buttons. Draw order: the **label pass is drawn under the palette buttons**, which are drawn afterwards. Probe v1.2 moves the test to `(1500,700)` for a clean look.
The editor screen itself (palette of 14 category buttons, SAVE/LOAD / RESET / TEST at the top left, the `DOCK A` watermark, the stats panel, the TEST panel) uses the same `Animation` resources; their names are unknown (see `Editor1.res`, `Desk1.res`).

## Unknowns
* Parameter types of `RenderEx`: it draws with `(sprite, x, y, rot, hscale, vscale)` as in the stock helper (works), but the decompiler still lost them.
* Names of the Animations behind the editor palette, panels and buttons.
* Whether a type-7 sprite getter exists anywhere.
* What `0x140172ee0` does (called around glyph rendering with `(sprite, char, -1)`).
* Animations with more than one frame: `frames` and how `hgeAnimation` advances them.

## Live-test recipe
1. Done (Run 2): the sprite draws. Next, check the v1.2 position `(1500,700)` for an unobstructed look.
2. Draw a few small Animations (`Desk1`, `Mapmode7`) in a gallery with their names to document what each looks like.
3. Try tinting through `0x140172ae0` and restoring afterwards.
