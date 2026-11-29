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

## `Media/Tex` PNGs are slices of one 4096 x 4096 texture array [code+file+game, 2026-11-29]

`Init_HGE` (`0x1401ad080`) creates the media manager, parses `Media/media.res` and its includes, then calls
`Texture_LoadAllFromFolder` (`0x140170e30`) with `Media_res` (`0x143a119e8`), the folder string `Media/Tex`
(`0x14036aeb8`) and the D3D engine (`0x143a13950`). That is the **only** call site of that function (one xref to
the folder string), and it enumerates **`Media/Tex/*.png`** (non-recursive), parses each name's trailing integer
with `atoi` and registers it in the media map as a slice index:

* every `Media/Tex/*.png` is **4096 x 4096** (42 of 42 checked 2026-11-29, ours included), and the array's slice
  size is 4096 x 4096 **because it is a constant**: `TextureArray_GetFixedDimension` (`0x140170b80`) returns
  `4096.0f` (`0x45800000`) from *both* the width and the height slot of the `TextureArray` vtable
  (`0x140366628`, class COL `0x14037e898`). A smaller image put in that folder is therefore **resampled into a
  4096² box**;
* per PNG the scan allocates a **0x28-byte slice wrapper**: owner texture `+0x08`, slice count `+0x20`,
  slice index `+0x24`, and `+0x10 = 1` marks "this is an array slice";
* `ShaderDefault_EmitVerticesA` (`0x14008ce70`) reads `+0x10` and then uses `*(int*)(texture + 0x24) + 0.5` as the
  vertex's third coordinate - `index + 0.5`, the slice-centre texel coordinate of `Texture2D _base[32]`
  (`Shaders/Default_ps.hlsl`), not a mip level. A texture with no array membership gets `0.5`, i.e. slice 0;
* a sprite built from such a slice reports the **array's** size to `Gfx_GetTextureWidth/Height` (`0x14016cd30` /
  `0x14016cd10`) - `hf-dynamic-hud` logged `texture size used 4096x4096` for its 1060 x 338 art, and the
  `TextureArray` getters return the same 4096 constant, so the size is the slice's, never the file's.

**Correction (2026-11-29, review of this section):** the original wording said that scan "stores the image as a
slice of one texture array". It does not - `Texture_LoadAllFromFolder` creates no texture and calls no D3D or
D3DX function at all (callees: `FindFirstFileA`/`FindNextFileA`, `atoi`, the string helpers, an RB-tree insert, a
vector resize, `New`, `memcmp`/`memcpy`/`memmove`); it only builds the name -> index table and the 0x28-byte
wrapper. The texture itself, its array membership and the resample into 4096² are the media/URTexture path:
`Media_EnsureTexture` (`0x140179460`), `URTexture_EnsureCreated` (`0x140170420`),
`URTexture_ParseResourceBlock` (`0x14017b380`), `D3DX11CreateTextureFromMemory` (`0x140333f99`),
`TextureSingle_CreateFromMemory` (`0x1400852b0`).

Consequence for a mod that ships its own art: an `Animation` whose `rect` is written in *art* pixels is turned into
UV `rect / 4096`, so a 1060 x 338 PNG dropped in as `Media/Tex/<name>.png` drew as a **~4x magnified crop of its own
top-left corner** (`hf-dynamic-hud` v1.1.0, two play builds, 2026-11-29). One working recipe and one candidate:

* **ship the art as a 4096² canvas with the picture at 1:1 in the top-left corner** - this is what
  `hf-dynamic-hud` 1.1.0+ does (`art/build_atlas.ps1`); the resample is then a no-op and `rect = 0,0,<w>,<h>` is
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

## `hotspot = 0,0` is replaced by the rect centre [game, 2026-11-29]

No vanilla `.res` uses a zero hotspot (2254 `hotspot` lines checked across `Media/Tex/*.res` on 2026-11-29, zero
with `0,0`), and an `Animation` with `rect = 0,0,1060,338` and `hotspot = 0,0` drew shifted by exactly `(-530,-169)`,
half its size. The observed behaviour is therefore "the hotspot defaults to the rect centre"; *where* that happens -
the `.res` parser filling the field, or `Gfx_QuadRenderEx` treating a zero hotspot as centred - is not pinned down,
only the effect. Declare a real hotspot (the centre is the vanilla convention) and remember that `Gfx_QuadRenderEx`
(`0x140172aa0`) places the **hotspot**, not the top-left corner.

## Resource getters [code]
Looked up by resource type through `CopyNameIntoMedia_` `0x140178950` (stock enum: `RES_TEXTURE` 2, `EFFECT` 3, `TARGET` 6, `SPRITE` 7, `ANIMATION` 8, `FONT` 9, `DISTORT` 11); each calls virtual `Get` (slot 1) on the found `ResDesc`.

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
| blend | `+0x168` (set by `hgeFont::SetBlendMode`) |
| width / height | `+0x188` / `+0x18c` |
| hotspot x / y | `+0x198` / `+0x19c` |

Drawing:
* `Render(sprite, x, y)` is `0x1401725c0`: fills the four vertices from hotspot and size, then calls HGE vtable `+0x2e0` (`Gfx_RenderQuad`) on `newValidHGE` `0x1439e8670`.
* `RenderEx(sprite, x, y, rot, hscale, vscale)` is `0x140172aa0`: a sinf/cosf helper, then the same `+0x2e0` call. The decompiler lost its parameters; they are as in the stock helper [guess].
* Animations are shared objects: save and restore the vertex colour if you tint.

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
