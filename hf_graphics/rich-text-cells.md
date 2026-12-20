# Rich-text cells: the `Gui.str` label format and the inline `{animation=}` quad

[Index](README.md) · [Native GUI cookbook](native-gui.md) · [Calling guide](calling-guide.md) · [Images and sprites](images-and-sprites.md) · [Fonts](fonts.md) · [GUI button states](gui-button-states.md)

Steam 1.163, image base `0x140000000`. Read in Ghidra on 2026-12-13/14 while tracking down a
dynamically built button whose inline animation drew nothing. **Verified in play 2026-12-14**: the
whole chain below draws an 80 x 54 animation cell in an 80 x 54 box, in a hand-built `Gui`, on the
strategic-map cargo panel (`hf_cargo` v0.1.15/v0.1.16).

Short version: `Gui.str` (`+0xd08`) is **not** a string of characters that a glyph renderer walks.
It is a byte stream of *directives* and *cells*, written by `Gui_LayoutText` and consumed by
`Text_DrawRichLabel` → `Text_ProcessTildeDirectives`. An inline image is a **cell**: a 4-byte record
carrying an index into a per-element vector of animation objects, and the cell's quad is submitted
by the directive parser itself, not by the glyph loop. There is no texture check anywhere on that
path, so a cell with a bad or empty texture is submitted and simply produces no pixels.

## 1. `Gui_LayoutText` writes the stream

`Gui_LayoutText 0x1401636d0` (GUI vtable `+0x2d8`) takes `(gui, EscadraName *markup)` and **owns the
string it is given** (it tidies/frees it), which is why native callers pass a `CopyEscadraName`
temporary [code].

Order of operations [code]:

1. If the markup is empty → free it, return. Otherwise clear `+0xd18` (= string length) and write
   `str[0] = 0`.
2. Empty the element's vectors without freeing: `[+0xd30] = [+0xd28]` (cell-image vector),
   `Link_ClearVector(+0xd40)`, `[+0xd60] = [+0xd58]` (font list).
3. `Font_SetupByName(fontname(+0xd88), 1.0f /*scale*/, 2 /*glyph param*/, 0 /*colour*/)`; **if it
   returns null the function tidies the markup and returns 0**, leaving the element with an empty
   label. Nothing else is written. This is the "laid out but blank" failure mode.
4. Append the 10-byte header (below).
5. `DAT_1439e7fd0 = length - 8` — the offset (2) where the header's width field is patched later.
6. `+0xd78 = 0`, then walk the markup byte by byte through
   `Text_ProcessAtDirectives 0x1401626e0`: a plain byte is appended to `str` and `+0xd78` is
   incremented; a `{key=value}` goes to the directive virtual (GUI vtable `+0x2e0` = `0x140164180`),
   which appends whatever bytes the key wants (the animation branch below appends 4).
7. If no content was produced (`DAT_1439e7fdc == 0`) the label is cleared to `""`.
8. Patch the header: `str[2] = width>>8`, `str[3] = width`, `str[4] = (char)ascent`,
   `str[5] = (char)align`, `str[7] = (char)tab width`, `str[8] = '}'`, `str[9] = 0`
   (at `0x140164000`-`0x14016401e`, after the loop).
9. Write the metrics: `+0xd74 = height` (`DAT_1439e7fac`), `+0xd70 = max width` (`DAT_1439e7fb4`),
   `+0xd7c = +0xd78` (**glyph count**, not cell count).

## 2. The 10-byte header

Appended literally, in this order, before any markup is parsed [code]:

```text
idx  byte  meaning after the patch
 0   7e    '~'   -> header directive id 1
 1   01    1
 2   48    width >> 8          (patched; 'H' before)
 3   4c    width & 0xff        (patched; 'L' before)
 4   4f    (char)ascent        (patched; 'O' before)  = (char)DAT_1439e7fb8
 5   41    (char)align         (patched; 'A' before)  = (char)align(+0xdb4)
 6   00    never patched, always 0
 7   53    (char)tab width     (patched; 'S' before)  = (char)DAT_1439e7fd4
 8   7d    '}'  0x7d*256 = 32000 = the reader's bias constant
 9   00    0
```

