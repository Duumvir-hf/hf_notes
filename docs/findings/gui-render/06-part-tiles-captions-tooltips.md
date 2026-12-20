# Part tiles, localized captions and the stuck part-info card (1.163)

[All findings](../README.md) · [GUI render index](README.md) · [Element pass reference](05-gui-render-element-pass.md) ·
[Fonts](../../../hf_graphics/fonts.md) · [Native GUI cookbook](../../../hf_graphics/native-gui.md) ·
[Supplies-room hover/tooltip](../engine/supplies-room-hover-tooltip.md) · [GUI shell initializer](../engine/gui-shell-initializer-frame.md)

Written 2026-12-14 from `hf_cargo` v0.1.18 (`hf_cargo/src/badges.rs`, `reset.rs`, `panel.rs`) and read-only
Ghidra on `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. The badge name/count layout is
**not yet play-checked**; everything marked `[code]` is from the listing, `[measured]` from the test
install's files, `[game]` from the author's screenshots.

This answers three practical questions that the map-GUI pages left open:

1. How the stock cargo/shop **part tile** (caption above, icon, amount bottom-left) is drawn.
2. How **localized (Cyrillic) captions** are encoded, and why they must not be treated as UTF-8.
3. Why a part's **overview card can stay on screen forever** after a click, and the rule that avoids it.

## 1. The stock part tile is `Gui_RenderElementPass`'s `INV_SLOT` branch

The stock tile's caption and amount are not drawn by `Gui_Draw`'s own text paths. `Gui_Draw`'s
tail calls GUI vtable `+0x350`
(`Gui_DrawElement 0x14012e7e0` -> `Gui_RenderElementPass 0x14014f370`), which dispatches on the
element's **identifier** (`EscadraName` at `+0xa40`, length `+0xa50`) and runs one hand-written body
per known name. `INV_SLOT` (8 chars) is one of them
([row 3 of the dispatch table](05-gui-render-element-pass.md#3-branch-table)):

```text
0x14014fc76  CMP R12, 8                       ; identifier length
0x14014fc7a  JNZ 0x14015038e                  ; not INV_SLOT -> next handler
0x14014fc83  LEA RDX,[0x1403639f0]            ; "INV_SLOT"
0x14014fc8a  CALL 0x14033659a                 ; memcmp(identifier, "INV_SLOT", 8)
0x14014fc91  JNZ 0x14015038e
```

What the body needs, in the order it reads them `[code]`:

| Input | Where | Note |
|---|---|---|
| parent/master | element `+0x88` | must be non-null or the body exits (`0x14014fcd0`) |
| the item body | element `+0xbc0` | must be non-null (`0x14014fcd9`); this is the part the tile describes |
| font | element `+0xd88` name, `+0xda8` scale, `+0xdac` glyph param | `Font_SetupByName 0x1401a8710` at `0x14014fcc8`; a null result exits |
| opacity | element `+0x98c` (computed) | `*255` into the text alpha (`0x14014fcf4`, constant `0x140354888`) |
| screen position | element `+0x95c` / `+0x960` | the cached projected pair, not the authored `+0x128/+0x12c` |
| caption key | item `+0x190` (`m_oid`) | if the custom-name length at item `+0x408` is non-zero, the custom name at `+0x3f8` is used instead (`0x14014fd13`) |
| caption | `Gui_LookupStringByKey(dst, key)` `0x1401ae090` | result is the item's localized name (§3) |
| caption gate | item `+0x7ad` | non-zero skips the caption entirely (`0x14014fdcd`) |
| amount | item `+0x7a8` (`m_count`) | skipped when `>= 0x7fffffff`, and when the stock flag item `+0x7a4` is 0 **and** the count `<= 1` (`0x140150246`-`0x140150264`) |
| amount text | `Text_RightPadInteger(dst, count)` `0x1402692d0` | then `Font_SetColor 0x14016f120` + `Text_DrawRotatedLabel 0x14016eb40` |

The caption is drawn with `Text_DrawRotatedLabel(font, x, y, align, text, 0, 0, shadow, angle)`
(`0x14016eb40`): up to two lines, positions derived from the element's cached screen position and
box extents (the branch uses `+0x2e`/`-0x2b`/`-0x30` style constants around `XMM7/XMM8`), shadow
from `XMM6`. The amount is drawn in the same way at the tile's bottom-left. `String_Tidy
0x140006d70` releases the temporary caption afterwards; the branch is one of the three flows that
exit to `0x140157438` instead of `0x14015743d`.

Consequence: the tile look is **content of an `INV_SLOT` element**, not a property of a part row.
An element with an unknown identifier gets nothing from this pass, however many part fields it
carries. `Inventory_BuildPanel 0x14016ade0` builds the shipworks warehouse slots as `INV_SLOT`
elements, and `GUI_ClickFunc` resolves a click on such a tile through the tile's `+0xbc0` (e.g.
`0x14012f497`, `0x1401305e6`). The cargo panel's tiles match this branch's output exactly (localized
caption from the linked part, count gated by its stock flag), but the list that creates the cargo
slots was not read `[guess]`.

## 2. Reproducing the tile by hand

A mod element cannot simply be named `INV_SLOT` and expect the branch: the branch also draws the
caption and the amount itself, so a lookalike built from three ordinary elements is easier to
control (this is what `hf_cargo/src/badges.rs` does):

```text
HF_CARGO_Q0N   caption  : rich label, flash_large_shadow, Body.scale 0.62, `@` line break
HF_CARGO_Q0    icon     : {animation=<Stats.m_icon_name>} cell, box = the animation's size (98x98)
HF_CARGO_Q0C   amount   : rich label, flash_large_shadow, Body.scale 0.72, bottom-left of the icon
```

Scaling facts that decide this layout `[code]`:

* A **text-only** rich label is scaled by `Text_DrawRichLabel`'s `fVar28` = `Body.scale.x`
  (`+0x920`) and the font scale (`+0xda8`): `g_textScale = scale.x * fontScale`. The horizontal
  alignment offset is `-labelWidth(+0xd70) * 0.5 * scale.x`, so glyph scale and centring use the
  same factor. For small tile text keep `fontScale = 1.0` and shrink `scale` — mixing the two
  breaks centring.
* An **`{animation=}` cell** is drawn at the animation's own `extentX/extentY` (`+0x188/+0x18c`)
  with `g_textBaseScale` = 1.0; `+0x920` positions the label but does **not** resize the cell
  ([RICHLABEL cell contract](../../../../hf_cargo/docs/RICHLABEL_ANIMATION_CELL.md) §3). Size the
  element's box to the animation, not the other way round.
* The label's vertical origin for `gui == 1, scalable == 0` is the box top
  (`screen.y - rect_height(+0x21c)/2`), so a text label starts at the top of its box and a two-line
  caption needs the box height to cover both lines.

`flash_large_shadow` is the stock tile caption font family (also used by the inventory panel);
`flash_large`/`flash_large_shadow` cells are 13 px tall with 4-14 px advances `[measured]`.

## 3. Localized captions are CP1251 single-byte glyph codes, not UTF-8

`Gui_LookupStringByKey 0x1401ae090` (`Gui_LookupStringByKey(dst EscadraName*, key char*)`): hashes
the key with FNV-1a, finds the node in the global key->string map (`0x143a1c3b8` buckets,
`0x143a1c3d0` mask, value `EscadraName` at node `+0x30`), copies it with `CopyEscadraName`, and
returns an emptied name on a miss. For a part tile the key is the item's `m_oid` (§1). Free the
result with `String_Tidy 0x140006d70` (frees the heap buffer when `+0x18 > 0xf`, then resets the
SSO state).

The bytes it returns are **single-byte font glyph codes** (CP1251 for Cyrillic), and that is what
`Text_DrawRotatedLabel` and `Text_DrawRichLabel` consume: both walk the string byte by byte and use
the byte as a glyph index. Never `from_utf8` these strings and never re-encode them as UTF-8 — a
Cyrillic letter is **one** byte here, not two.

Evidence:

* The 53 full-layout `.fnt` fonts declare either 256 codes (10 fonts) or 224 codes covering
  `0x20..0xFF` (42 fonts), plus `B52_26` with 223; each has **64 non-empty Cyrillic glyphs at
  `0xC0..0xFF`** (measured 2026-12-14 on `flash_large`, `flash_large_shadow`, `dinpro_14_reg`,
  `fixed_16`, `vcr_14` `[measured]`). The other 6 fonts are ASCII/digit-only. `hf_graphics/fonts.md`'s
  "ASCII only, no Cyrillic" table counted only the quoted ASCII `Char=` lines; that section is
  corrected there.
* The stock tile draws its localized caption with `Text_DrawRotatedLabel` straight from the map
  value, and the captions read correctly in game (`БОЛЬШИЕ КАЮТЫ`, `МАЛЫЕ`) `[game]`.
* The executable also contains a UTF-16 source table (e.g. `БОЛЬШИЕ` as UTF-16LE at file offset
  2 889 740 of `Highfleet.exe`), but that is the loader's input; what the map serves and what the
  draw paths read is the single-byte form.

`hf_cargo` therefore keeps the caption as `Vec<u8>` and finds the line-break space as the byte
`0x20`; `@` is the rich-label line break (`Text_ProcessAtDirectives 0x1401626e0`, also called by
`Gui_LayoutText 0x1401636d0` at `0x140163b3f`; one or two digits after `@` add pixel gaps, see
[supplies-room hover/tooltip](../engine/supplies-room-hover-tooltip.md#rich-text-tooltip-grid)).

## 4. The part-info card lifecycle, and the stuck-card trap

A part's overview card (the Russian `БОЛЬШИЕ КАЮТЫ / стоимость / питание` panel) belongs to the
**hovered body**:

* `Body_OnHoverEnter` (vtable slot 36, base `0x140019310`; GUI override `Gui_OnHoverEnter
  0x14012da30`) builds the card through vtable `+0x290` (`Body_BuildPartInfoPanel 0x14001dd40`),
  caches it at body `+0x9d0`, and sets the hovered byte `+0x9e0`.
* `Body_OnHoverLeave` (slot 37, `0x140019380`) closes that cache through vtable `+0x298`
  (`Body_ClosePartInfoPanel 0x14004bba0`) and clears `+0x9e0`.
* The hover refresh is `Scene_UpdateHoveredNode 0x14018d8c0`; it runs the leave on the previously
  hovered node when the pick changes.

So the card has no global owner: it is closed **by the body it belongs to**. If that body is freed
while it is the hovered one, nothing is left to run the leave, and the card stays on screen until
another element's card replaces it.

Play report 2026-12-14 (`hf_cargo`): a click on a cargo row rebuilt the game's stock tree
(`PlayerFleet_UpdatePartStock` -> new rows, old rows freed) to refresh the displayed count. The
clicked row was the hovered body, so its card was stranded. The rebuild was unnecessary: a queue
change never adds or removes a row. The fix writes the row's displayed `m_count` (`+0x7a8`, the same
field the vanilla 10x path increments and the list draws) and refreshes the badges in place
(`hf_cargo::panel::refresh_counts`). `[game]` symptom, `[code]` mechanism.

**Rule:** never rebuild or free a list whose rows can be hovered, for a change that only alters a
row's number. Write the number. If a rebuild is unavoidable, close the card first (call the body's
vtable slot 37) and expect the engine's hover link to hold a stale node until the next mouse move.

## 5. Two lifecycle details that bit this feature

* **`New` is `malloc`, not zeroed**, and `Gui_InsertElementIntoGlobalList 0x140224ae0` refuses to
  insert an element whose registration cell `+0xba8` is non-zero. A
  `0xe70` block recycled from a freed panel keeps the old element's cell, so a fresh element built
  from field writes must **zero `+0xba8` before `Gui_LoadAndInitElements 0x1401636b0`**, or it is
  silently never registered (and every later name lookup misses it).
* `Gui_LoadAndInitElements` is only `Gui_InsertElementIntoGlobalList` + `Body::calc_angle_cache`; the
  body's bounds come from the mesh (`Body_ComputeMeshBounds` via `handleBodyMesh_ 0x14001c300`).
  A zero mesh leaves a 0x0 hit box even when the label lays out.

## 6. Unresolved: the `Body_ConfigureGuiShell` argument frame

`hf_cargo` builds its panel children by direct field writes (the CCU v0.2.35 recipe) and does not
call the initializer. Reading its **prologue** while checking that:

```text
0x14016a37e MOVAPS XMM7, XMM3     ; position y
0x14016a381 MOVAPS XMM6, XMM2     ; position x
0x14016a38a MOV RBP,[RSP+0x100]   ; caller [entry+0x38]
0x14016a392 MOV RSI,[RSP+0x108]   ; caller [entry+0x40]
0x14016a39a MOV R14,[RSP+0x110]
0x14016a3a2 MOV R15,[RSP+0x118]
0x14016a3aa MOV R12,[RSP+0x120]
...        MOVSS XMM0,[RSP+0xF0]  ; caller [entry+0x28] = width
...        MOVSS XMM3,[RSP+0xF8]  ; caller [entry+0x30] = height
```

(entry pushes 7 registers + `sub rsp,0x90`, so callee `[rsp+0xF0]` is caller `[rsp+0x28]`.) That is
exactly Ghidra's 12-argument signature
`Body_ConfigureGuiShell(GUI*, name, float x, float y, float width, float height, text, backname,
backnameFocus, backnameUse, fontname, float fontScale)` with x/y in XMM2/XMM3 and the rest on the
stack from `[rsp+0x20]`. It does **not** match `gui-shell-initializer-frame.md`'s "16 declared slots
with two ignored pointers and two ignored floats". The prologue read is `[code]`, but this frame was
**not tried from a Rust call**, so do not treat either as a calling recipe: the crash record there
(CCU 14-slot experiment, `RSI = 0x41900000` at `0x14016a463`) is about a different slot order and
the stack-argument caveat is still the safer default. Reconcile before calling it.

## 7. Working implementation

`hf_cargo` v0.1.18, `src/badges.rs`: three elements per queued type, caption bytes from
`Gui_LookupStringByKey`, `@` split at the middle space, amount as a scaled text label.
`src/reset.rs` holds the shared `build_element` (direct field writes + `Gui_LoadAndInitElements` +
`Body::Add` + `Body_UpdateHudMarkers` + `GUI::Load` + `Gui_LayoutText`), and `panel.rs` the
in-place row update. Build and hashes are in the workspace
`docs/MOD_HISTORY.md`, `hf_cargo v0.1.18`.

## 8. Open

* Whether `INV_SLOT`-shaped badges (a spare `Gui` named `INV_SLOT`, part linked at `+0xbc0`) get
  the tooltip for free: the branch draws caption+amount itself, so the custom three-element layout
  was chosen instead. Not tried.
* `+0x7ad` on a part: a "no caption" flag; its writer was not read.
* `Text_RightPadInteger`'s fixed width (the tile amount is right-padded; the visible tile shows a
  bare `8`).
* The tile caption's exact per-line offsets and shadow value (`XMM6`) — derived from the branch's
  constants, not enumerated.