The `'}'` is not decoration: `Text_ProcessTildeDirectives` case 1 (the header directive) and the
reader's header decode both compute `byte8*256 - 32000 + byte9`, so 0x7d*256 - 32000 = 0 means
"no per-line offset". (Case 0x11 is the tab-stop directive.)

The reader also reads the header **directly** (not through the directive parser) at
`Text_DrawRichLabel` entry: it sets the starting pen x from `align` (`0` = centred on the measured
width, `1` = right, `2` = left), the ascent from byte 4 + byte 6, and the tab state from bytes 7-9.

## 3. The cells: `~ 09 <index>>8> <index&0xff>`

`{animation=NAME}` is handled inside the directive virtual `0x140164180`
[code, `0x140164fa6`-`0x1401650df`]:

```asm
0x140164fb2  CMP  R12,9                    ; key length must be 9
0x140164fbf  LEA  RDX,[0x140363758]        ; "animation"
0x140164fc6  CALL 0x14033659a              ; key compare
0x140164fe0  MOV  RCX,[0x143a119e8]        ; Media_res
0x140164fe7  CALL 0x140170230              ; ResManager_GetAnimation(media, name)
0x140164ff7  JZ   0x140165821              ; null -> the directive bails (no bytes appended)
0x140164ffd  CALL 0x14016cf50              ; hgeAnimation_Restart(handle)
0x140165005  LEA  RCX,[R14+0xd28]          ; the element's image vector
0x140165013  MOV  RDX,[RCX+8]; SUB; SAR RDI,3   ; EDI = (end-begin)/8 = this cell's index
0x140165020  MOV  [RDX],RBX; ADD qword [RCX+8],8 ; *end = handle; end += 8 (grow at 0x14016502f)
0x1401650c9  ADD  [0x1439e7f9c],ECX        ; pen x += (int)(extentX * 0.5)  (cell advance)
0x1401650cf  MOV  DL,0x7e                  ; append '~'
0x1401650dd  MOV  DL,0x09                  ; append 9, then the shared emit
0x140164f77  MOV  EDX,EDI / SHR EDX,8      ; hi byte
0x140164f88  MOVZX EDX,DIL                 ; lo byte
0x140164f98  MOV  byte [0x1439e7fdc],1     ; "this label has content"
```

So a cell is `7e 09 hi lo`, **big-endian 16-bit index into `gui+0xd28`**, taken **before** the push
(so the first cell in a fresh label is index 0). The same emit path is reached by a second directive
that writes id **8** (`MOV DL,0x8` at `0x140164f69`); 8 and 9 mean "static image" and "animation"
in the reader and share everything else.

Cell metrics come from the animation object, not from the art file: width `+0x188`, height `+0x18c`,
hotspot y `+0x19c`, plus the font's line height `+0x1008` [code, `0x140165034`-`0x1401650dd`].
**Those numbers are also layout inputs**: the width becomes the label's `+0xd70` and the height splits
into the cell's ascent/descent, so a wrong `rect` in an `Animation` block moves and scales the whole
label. See §7.

## 4. `Text_DrawRichLabel`: entry state and the byte walk

`Text_DrawRichLabel 0x140169420` is called by exactly three functions [code, xrefs]:

| caller | call site | why |
|---|---|---|
| `Gui_Draw 0x140166420` (GUI vtable `+0x238`) | `0x14016727f` | the normal element draw |
| `Panel_Draw 0x140167310` (Panel vtable `+0x238`) | `0x1401675ab` | panel subclasses: caption + label |
| `Body_UpdateShellTrajectory 0x140167610` | `0x140167bd2` | unrelated (shell text) |

Entry [code]:

- Bail if `+0xd18 == 0`.
- Label scale `XMM6` = `scalable(+0x91d) ? +0x988 * +0x980 : +0x920`. `g_textScale = XMM6 * fontScale(+0xda8)`.
- Alpha `A = clamp(computedOpacity(+0x98c) * 255)`.
- `Font_SetupByName(fontname(+0xd88), fontScale, fontBlend(+0xdac), A<<24 | 0x00ffffff)`; bail if
  null. The font handle lands in the global `DAT_1439e7fa0`.
- `_DAT_1439e8010/_14 = *(float2 *)param_2` — the label origin (screen coordinates).
- Reset every layout global (`DAT_1439e7f9c`..`DAT_1439e7fe0`, plus `g_textRenderScale = param_3`
  and `g_textBaseScale = 1.0`).
- Decode the header, set the pen x from `align`.
- Loop `index = 10 .. +0xd18`, calling `Text_ProcessTildeDirectives(gui, &str, &index)` per byte.

`Text_ProcessTildeDirectives 0x140161ae0` returns 0 unless the current byte is `~`. The caller then
draws the byte as a glyph:

```c
quad = *(GfxQuad **)(DAT_1439e7fa0 + 8 + byte*8);       /* font->sprites[byte] */
if (quad) {
    x = (int)(DAT_1439e7f9c + _DAT_1439e8010 + glyphAdvance);
    y = (int)(DAT_1439e7fa8 + _DAT_1439e8014 [+ renderScale correction]);
    if (colourOverride(+0xd84) != 0) Gfx_QuadSetColour(quad, (A<<24)|(+0xd84 & 0xffffff), -1);
    quad->+0x16c = ambient(+0xa14);
    Gfx_QuadRenderEx(quad, x, y, g_rotation, g_textRenderScale * g_textScale, 0.0);
}
```

The glyph loop keeps a **budget**: `iVar18 = +0xd7c + 1`, decremented **only when a glyph quad is
submitted**, and the loop returns as soon as it hits 0. `+0xd7c` is the number of glyph characters
the layout appended, so the budget is `glyphs + 1`. Consequences:

* **Cells do not consume the budget** (they are drawn inside the directive function and never touch
  `iVar18`), so a label may contain any number of `{animation=}` cells.
* The `+1` spare means a label whose `+0xd7c` is stale or 0 still draws its first glyph — and only
  its first. **A `Gui.str` written without a layout (or after a failed one) draws one glyph**, which
  looks like "the text is truncated after the first letter".

## 5. The directive language (byte level)

All of these are reached only through `~`; the `{key=value}` names are produced by
`Text_ProcessAtDirectives 0x1401626e0`, which appends the bytes [code, `0x140161ae0` switch]:

| id | bytes consumed | effect |
|---|---|---|
| `1` | `~ 1` + 8 | the header, normally at offset 0 (width, ascent, align, tab, bias) |
| `2` | `~ 2` | `lineOffset += 10` |
| `3` | `~ 3` | `lineOffset = 0` |
| `6` | `~ 6 b` | `g_textBaseScale = b / 100.0` (scales cells and glyph quads, not advances) |
| `7` | `~ 7 b` | rotation accumulator `DAT_1439e7fcc = b / 100.0` (radians), added to the element angle for cells |
| `8` | `~ 8 hi lo` | **static image cell**: look up `+0xd28[BE16]`, draw, advance pen x by `extentX*base` |
| `9` | `~ 9 hi lo` | **animation cell**: same, plus `hgeAnimation_Update` when `g_textRenderScale == 1.0` and `angle = rotation + element->angle` |
| `0xa` | `~ a b` | font switch: `DAT_1439e7fa0 = fontList(+0xd58)[b (+1 when renderScale != 1.0)]` |
| `0xb` | `~ b n` | `g_textScale = (n / 10.0) * element scale` |
| `0xc` | `~ c a r g b` | `Font_SetColor(font, ((r + a*256)*256 + g)*256 + b)` |
| `0xd` | `~ d b` | `Font_SetGlyphParam(font, b ? 0 : 2)` (note the inversion) |
| `0xe` | `~ e hi lo` | place a **body** at the cell: `linkVector(+0xd40)[BE16]` (stride 0x18, object at `+0x8`), repositioned with `Body_UnprojectPointFromScreen` + `safeSetBodyPosition` |
| `0x11` | `~ 11 b` | pen x += `b - previousTabStop` |

## 6. The cell's inputs, and which of them can be zero

From the element [code, `0x140162190`-`0x140162290`]:

| field | use | written by |
|---|---|---|
| `+0xd28` / `+0xd30` | image vector begin / end | `Gui_LayoutText` (empties, then pushes per cell) |
| `+0xd18` / `+0xd20` | label length / capacity | `Gui_LayoutText` |
| `+0x91d`, `+0x920` or `+0x988*+0x980` | label scale | build / `Body_UpdateRenderTransform` |
| `+0x98c` | **quad alpha** (`clamp(*255)`) | `Body_UpdateRenderTransform`, every frame |
| `+0xd88`, `+0xda8`, `+0xdac` | font name, font scale, font **glyph param** | build; `+0xdac` is written by **nothing** (see [native-gui.md](native-gui.md)) |
| `+0xd70` | label width (align 0 centres on it) | `Gui_LayoutText` |
| `+0xd7c` | glyph budget | `Gui_LayoutText` |
| `+0xd84` | glyph colour override (0 = white) | nothing; also unwritten natively |
| **`+0xa14` ambient** | **quad scale** (`g_textRenderScale`) | `Body_ConfigureGuiShell` sets 1.0 |
| `+0x138`, `+0x95c/+0x960` | element angle, projected screen position | `Body_UpdateRenderTransform` |

From the animation object: `+0x188` extentX, `+0x18c` extentY, `+0x198/+0x19c` hotspot,
`+0x160` texture, `+0x168` blend flags, `+0x118` colour (see [images-and-sprites.md](images-and-sprites.md)).

Two of these are the ones that bite:

* **`ambient` is the cell's scale** (`Gui_Draw` passes `body->ambient` as the third argument;
  `g_textRenderScale = param_3`; the submit is `base * renderScale`). `ambient == 0` makes the rich
  label invisible while the plain `Gui.text` path keeps drawing — the classic "text shows, the label
  does not". Non-1.0 values are asymmetric: a **glyph's** advance is multiplied by `renderScale`, but
  a **cell's** advance is `extentX * g_textBaseScale` only, so cells keep their 1.0 spacing while
  their quads grow and drift into their neighbours. `hgeAnimation_Update` is also gated on
  `g_textRenderScale == 1.0`, so any other ambient freezes cell animation playback.
* **`+0x98c` is the only alpha** for an animation cell: the reader always sets
  `Gfx_QuadSetColour(quad, A<<24 | 0xffffff)`, so `+0xd84` and `fontcolor` do not tint cells.

The submit itself is `Gfx_QuadRenderEx 0x140172aa0` = `Gfx_QuadSetGeometry(quad,x,y,angle,h,v)` +
HGE vtable `+0x2e0` = `Gfx_SubmitQuadA 0x140085f40` = `Render_SetBlendState(hge, quad+0x168)` +
`EmitVerticesA`. **There is no null-texture check and no skip** on that path [code]: a cell with an
unusable texture is still submitted and yields nothing, which is exactly what "no art, not even a
black rectangle" looks like.

## 7. The cell is a layout input: a wrong `rect` moves and resizes the whole label

Because the cell's width goes into `+0xd70` and its height into the ascent/descent split, an
`Animation` block whose `rect` is wrong does not merely draw the wrong pixels:

* `align = 0` starts the label at `-(+0xd70)/2`, so a cell that is `W` wide instead of 80 shifts
  everything by `(W - 80)/2` to the left;
* the cell's own vertical origin moves up by about `(H - hotspotY) - (54 - 27)`;
* the quad is drawn `H/54` times too tall.

Observed in play 2026-12-14 (`hf_cargo`): one state block carried `rect = 3933,4041,800,540` /
`hotspot = 400,270` instead of `80,54` / `40,27`. The label measured `800x540` and the art appeared
~360 px left and ~243 px up, ten times too large, while idle and hover (`80x54`) were correct. The
build's own `measured WxH` log line is the fastest way to catch it. **Always check the measured label
size before looking at the renderer.**

## 8. Why a mod owns the state art

The engine's own state swaps (`Gui_OnHoverEnter` → `backnameFocus`, `Gui_StartElementDrag` →
`backnameUse`, the restore path → `backname`) only call `Gui_ResolveMediaName`, which stores a
*state mesh* (`mediaHandle +0xb78`, drawn by vtable `+0x2c8` = `TextGrid_LayoutProjected`) — see
[gui-button-states.md](gui-button-states.md). An `Animation` per state is not a native backname type.

The proven recipe (in play, `hf_cargo` v0.1.15/v0.1.16) is to detour `Gui_ResolveMediaName
0x14016bc70` for the element, and on a resolve of one of *our* names call `Gui_LayoutText` again with
`{animation=<requested name>}`, returning handled so the original lookup never stores a mesh. That
gives full-art hover/press states from a single element, and the same detour is the natural place to
play the switch sounds (see [the sound page](../docs/sound.md#the-games-own-gui-switch-sounds-code-2026-12-14)).

## 9. Failure checklist

| symptom | check |
|---|---|
| label laid out but nothing drawn | `+0xd18` (length) != 0; `ambient (+0xa14)` == 1.0; `+0x91d` scalable and `+0x920` scale |
| text truncated after one glyph | `+0xd7c` is 0 or stale (a `Gui.str` written without `Gui_LayoutText`) |
| art at the wrong place / wrong size | the `Animation`'s `rect`, then `+0xd70`/`+0xd74` (the measured label size) |
| cell draws nothing, metrics correct | the animation object's texture: `+0x160`, and the atlas (`Media/Tex` slice names, [images-and-sprites.md](images-and-sprites.md)) |
| plain `Gui.text` visible but the label not | `ambient`, `+0x920`; and note the label is only drawn by `Gui_Draw`/`Panel_Draw` — a subtree that is not reached by the marker pass never draws either |
| layout returns 0 | the font name does not resolve (`Font_SetupByName`), see [fonts.md](fonts.md) |

## 10. Open

* Header byte 6 is never patched and is always 0; the reader adds it to the ascent (`byte4 + byte6`),
  so its original meaning (probably a second ascent/line-gap component) is unread.
* `+0xd84` (glyph colour override) is read but never written by any native constructor; who sets it in
  the vanilla UI is unknown.
* The `{key=value}` → byte mapping of `Text_ProcessAtDirectives 0x1401626e0` is only partly read
  (`font`, `color`, `align`, `animation` are known); `~0xe`'s placement of a *body* inside a label is
  read but not exercised.
* `g_textBaseScale` (`~6`) and `g_textScale` (`~0xb`) both scale quads; only a `~6` label was ever
  seen in vanilla markup, so the interaction of the two is untested.

## Verified against

`hf_cargo` v0.1.15 (art) and v0.1.16 (switch sounds), Steam 1.163, test install; log line
`reset button art 'cargo_refresh_reset_click_eng' (label 14 chars, measured 80x54)` and the
`label 14 chars hex '7e010050150000007d007e090000'` dump. Previous page:
[gui-button-states.md](gui-button-states.md); next: [images-and-sprites.md](images-and-sprites.md).
