# Strategic-map GUI: panel shake, the knob + shadow stack, and sprite lightness

[Index](README.md) · [Calling guide](calling-guide.md) · [Native GUI cookbook](native-gui.md) · [Images and sprites](images-and-sprites.md)

Steam 1.163, image base `0x140000000`. Everything below is **[code]**, read in the
`Highfleet.exe.unpacked.exe v1.163` program on 2026-12-07 with read-only decompiles and
bounded instruction scans. Nothing here is **[game]**-confirmed unless a line says so. The
labels and plates listed in
[the 2026-12-07 change log](../docs/ghidra/2026-12-07/ghidra-changes-2026-12-07.md) were
applied afterwards with the user's approval; every finding on this page was read-only.
Function names were re-checked against the live program on 2026-12-13: see
[the 2026-12-13 name log](../docs/ghidra/2026-12-13/ghidra-changes-2026-12-13.md).

Three questions are answered here:

1. What makes the map-mode panels wobble when the map pans or zooms?
2. How does the game stack `radio_switch_01` over its shadow?
3. Does anything change the lightness of `Mapmode2` art?

## 1. The map-mode panel shake

`Gui_ApplyMapModePanelShake` `0x1402641f0` is the whole of it. Its only caller is
`UpdateZoom` `0x14026af80`, at the call site `0x14026c89f`, guarded by
`IS_IN_CAMPAIGN_ || BOOL_147fc6fd2`. It also has one data reference at `0x148084f00`.

The function looks up nine **active** (`+0x48 != 0`) GUI elements by name in the
`GUI_ELEMENTS` list and offsets each one's position. It never accumulates: every
frame it recomputes the position from the element's own stored base position.

### The shake vector

```text
cached_x = 0x143a2c5e8     cached_y = 0x143a2c5ec
  (initialised once, behind the thread-safe-init guard 0x143a2c5f0, to
   ZOOM_LEVEL * TARGET_SCREEN + FAST_SHAKE)

dx = (ZOOM_LEVEL * TARGET_SCREEN_X + FAST_SHAKE_X * 10.0) - cached_x
dy = (ZOOM_LEVEL * TARGET_SCREEN_Y + FAST_SHAKE_Y * 10.0) - cached_y
cached_x += dx * 0.1
cached_y += dy * 0.1

len   = sqrt(dx*dx + dy*dy)          (table lookup below 10000.0)
mag   = powf(len, 0.5)
unit  = (dx / len, dy / len)         (skipped when len == 0)
shake = unit * mag                   == (dx, dy) / sqrt(len)
```

So the offset is the frame-to-frame change of `ZOOM_LEVEL * TARGET_SCREEN + 10 * FAST_SHAKE`,
smoothed by `0.1` and rescaled to magnitude `sqrt(len)`. Zooming changes `ZOOM_LEVEL`, so
`ZOOM_LEVEL * TARGET_SCREEN` moves and the panels wobble; panning changes `TARGET_SCREEN`
directly. The magnitude grows only as the square root of the movement, which is why a
large pan reads as a small nudge.

### The globals

| Global | Address | Role |
|---|---|---|
| `ZOOM_LEVEL` | `0x1403c11c4` | current map zoom; eased toward `DESIRED_ZOOM` by `0.1` per frame in `UpdateZoom` |
| `TARGET_SCREEN_X` | `0x148075ce8` | map view target, world units |
| `TARGET_SCREEN_Y` | `0x148075cec` | |
| `FAST_SHAKE_X` | `0x148075cf0` | decays `x -= x * 1.2` every frame in `UpdateZoom` |
| `FAST_SHAKE_Y` | `0x148075cf4` | |
| `SLOW_SHAKE_X` / `_Y` | `0x148075cf8` / `+4` | rebuilt each frame from `0x148075d00` and `YANK_SHAKE_Y` (`0x148075d04`), clamped to length `100` |
| cached shake | `0x143a2c5e8` / `0x143a2c5ec` | the smoothed vector above; written only by this function |

There is a **second** `ZOOM_LEVEL` label at `0x1403c11cc`. `0x1403c11c4` is the one with
225 xrefs and the one read here; `hf-ccu` calls `0x1403c11cc` `MAP_ZOOM_MODE`.

### Per-panel factors

Each panel is moved with `setXposYpos` (`0x1400520b0`) to
`base + shake * factor`, where `base` is the element's own stored position at
**`+0x488` (x) / `+0x48c` (y)** — not the live position at `+0x128`.

| GUI identifier | factor |
|---|---|
| `MAPMODE_RADAR_PNL` | `1 / 1.5` |
| `MAPMODE_IRST` | `1 / 1.5` |
| `MAPMODE_ELINT_PNL` | `1 / 1.7` |
| `MAPMODE_FLEET` | `0.5` |
| `MAPMODE_CARGO_PANEL` | `0.5` |
| `MAPMODE_INSTRUMENTS` | `0.5` |
| `MAPMODE_WIRES` | `0.5` |
| `MAPMODE_CARGO_OVER` | `0.5` |
| `MAPMODE_RADIO_HANDSET` | `1.0` |

Elements not in this list — including every control a mod adds — are never shaken.

### The `+0x488` / `+0x48c` base position

`GUI_initializeFleetMapGui` (`0x1401e2300`, formerly `initializeFleetMapGui?`) primes it right after creating a panel, with
one 8-byte copy of the element's `positionX`/`positionY` pair:

```c
*(undefined8 *)((panel->base).field88_0x418 + 0x70) = *(undefined8 *)&panel->base.positionX;
```

`0x418 + 0x70 = 0x488`. It does this for `MAPMODE_WIRES`, `MAPMODE_INSTRUMENTS` and
`MAPMODE_FLEET`. This is the field the shake adds to, which is why the shake is
idempotent.

### What this means for a mod

A sprite drawn from a render seam (M11, `0x14030dae4`) is **not** shaken: the seam is
fixed screen space above the whole cockpit frame. A control built as a native `Gui`
object is not shaken either, unless its identifier is one of the nine above. To make a
seam-drawn sprite follow a panel, read the panel's live position (`+0x128`) or its base
(`+0x488` / `+0x48c`) and the same globals, and reproduce the formula. `hf-ccu` does
**not** do this today: its map knobs are drawn at fixed coordinates.

## 2. The knob and its shadow

`GUI_initializeFleetMapGui` stacks `radio_switch_01_sh` under `radio_switch_01` for
`MAPMODE_FUEL_HANDLE` (`0x1401e4738`) and `MAPMODE_MISSILE_TYPE_SELECT` (`0x1401e485b`),
and `Gui_CreateRadarBackground` (`0x1401ed460`; the `0x1401edad2` address is a call site
inside it) and `handleIRST?` (`0x1401db7c0`; `0x1401dbcfa` is a call site) do the same.
The recipe is exactly:

```c
sprite = Body_AddSprite(gui, 0, "radio_switch_01_sh");
sprite->position.x  /* +0x58 */ += 5.0;
sprite->position.y  /* +0x5c */ += 10.0;
Body_AddSprite(gui, 0, "radio_switch_01");
```

Ghidra now names this helper `Body_AddSprite` (`0x14001be50`; older notes and CCU code
may say `Body_AddSprite` / `Body_AddSprite`). The true signature is
`Body_AddSprite(Body*, int stage, char* animName, float animSpeed, bool asFileName, int insertIndex)`,
so the three-argument form above is the decompiler's shortened view, not a complete call.

* `radio_switch_01_sh` is added **first**, so it is the lower sprite.
* The offset is **+5 right, +10 down**, applied to the shadow only.
* The offset is written to the `Sprite` node position `+0x58` / `+0x5c`, which
  `Sprite_PrepareRenderQuad` multiplies by the layer scale (`param_9 * param_8`) but
  **not** by the sprite's own scale pair `+0x68` / `+0x6c`. So the offset is in layer
  pixels, not in knob pixels: a knob drawn at scale `s` keeps a `+5/+10` offset, which is
  proportionally larger than at scale 1. `hf-ccu` multiplies the offset by its own knob
  scale to keep the proportion.

Both resources are 80x82 with hotspot 40,41 in `Media/Tex/Mapmode3.res`, so the same
quad placement works for either.

## 3. Nothing changes the lightness of `Mapmode2` art

`Media/Tex/Mapmode2.res` declares `Texture Mapmode2` and 93 `Animation` blocks. The
texture name does not appear anywhere in the executable; the atlas is only reached
through the runtime `.res` registry. The Mapmode2 art the strategic map uses is the
`MAP_CHART` paper (`paper_01`, `paper_corner_01`, `paper_left_01`, `paper_up_01`,
`paper_down_01`) and the `MAPMODE_FLEET` panel (`fleet_panel_01`, `_03`, `_04`).

Checked, in order:

* **`TextureSingle_CreateFromMemory` `0x1400852b0`** — calls
  `D3DX11CreateTextureFromMemory(device, data, size, 0)` with a **null load-info
  pointer**, then queries the description and allocates the 0x58-byte `TextureSingle`.
  No colour, gamma or brightness processing. This is the only path `Media/Tex` PNGs take
  ([images-and-sprites.md](images-and-sprites.md)).
* **`ShaderDefault_EmitQuad` `0x14008cd10`** — copies the two vertices' position, depth,
  colour and source rect into the staging buffer unchanged. The quad's own vertex colour
  is what reaches the screen.
* **`Sprite_PrepareRenderQuad` `0x1402e02c0`** — the only place a `Body` sprite's quad
  colour is built, and it does **not** multiply the texture by a brightness:

  ```text
  rgb     = param_11[0..3]                     (the caller's colour)
  alpha   = param_10 * sprite->opacity
  ambient = sprite->ambient + body->ambient    (body term only when a body is supplied)
  ambient = min(ambient, 1.0)
  quad->field3_0x16c = ambient
  setSpriteFields(quad, ARGB(alpha*255, r*255, g*255, b*255), -1)
  quad->blendState   = sprite->blendMode
  ```

  So the only per-sprite modifiers are **alpha** (`opacity`) and the **`ambient`**
  scalar written to quad `+0x16c`. There is no tint, gain or lightness term.
* **`GUI_initializeFleetMapGui`** — sets `opacity` (`0.0` on `MAP_CHART`, `0.75` on
  `MAPMODE_SHADOW`, `1.0` on `MAPMODE_FLEET`) and the sprite **scale** pair `+0x68` /
  `+0x6c` (the middle `paper_01` tiles are multiplied by `8.0`; the corner and edge tiles
  get `±8.0` directly). Scale only, no colour.

**Conclusion:** a `Mapmode2` sprite reaches the screen at its authored lightness. A
sprite a mod draws itself from a seam — for example `radio_switch_01` from `Mapmode3`
through `Gfx_QuadRenderEx` — already matches it. There is nothing to copy.

### The one time-of-day tint on the strategic map is not on `Mapmode2` art

`Gui_RenderElementPass` `0x14014f370` has a time-of-day colour ramp, but it is applied to
the **`MAP_MAP`** element (name compare at `0x140150f90`), which is the map world object:
`Map_RenderSky` (`0x1401e18b1`), `Map_RenderSkyLayers` (`0x1402fc076`),
`MapDecal_Constructor` (`0x1401b1339`), `MapMode_DrawRadarSweep` (`0x1403145e9`),
`Hud_DrawMissileRangeIndicator` (`0x14027c75f`) and `Map_HandleMouseInput`
(`0x140186b6e`) all reference it. It is not the cockpit art.

```text
hour = (profile->field_0x2e8 != 0) ? 22.0 /* 0x14035de14 */ : TIME_OF_DAY /* 0x143a119d0 */
t    = powf(fabsf(cosf(hour / 12.0 /* 0x140354814 */ * PI /* 0x14035280c */)), 0.5)
```

`t` then lerps between two of four ARGB stops, selected by the hour range (boundaries
`0`, `12.0` and `18.0` / `0x14035de10`):

| ARGB | reading |
|---|---|
| `0xff627890` | muted blue-grey |
| `0xffff8b51` | orange |
| `0xffffffff` | white |
| `0xffbb828b` | pink |

This is the same `pow(|cos(pi * t / 12)|, 0.5)` blend the battle sky ramps use; compare
the time-of-day note in `highfleet-allies/aces/src/shipworks/day_night.rs`.

### The real darkening: `MAPMODE_SHADOW`

`MAPMODE_SHADOW` is a full-screen 1920x1080 overlay — `pnl_shadows`, rect `3,2007,1920,1080`
of **`Mapmode5`**, created at `stage = 0x3f` with `opacity = 0.75`. Its RGB is pure black
everywhere, so it only darkens. Measured alpha of that rect, in its own 1920x1080 space:

| region | alpha | factor `1 - 0.75 * alpha` |
|---|---|---|
| the vanilla `MAPMODE_MISSILE_TYPE_SELECT` knob box, x 1560..1620, y 85..135 | 1.000 | **0.250** |
| the vanilla `MAPMODE_FUEL_HANDLE` knob box, x 1810..1870, y 455..505 | 0.000 | 1.000 |
| a knob centred on (1377, 253), box x 1357..1397, y 233..273 | 1.000 above y 250, 0.878 at 255, 0.310 at 260, 0.012 at 265, 0 below 268 | 0.250 top, 1.000 bottom |

So a knob the game draws inside that layer is drawn at **0.25 of the atlas art** wherever the
overlay is opaque. A sprite drawn from M11 lands after every stage 60..70 layer and is not
darkened at all. That is the whole of the brightness difference between a mod's seam-drawn
knob and the vanilla one; it is an overlay, not a tint.

The overlay's shape is a large opaque block over the top-left and the top-middle/right
instrument cluster, plus a column down the left edge. Its lower edge in the top-middle block
runs at y 250..268, so a knob centred near y 253 straddles it and no single tint is exact
across the knob. `hf-ccu` uses `0xff404040` (0.25) for its two knobs and notes the straddle.

### What `Gui_RenderElementPass` does and does not tint

`Gui_RenderElementPass` `0x14014f370` does **not** decompile within the tool timeout, so it was
read by instruction scan. It writes the sprite colour field `+0x118` in exactly two places,
`0x140151253` and `0x14015141a`, and both are in the `MAP_SKY` / `MAP_SKY2` / `MAP_SKY3`
branch (name compares at `0x1401512d3` / `0x1401512ab` / `0x140151287` against
`0x140366210` / `0x140366200` / `0x1403661f8`). The second site is the full recipe:

```text
stops = 0xff627890, 0xffff8b51, 0xffffffff, 0xffbb828b   (Color_CharToFloatArray)
out   = Gfx_LerpColour4ByTimeOfDay(out, stop0, stop1, stop2, stop3)   ; 0x1402161e0
brightness = 0x1403bd690
if (flag 0x147fc6fd1) brightness = max(brightness - 0x1403c1268 / 5.0, 0.85)
else                   brightness = min(brightness + 0x1403c1268 / 5.0, 1.0)
out.rgb *= brightness
for each sprite in body->sprites (+0x8c0 / +0x8c8):   sprite->colour(+0x118) = out.rgba
```

`0x1403c1268` = `0.02`, `0x140352810` = `5.0`, `0x14035b8e0` = `0.85`, `0x1403524d8` = `1.0`, so
that scalar only ever moves inside **[0.85, 1.0]** at 0.004 per frame, and `0x1403bd690` has no
other writer. The `MAP_MAP` ramp at `0x140150f90` uses the same four stops with
`pow(|cos(pi * hour / 12)|, 0.5)` and ends by setting `Body.z` (`+0x90c`) to `0x3fa66666` (1.3).

**Nothing tints the map-mode knob sprites.** `Sprite_InitDefaultFields` (`0x1402dfc60`) sets
the sprite colour `+0x118..+0x124` and `+0x128` to `1.0`; the only other writer found is
`Sprite_SetProperty` (`0x1402df65e` / `0x1402df6a5` / `0x1402df6ec`). `VideoTask_RenderMapScene`
reads `Sprite +0x118` / `+0x11c` / `+0x120` at `0x14030bcef` / `0x14030bd05` / `0x14030bd1b` and
hands them to the draw as the RGB tint; `Hud_DrawSpriteAt` (`0x1402e0bd0`) passes
`sprite + 0x118` as the colour pointer.

### The draw path a seam sprite takes

`Hud_DrawSpriteAt` submits through `HGE` (`0x143a119e0`): `Gfx_QuadSetGeometry` then
`(*HGE->vtable[+0x2e0])(HGE, quad)`. `Gfx_QuadRenderEx` (`0x140172aa0`) submits the same way
but through `newValidHGE` (`0x1439e8670`), a separate global written by `GfxQuad_Constructor`
(`0x140171de3`) from `CreateHGE(0x180)`. Whether those two globals hold the same object was
not established; if a seam sprite ever differs from a game-drawn one in something other than
the overlay, this is the first place to look.

## The cursor is drawn before the M11 seam

The mouse cursor is a GUI body like any other, and the map scene draws it **before** the
clean screen-space seam. That is why a sprite submitted from M11 covers it.

`Gui_ShowCursor` (old name `Gui_ShowCursorTooltip`) `0x1401c5b40` creates it:

```text
body = New(0xa40); Body::Body_Constructor(body, false)
CreateShell(body, x, y, 0, 0, 0, -1)
CopyString(body->name, "cursor", 6)        ; identifier, 6 chars, inline
body->stage      = 0x45                    ; 69
body->gui        = 1
body->scalable   = 0
body->layer      = 0
body->ambient    = 1.0
body->helpIndex  = 1
sprite = Body_AddSprite(body, 0, <cursor art name>, -1.0)   ; e.g. "cursor_main"
Level_m_world->vtable[+0x50](Level_m_world, body, 0, 0)
SetLink(&DAT_1403c0d38, body)              ; the global cursor link
; then a "CURSOR_TEXT" child at stage 0 for the tooltip
```

`SetLink` `0x140194de0` keeps the node at **`+0x8`** and the cached id at `+0x10`, so the
cursor body is `*(u64*)(0x1403c0d38 + 8)` = `*(u64*)0x1403c0d40`. Ghidra labels that global
`g_pHoveredGuiElement`, which is misleading: it is the cursor body, and it is why the address has
hundreds of readers.

`0x1439e9388` / `0x1439e9390` are **not** a cursor vector, as an earlier pass of this note
claimed. They are the begin/end of the **input-device vector**: 0xf0-byte records, the mouse
first, with the accumulated mouse delta at `+0x80` / `+0x84`, the wheel at `+0x90` and the button
state bytes at `+0xa8` / `+0xa9`. `SomethingInputTask` (`0x14018dbf0`) drains the HGE event queue
into them and calls `Input_HandleMouseMove` (`0x140187260`) with the accumulated delta.

### The pointer position

`Input_HandleMouseMove` moves the cursor body with `setXposYpos` and clamps it to
`±DAT_14801fd10` / `±DAT_14801fd14`, so the body's own position `+0x128` (x) / `+0x12c` (y) is
**centre-origin** in the virtual frame. Those two globals are
`graphicsFrameWidth * 0.5` and `graphicsFrameHeight * 0.5`, written by `VideoTask_Constructor` at
`0x1402e7abc`; `Sprite_PrepareRenderQuad` adds them to convert to a top-left origin. A mod that
wants the pointer in the same top-left-origin 1920x1080 space its sprites are drawn in therefore
reads `cursor_body->position + half extents` — no window scaling needed.

`VideoTask_RenderMapScene` draws the GUI bodies stage by stage in one loop, `0x3c` up to
`0x45` (`CMP EDI, 0x46` at `0x14030d73b`), and for each body calls
`Body_UpdateRenderTransform(body, frame_stamp)` (`0x14004dd50`) immediately before drawing it.
The cursor is stage `0x45`, so it is the **last** body of that loop; the M11 seam
(`0x14030dae4`) and the shade passes come after it. The scene also draws the cursor's tooltip
text at stage `0x3e` (`0x14030d74e`..`0x14030d92c`), where it sets the cursor body's `+0x884`
flag, formats the label through `hgeFont::printf` (`0x14016f290`) and clears the flag again.

### What this means for a mod

A sprite drawn from M11 is above the cursor. To keep the cursor on top, submit the sprite
immediately before the cursor body is drawn — that is, from a detour on
`Body_UpdateRenderTransform` (`0x14004dd50`, 587 bytes, first instruction
`mov [rsp+0x18], rbx`), guarded on `body == *(u64*)(0x1403c0d38 + 8)`.

`Body_UpdateRenderTransform` returns early when its `frame_stamp` argument equals the body's
stored stamp at `+0x958`, so the stamp changes every frame and is usable as a "have I already
drawn this frame" key: the map scene runs its stage loop twice (the second pass is behind
`QWORD_1403bd0a0._2_1_`), and a plain pointer test would draw twice.

`hf-ccu` does exactly this in `ccu/src/map_overlay.rs`: the detour draws the overlay before the
cursor, and the M11 seam keeps drawing it only on frames where no cursor body exists.

### Native input sources for a map overlay

Everything a mod needs to make its own sprites clickable and turnable, read from the game:

**Where the events come from, and how to swallow one.** Everything the game can react to enters
through `HGE_Impl::Input_PushEvent` (`0x140173910`,
`(hge, eventType, key, flags, modifiers, x, y)`), which allocates a 0x28-byte event, updates the
engine's key state and appends the node to the queue at `hge + 0xb08`. `Input_GetEvent`
(`0x1401737e0`, HGE vtable slot `+0x2c0`, the qword at `0x1403675b0`) pops it, and
`SomethingInputTask` is the only caller that drains the queue. So a detour on `Input_PushEvent` sees
every event *before* the game does.

The window procedure pushes key down (type 1), key up (type 2) and mouse move (type 5); the
raw-input handler at `0x14017e6b0` onwards pushes the buttons and the wheel, mapping the
`RAWMOUSE.usButtonFlags` bits:

| flag | event | type | `key` |
|---|---|---|---|
| `0x0001` / `0x0002` | left down / up | 3 / 4 | **1** |
| `0x0004` / `0x0008` | right down / up | 3 / 4 | 2 |
| `0x0010` / `0x0020` | middle down / up | 3 / 4 | 4 |
| `0x0040` / `0x0080` | button 4 down / up | 3 / 4 | 5 |
| `0x0100` / `0x0200` | button 5 down / up | 3 / 4 | 6 |
| `0x0400` | wheel | 6 | the notch delta |

`SomethingInputTask` switches on types 1 to 6 only, so an event whose type is rewritten to 0 is
queued and then dropped by every task: that is how a mod swallows a click without touching the
engine's own key state or its `SetCapture` / `ReleaseCapture` pair, both of which
`Input_PushEvent` still performs.

The event record is `type +0x0`, `key +0x4`, `modifiers +0x8`, `+0xc` unused, wheel `+0x10`,
x `+0x14`, y `+0x18`.

**The mouse device record** `*(0x1439e9388)` is the first of the 0xf0-byte input-device records and
the one `SomethingInputTask` (`0x14018dbf0`) feeds. `0x1439e9388` is the vector's **begin pointer**
and `0x1439e9390` its end pointer, so the record has to be dereferenced before any field is read;
reading at `0x1439e9388 + offset` reads unrelated globals and yields a permanently non-zero wheel
and a stuck button latch. `InputTask_Constructor` (`0x140184fb0`) inserts the record labelled
`KEYBOARD` at index 0 and appends one `Input_Joystick` record per SDL joystick, but the mouse
events of `SomethingInputTask` (cases 3 to 6) all go to index 0 regardless of the label.

| offset | content | who writes it |
|---|---|---|
| `+0x80` / `+0x84` | accumulated mouse delta, scaled by `g_coreMouseOverall` | `SomethingInputTask` case 5 |
| `+0x90` | wheel accumulated **for this frame** (float) | `SomethingInputTask` case 6; zeroed at the start of the task |
| `+0xa8` | button latch for every button code except 1 | `HIDS_SetActive` `0x14018d760` |
| `+0xa9` | button latch for button code 1, **the left button** | same |

The latch is stored at `(key != 1) + 0xa8`, so with the raw-input `key` values above the left
button is the `+0xa9` byte and `+0xa8` covers the right, middle and extra buttons.

`SomethingInputTask` zeroes `+0x80` (8 bytes) and `+0x90` (4 bytes) of **every** record at the top
of the task, then drains the HGE queue: case 3 (button-down) sets the latch unless the active GUI
element `DAT_143a13e08` has `(flags_at_+0x28 & 0x200000004000f) == 0x200000004000f`, in which case
the press goes to that element's vtable `+0x308` and never reaches the latch; case 4 (button-up)
calls `Map_HandleMouseInput` when the latch was set and clears it; case 5 adds the position delta;
case 6 adds the wheel. The whole task is skipped while `DAT_1403c0d30 == 0` or begin equals end.

The engine also keeps its own mouse state on the `HGE_Impl` object, reachable through the accessors
`Input_GetMouseWheel` `0x140173890` (`HGE+0x9f8`, int, accumulated in `Input_PushEvent` type 6),
`Input_GetMousePos` `0x140173870` (`HGE+0x9fc`/`+0xa00`), `Input_GetMouseDeltaX/Y`
`0x140173830`/`0x1401737d0` (`HGE+0x9f0`/`+0x9f4`) and `Input_GetMouseButton` `0x1401738a0`
(`HGE+0xa04`). The per-key down/toggled bytes live at `HGE+0xa06+key`; `Input_PushEvent` type 3 ORs
bit 0 for a key-down and type 4 ORs bit 1 on key-up without clearing bit 0, so that array is not a
clean "held" flag and the device latch is the better source.

`HIDS_SetActive(device, code, enable)` is the whole button path: on button-down it sets the latch
and calls `HIDS_UpdatePlayerOverlay`; on button-up, when the latch was set, it calls
`Map_HandleMouseInput` (`0x140186ad0`) and clears the latch. So **`Map_HandleMouseInput` runs on
release, not on press**, and the press is only visible through the latch byte. A button-down that
arrives while a GUI element is active is routed to that element's vtable `+0x308` instead and
never touches the latch.

**How a native knob turns.** `GUI_HandleWheel` (`0x14012ee40`, GUI vtable slot `+0x2b0`;
formerly `Radio_HandlePanelClick`) guards on the element being active and `wheelable`
(`Body+0xa3b`), resets the frame counter and forwards to `GUI_WheelFunc`
(`0x140159440`; formerly `variousRadioIRSTPanels?`). `GUI_WheelFunc` is a guid-dispatched
wheel handler, not a panel builder: it switches on `RADIO_SCAN`, `RADIO_BEARING_SWITCH`,
`RADIO_ENIGMA`, `MAPMODE_RADAR_BEARING`, `MAPMODE_IRST_BEARING`, `MAPMODE_FUEL_HANDLE` and
`MAPMODE_MISSILE_TYPE_SELECT`. For each knob it rotates **every sprite of the element**
(the sprite vector at `+0x8c0` / `+0x8c8`) by adding to the sprite's rotation field
**`+0x60`**:

```text
angle  = sprite->rotation /* +0x60 */ + delta * mouseWheel / divisor
sprite->rotation = angle - round(angle / 2pi) * 2pi        ; wrapped to [-pi, pi]
```

| element | divisor | state written |
|---|---|---|
| `MAPMODE_FUEL_HANDLE` | 10 | `MAPMODE_MISSION_FUEL` value, `±5 * delta`, clamped 0..100, then `addShipsToSilentStrikeGRP?` |
| `MAPMODE_RADAR_BEARING` | 15 | `PLAYER_ESCADRA_->radarSector` |
| `RADIO_BEARING_SWITCH` | 20 | `RadioBearing_` (wrapped to ±π) |
| `MAPMODE_IRST_BEARING` | 30 | `PLAYER_ESCADRA_->irstSector` |
| `MAPMODE_MISSILE_TYPE_SELECT` | 5 | `selectMissileType` after two vtable `+0xb` calls |
| `RADIO_SCAN` | 15 | `RADIO_1439220f8` signal strength (`powf(\|delta\|, mouseWheel*4)/100`, clamped) |
| `RADIO_ENIGMA` | — | `guiI1` / `Profile.enigmaSet`, rebuilds the `NOTE_MINI_PNL` message |

Every branch except `RADIO_SCAN` reads `param_3 * mouseWheel` for the rotation; `RADIO_SCAN`
divides `param_3` directly (it uses `mouseWheel` only in its `powf` signal-strength curve).
`mouseWheel` is the sensitivity global at `0x1403c0e0c` (1.0 by default). The fuel handle also
clamps its value to 0..100 and writes it through the mission-fuel element's vtable, so a knob in
this game is a *value* control: rotation is a side effect of the value, not the state itself.

**Sound.** `playSFXSound` (`0x1402e30e0`, `SX::play`; formerly `playSFXSound_` / `playSFXSound?`) is
`(channel, name, owner, volume, pitch, fade, pitchScale, flag, falloff, flag, persistent, pan,
flag) -> float`; it returns early when `DEBUG_SOUND` is clear and logs
`ERR: SX::play failed to get effect = %s` for an unknown name, so a wrong name is safe. The
vanilla GUI button press is

```text
playSFXSound(0xb, "switch_press", Level_m_world /* 0x147fc6f88 */, 80.0, 1.0, 0, 0, 0, 0, 0, 0, 0.0, 0)
```

used by `handleRadioPanelSounds?` (`0x140158ec0`), `playGUISFX?` (`0x140252660`) and `GUI_ClickFunc`.
`Sound_UpdateMapInstruments` (`0x14013f4f0`) plays `"switch_metal"` at volume 10.0 for the map
markers and the mission slider, and `"switch_on"` / `"switch_off"` are the toggle pair.
`Radio_AdjustAndPlaySound` (`0x14022aa90`) builds indexed radio names (`name_01`, `name_02`, ...)
instead.

**The knob sound.** `GUI_WheelFunc` (`0x140159440`) is the knob handler, and every branch
of it ends in the same call with the pitch as the only difference:

| identifier | call site | pitch |
|---|---|---|
| `RADIO_ENIGMA` | `0x14015a3f0` | 1.0 |
| `RADIO_BEARING_SWITCH` and the map-mode knobs (`MAPMODE_FUEL_HANDLE`, `MAPMODE_RADAR_BEARING`, `MAPMODE_IRST_BEARING`, `MAPMODE_MISSILE_TYPE_SELECT`) | common tail `0x14015a5b5` | 0.7 |
| `RADIO_SCAN` | `0x14015ab00` | 1.2 |

```text
playSFXSound(0xb, "switch_on", Level_m_world, 15.0, pitch, 0, 0, 0, 0, 0, 0, 0.0, 0)
```

So a knob turn is `switch_on` at volume 15.0, once per input event — not `switch_metal`, which is
the map-instrument sound and is played at volume 10.0.

### Reading the panel shake without integrating a copy

`Gui_ApplyMapModePanelShake` `0x1402641f0` computes, per map frame:

```text
target = ZOOM_LEVEL * TARGET_SCREEN + FAST_SHAKE * 10.0
delta  = target - cached                 ; cached at 0x143a2c5e8 / 0x143a2c5ec
apply  = delta / sqrt(|delta|) * factor  ; per panel: 1.5, 1.7, 0.5, 1.0
cached += delta * 0.1                    ; stored *after* the panels were moved
```

A mod that wants the same offset must not integrate its own cached vector: any second call in the
same frame steps the vector twice and the sprites drift against the panels, which reads as flicker
whenever the map moves. The delta the game used is recoverable from what it stored:

```text
cached_after = cached_before + 0.1 * (target - cached_before)
delta        = target - cached_before = (target - cached_after) / 0.9
```

so reading `cached_after` and `target` gives the exact vector with no state of our own, however
many times the overlay draws in a frame.

## The map scene's draw order, and the ESC screen shade

`VideoTask_RenderMapScene` (`0x14030a6b0`) does not draw the GUI bodies once:

| order | what | address |
|---|---|---|
| 1 | stage loop 1, stages `0x3c..0x45` | body transform at `0x14030d2e2` |
| 2 | **M11**, `D3DEngine_FlushAndRestoreDefaultShader(engine, 1)` | `0x14030dae4` |
| 3 | **screen-shade post-process**, two `D3DEngine_DrawVertices1` passes | `0x14030db31`–`0x14030ddcc` |
| 4 | bloom / prebloom composite | `0x14030ddcd`–`0x14030de15` |
| 5 | stage loop 2, stages `EDI..0x45` | body transform at `0x14030df2e` |

Loop 2 only runs when loop 1 **aborted**. The abort test is at `0x14030d299` and jumps to the loop
exit when the current body is the shade element:

```text
*(f32*)0x143a11968 != 0.0                 ; animated shade amount
&& shade quad (param_2) != NULL
&& *(u64*)0x143a159b0 != 0                ; the shade Link node (0x143a159a8 + 8)
&& (*(u32*)(node + 0x28) & 0x4000f) == 0x4000f     ; CODE_GUI
&& node == this body                      ; -> 0x14030dab5 -> abort
```

`QUIT_BLACK` (`Gui_BuildQuitMenu` `0x1401ecb10`) has `stage = 0x45` (`+0x8d8`), `opacity = 0.3`
(`+0x8f8`), `meshRender = 1` (`+0x8ec`) and `meshColor = 0xff000000` (`+0x8f0`), and the shade mode
global `0x143a1196c` is set to 1. **The element is only a trigger plus a black polygon**; the dimming
itself is the post-process at `0x14030db31`, which reads the scene target and rewrites it. Mode 2 uses
the shader at `*(engine + 0x200)` with six scalars (`0x143a11968`, `0x1403c0e58`, `0x1403c0e5c`,
`0x143a11970`, `0x1403c12e8`, `0x1403c12ec`); mode 1 — what the quit menu selects — uses
`*(engine + 0x210)` with only the screen size. The strength `0x143a11968` is animated in `UpdateZoom`
(`0x14026b52c`) by ±0.04 per frame.

Consequences for a mod that draws from `Body_UpdateRenderTransform`:

* The cursor body has `stage = 0x45`, like `QUIT_BLACK`. With the shade up, loop 1 aborts *before*
  the transform call, so the detour only fires in **loop 2, after the shade pass**. Anything the mod
  submits there is outside the shaded frame.
* **M11 sits between the two loops and before the pass.** A mod that wants to be dimmed by the shade
  has to draw there, using the game's own abort predicate to decide. The cursor is drawn in loop 2
  and still ends up on top.
* The predicate has to include `*(f32*)0x143a11968 != 0`: on the frame ESC is pressed the amount is
  still 0, loop 1 does not abort, and drawing from M11 would cover the cursor.
* The shade `Link` is re-pointed on the close path (`Menu_SetupQuitScreen` `0x140243530`) and can
  briefly hold freed memory, so the `CODE_GUI`, active (`+0x48`) and identifier checks are not
  optional.
* `Body_UpdateRenderTransform` has five call sites in this scene itself and two more in the
  functions it calls — see [the frame stamp and the seven call
  sites](#the-frame-stamp-and-the-seven-call-sites) below. A guard on a panel body could submit into
  the outline target, and a detour on the function's entry fires in whichever pass touches the body
  first.

## The frame stamp, and the seven call sites

### The frame stamp is one int per render, shared by every pass

`VideoTask_RenderMapScene` takes the stamp **once**, at `0x14030b8cf`:

```text
MOV RCX, [0x143a119e0]        ; HGE
MOV RAX, [RCX]
MOV EDX, 0x88ca6c00
MOV R8D, 0x77359400
CALL [RAX + 0x108]            ; -> EAX
MOV ESI, EAX
MOV [RSP + 0x54], EAX         ; the frame stamp
```

Every pass then reads that one slot: `MOV EDX, [RSP+0x54]` at `0x14030d2db` (stage loop 1),
`MOV R13D, [RSP+0x54]` at `0x14030de91` (stage loop 2), `MOV R14D, [RSP+0x54]` at `0x14030c06f` and
`MOV R15D, [RSP+0x54]` at `0x14030c3fa` (the two HUD marker loops), and `MOV EDX, ESI` at
`0x14030ba31` (the prebloom/outline loop, from the same `MOV ESI, EAX`). The two functions the
high-zoom branch calls take it as a pointer and pass it on unchanged: `Map_RenderSkyLayers`
(`0x1402fbdb0`) reads `*param_2` for `Body_UpdateRenderTransform`, and `Hud_MarkerRenderLayers`
(`0x1402fd1a0`) reads `*param_4`.

`Body_UpdateRenderTransform` (`0x14004dd50`) returns at once when the stamp already equals the body's
stored one at `+0x958`, and stamps it at the end. So the value's only guarantee is "the same within
one render". **A mod must not use it to decide whether it has already drawn this frame** — `hf-ccu`
did exactly that until v0.3.34, in its detour *and* in its M11 fallback, and the knobs and the button
blinked whenever a render reused a stamp. The overlay now keeps its own "drawn since the last M11"
flag, and logs a reused stamp once.

### The seven call sites

| call site | pass | bodies |
|---|---|---|
| `0x14030ba36` | a global body list at `0x143a51280`, count `0x143a51154`, kept when the body's vtable `+0x78` returns true | reads `mask +0x8b8` afterwards |
| `0x14030c0c7` | a list at `0x146533c88`, count `0x143a51204` | `+0x1c0` has bits `0x405` and `0xd`, and `+0x92c` is zero |
| `0x14030c48d` | a per-layer list, count at `0x1403a51200 + layer * 4` | the same `+0x1c0` test, plus the filter vector |
| `0x14030d2e2` | **loop 1**, layers `0x3c..0x45` | the HUD marker tables — see below |
| `0x14030df2e` | **loop 2** | the same, after the shade pass |
| inside `Map_RenderSkyLayers` (`0x1402fbdb0`) | sky / map layers, high zoom only | the global body grid |
| inside `Hud_MarkerRenderLayers` (`0x1402fd1a0`) | marker layers | marker bodies |

**The cursor body is transformed from at least three of these, and which one comes first in a frame
varies.** A v0.3.36 log of `hf-ccu` reports the return address of every call that reached the cursor
body:

| return address | caller | when |
|---|---|---|
| `0x140313101` | `VideoTask_RenderMenuScene` (`0x14030f250`) — the title / menu / loading renderer, none of the map's render state | while the map is coming up |
| `0x14030d2e7` | the call at `0x14030d2e2`, `VideoTask_RenderMapScene`'s first stage loop | the normal map frame |
| `0x14030df33` | the call at `0x14030df2e`, the second loop | behind the ESC shade |
| `0x140308b62` | `VideoTask_RenderBattleScene` | during a spectator raid (`hf-ccu` v0.3.38) |

The site therefore depends on which scene is rendering, not only on which pass of one scene. A
detour on the entry of `Body_UpdateRenderTransform` has to filter on the return address, and only
`0x14030d2e7` puts a map overlay under the cursor *and* above the cockpit panels. Taking whichever
pass touches the cursor first submits the sprites into the menu scene, into the battle scene, or
into a pass that runs before `MAPMODE_SHADOW` — which then darkens the knobs on top of the overlay's
own tint. `hf-ccu` v0.3.37 draws from `0x14030d2e7` only, with M11 as the fallback.

So a detour on the entry of `Body_UpdateRenderTransform` has to **filter on the return address**: the
only pass that puts the overlay under the cursor *and* above the cockpit panels is `0x14030d2e7`.
Taking whichever pass touches the cursor first submits the sprites into the menu scene, or into a
pass that runs before `MAPMODE_SHADOW` — which then darkens the knobs on top of the overlay's own
tint. `hf-ccu` v0.3.37 draws from `0x14030d2e7` only, with M11 as the fallback.

The per-layer array at `0x143faa688 + layer * 0xea600` is `g_pHudMarkerTable` (`0xea600` bytes per
layer) and the count at `0x1403a51160 + layer * 4` is `g_nHudMarkerCounts`; entries are 24 bytes
with the body pointer at `+8`. The earlier reading that the cursor is not in those tables was wrong —
the log shows it is transformed at `0x14030d2e7` — and the v0.3.34 call-site hook that never fired
is unexplained; the return-address filter inside the entry detour is what `hf-ccu` uses instead,
because it was verified by measurement rather than by reading.

### High zoom: `ZOOM_LEVEL > 3`

`IsHighZoomActive` (`0x1402213e0`) is the whole predicate:

```c
bool IsHighZoomActive(void) { return DAT_147fc6fe0 != '\0' && 3 < ZOOM_LEVEL; }
```

`0x1403c11cc` — the int next to `ZOOM_LEVEL` that the workspace calls `MAP_ZOOM_MODE` — is written
only by `creatureLogic` (`0x140043c15`, `0x140043e5d`, `0x14004404f`, `0x140044b0e`, `0x140044cf4`)
and tested five times in this scene:

| address | what changes when it is 1 |
|---|---|
| `0x14030b52d` | two render scalars (`0x3f666666` and `[0x140354758]`) instead of `1.0` and `1.0` |
| `0x14030bc22` | `Map_RenderSkyLayers` and the marker layers replace the body loop at `0x14030bc4a` |
| `0x14030ceff` | the stage-loop scalar at `[RSP+0x58]` comes from `[0x140352798]` instead of `XMM14` |
| `0x14030d24e` | a body's `z` (`+0x90c`) is forced to `[0x1403690d0]` and it is re-projected with `Body_ProjectPointToScreen` (`0x14004ec80`) |
| `0x14030d364` | the same for a `CODE_GUI` body whose `+0xbc0` child has code `0x147`, followed by `0x1400f51c0` and an offset added to its render position |

The scene also writes `ZOOM_LEVEL` itself, at `0x14030e4c0`, from `[RBP+0x1c]`.

### The stage loop only renders bodies that are in a filter vector

Both loops iterate a per-layer array at `0x143faa688 + layer * 0xea600` of 24-byte entries, with the
count at `0x1403a51160 + layer * 4`. A first pass over the layer re-projects the `CODE_GUI` bodies
whose identifier is `MAPMARK_MARK` (`0x140363c40`, 12 bytes) or contains `MAPMARK_RULER`
(`0x140378200`, 13 bytes) or `MAPMARK_DEVIDER` (`0x140378210`, 15 bytes) — the search is a `memchr`
for `'M'` followed by a `memcmp`. A second pass renders only the bodies that are also in a filter
vector at `[RBP+0xc8]`, whose 24-byte entries hold the body pointer at `+8`; a body that is not in
that vector is skipped, transform call included.

## Gating a seam draw to the map screen

The M11 seam is **not** exclusive to the strategic map. `VideoTask_RenderMapScene`
(`0x14030a6b0`) is chosen by the campaign flags, and it already runs behind the intro logos and
the title, so a sprite drawn from M11 appears over them. The campaign-map flag
`CAMPAIGN_MAP` (`0x147fc6fd0`) is not enough either: it is set there too.

The reliable gate is the **strategic-map GUI itself**. `GUI_initializeFleetMapGui`
(`0x1401e2300`) builds `MAP_CHART`, `MAPMODE_SHADOW`, `MAPMODE_WIRES`,
`MAPMODE_INSTRUMENTS`, `MAPMODE_FLEET` and the rest in one pass, and none of them exist
before the map screen is built. `hf-ccu` requires `MAPMODE_INSTRUMENTS` or `MAPMODE_FLEET` to
be present in the `GUI_ELEMENTS` list before it draws its knobs.

### Reading a GUI identifier longer than 15 characters

`shared/gui.rs::cstr` and `cstr_is` read the identifier's **inline** bytes at
`Gui::identifier` (`+0xa40`). That is only correct for the inline form of the native string.
The field layout is the one `shared/memory.rs::native_string` documents — data at `+0x00`,
length at `+0x10`, capacity at `+0x18` — so `Gui::identifier` is data at `+0xa40`, length at
`+0xa50` and capacity at `+0xa58`. When capacity exceeds 15, `+0xa40` holds a **heap pointer**,
not text.

`Gui_ApplyMapModePanelShake` does it properly: it reads the capacity at `+0xa58`, dereferences
`+0xa40` when it is above `0xf`, and compares `min(length, n)` bytes. Every identifier CCU
creates is kept at 15 characters or fewer for exactly this reason — `shelling.rs` asserts
`ROUND_CONTROLS[i].0.to_bytes().len() <= 15`. Vanilla names are longer: `MAPMODE_INSTRUMENTS`
is 19, `MAPMODE_MISSILE_TYPE_SELECT` is 25, `MAPMODE_RADIO_HANDSET` is 21.

A gate that compares a vanilla identifier with `cstr_is` therefore never matches, which reads as
"the element does not exist". Read the pointer form before concluding an element is absent.

Two globals that look like gates and are not:

* `SCENE_SELECTOR` `0x147fc6fc4` — the intro mod (`highfleet-allies/qol/src/intro.rs`)
  treats values below 8 as the logo states, but the strategic map is **state 0**
  ([ally-runs.md](../docs/runs/ally-runs.md): "0 (map), 1 (deploy), 2 (fight)"), so it cannot
  separate the two.
* `0x147fc6fcb` — read by `Gui_BootTitlePass` and `UpdateZoom` as `loadTitleScreenIndicator_`,
  but written inconsistently: `1` by `Title_BuildControlsPanel`, `setOptions` and
  `Input_SetPlayerControls`, `0` by `Title_BuildMainMenu`, and `SIL` by
  `Level_ResetGlobalState`. Not a usable "title is up" flag.

## The strategic missile launch radius ring

`Hud_DrawMissileRangeIndicator` (`0x14027c170`, called from `handlePauseUnpause` `0x140228e60`)
is the whole of the game's strategic missile range ring. It is one call to
`Gfx_DrawCircleClipped` (`0x140244b00`) at **`0x14027c69e`**, and a mod that wants the same
ring makes the same call.

The radius is the largest `Stats::m_launched_range` (`stats+0x160`) over the four
`MAPMODE_MISSILE_SW` launcher widgets, kept in the global `DAT_143a118f0` (`0x143a118f0`).
The centre is **not** the fleet's map position: it is `Player_GetAimPoint(fleet, out)`
(`0x1400f4fd0`), called at `0x14027c63d` with `out` at `[RSP+0x78]`.

`Player_GetAimPoint` returns a **screen** point, not a world one:

* `MAP_ZOOM_MODE` (`0x1403c11cc`) `!= 1` (the normal map):
  `Vec2_WorldToScreen(fleet+0x150, false, 1.0)`.
* `MAP_ZOOM_MODE == 1` (high zoom): walks the fleet's `MapShip` list (`fleet+0x288` /
  `+0x290`) for the first entry with cell `+0x94/+0x90 == 0`, reads its `MapShipBody`
  pointer at `MapShip+0x50`, and returns the cached screen point at
  `MapShipBody.marker_screen_pos` (`+0xa40/+0xa44`); with no map body it returns `(0, 0)`.
  That field is written each high-zoom frame by `Hud_MarkerRenderLayerTimeFade`
  (`0x1402fcbd6`/`0x1402fcbde`) for `logic == 0x5208` after adding the
  `Gfx_WorldToScreenShaken` parallax offset. It is the drawn per-ship marker screen
  position, not a tracked sensor contact.

The call, argument by argument (read from the disassembly, the decompiler's parameter mapping
of this call is wrong):

```text
RCX  = &[RSP+0x78]     centre, from Player_GetAimPoint
XMM1 = [0x143a118f0]   radius, world units
R8D  = colour          0xffdd2727 while the target is out of reach, 0xffffffff inside it
R9B  = 1               zoom-scale flag: Gfx_DrawCircleClipped multiplies radius by ZOOM_LEVEL
[RSP+0x20] = 0         dashed flag, 0 = solid
[RSP+0x28] = 3         line style
[RSP+0x30] = 5         line width
[RSP+0x38] = &[RSP+0x70]  clip min, (-FLT_MAX, -FLT_MAX) = 0xff7fffff twice
[RSP+0x40] = &[RSP+0x50]  clip max, (+FLT_MAX, +FLT_MAX) = 0x7f7fffff twice
```

`Gfx_DrawCircleClipped(centre*, radius, ARGB, zoom_scale, dashed, style, width, clip_min*,
clip_max*)` then draws `clamp(radius * ZOOM_LEVEL, 6, 128)` segments, each a
`Gfx_DrawWorldLine(from, to, width, ARGB, style, 1, 0.0, 1, 1.0)` whose two ends must both
lie inside the clip rect. Its screen-bounds cull compares the **centre** against
`graphicsFrameWidth` / `graphicsFrameHeight`, which is only coherent because the centre is
already a screen point.

Everything after the ring in the same function — the two guide lines, the rotated triangle
reticle and the `Gfx_DrawTriangleBatch` (`0x14024a4d0`, colour `0x19dd2727`, 3 vertices) —
is the lead reticle under the cursor, not part of the radius. The function also sets
`DAT_147fc6fd7 = 1`, the `MAP_TARGET_TOOL` byte, while a launcher widget is switched on.

`hf-ccu` v0.3.43 draws its shelling radius with exactly this call, centred on
`Player_GetAimPoint` for the selected escadra, with the same style, width, zoom flag and
clip rect, and with the same two colours.

### Marker projection, parallax and the native range circles

See [strategic-map-draw-pipeline.md](strategic-map-draw-pipeline.md) for the reusable
"put an element on the strategic map" recipe (frame order, seams and projection), and
[n7-map-marker-projection.md](../docs/findings/gui-render/native/n7-map-marker-projection.md)
for the full address/formula breakdown. In short:

* At high zoom (`MAP_ZOOM_MODE == 1`) both the `MAP_ESCADRA` GUI marker
  (`0x14030d364`–`0x14030d403`) and the per-ship `MapShipBody` markers add the
  `Gfx_WorldToScreenShaken` (`0x140216bb0`) offset. Its `cameraDistance` comes from
  `MapShipBody_GetAdjustedDepth` (`0x1400f5200`, vtable `+0x1d0`): `Body.z (+0x90c)` minus
  linked escadra altitude (`+0x168`) / 9000 × 0.3. The offset is relative to the shaken view
  centre, so it changes as the camera pans; `Hud_MarkerRenderLayerTimeFade` (`0x1402fc890`)
  caches the final per-ship screen point in `MapShipBody.marker_screen_pos (+0xa40)`.
* `displayLables` (`0x14010a980`) draws the white radar/FCR circle and cyan range circle
  around the projected **raw world anchor** (`fleet+0x150` for self intel), with divisor
  `1.3` in high zoom and `1.0` otherwise, and **without** the parallax offset. Its radius is
  computed in screen pixels from the projected `anchor + (range, 0)` point and passed with
  zoom flag `0`.
* The per-ship map list at `fleet+0x288` / `+0x290` is built by `Escadra_BuildMapShips`
  (`0x1400fe400`), steered by `MapShip_FollowRoute` (`0x1401186a0`), and emptied by
  `Escadra_ClearMapShips` (`0x1400f0f00`). It can trail the logical position and its lead
  cell can carry a formation offset, so following it or its cached screen point does not
  match the displayLables circles.
* `hf-ccu` v0.4.9 mirrors `displayLables`: project `fleet+0x150` with divisor `1.3`/`1.0`
  for the ring centre and arrow origin, divide the ring world radius by the same divisor,
  and submit **before** the map `ps_fisheye` pass (hook `0x14030d620` before its original
  flush) so the ring/arrow share the native markers' barrel warp as well as `ps_main`.

**2026-12-15 note:** `ps_fisheye` (`0x14030d68d`, technique `+0x128`) runs at the
stage-`0x3d` boundary after the flush at `0x14030d620`, warping pre-fisheye target
`0x14800ee78` into `0x14800ee48`. `ps_main` (`0x14030d9b0`, technique `+0x118`) runs in
the stage-`0x3e` block after the flush at `0x14030d935`, before the loop resumes at
`0x14030d727` for layers `0x3f..0x45`. CCU v0.4.9 hooks `0x14030d620` and submits before
its original flush so shelling visuals receive both passes.

## 4. Pixel snapping and map-mode control alignment

`Sprite_PrepareRenderQuad` (`0x1402e02c0`) floors a GUI sprite's final screen point to whole
pixels when all of these hold: the `snapPixels` argument is true (the HUD marker loop passes
true), `Sprite.snapPixels` is nonzero (default `1` from `Sprite_InitDefaultFields`
`0x1402dfc60`), the effective sprite scale is exactly `1.0` on both axes, and the angle is a
multiple of π/2. The floor happens **after** adding `Sprite.position` (`+0x58/+0x5c`) to the
body's projected `screenPos` (`+0x95c/+0x960`).

`MAPMODE_FLEET` rests at screen `(1505.5, 540.0)` in the 1920×1080 frame (panel `base` at
`+0x488/+0x48c` is `(545.5, 0)`, plus screen half extents `(960, 540)`). Its own art sprites are
unit-scale at integer local offsets, so they snap on the grid

```text
panel_snapped_delta = (floor(panel_offset_x + 0.5), floor(panel_offset_y))
panel_offset        = live position (+0x128/+0x12c) - base (+0x488/+0x48c)
```

Two cases matter for mod controls parented to `MAPMODE_FLEET`:

* **Unscaled, unrotated sprites** (the CCU `АРТ.УДАР` button, `button_artillery`) are snapped
  independently. Their resting screen coordinate must have the same fractional phase as the
  panel art: X `.5`, Y `.0`. A button at Y `280.5` floors against the panel's `540.0` exactly
  0.5 px out of phase, so as the native pan shake sweeps a fractional offset the button crosses
  its integer-pixel boundary at a different step than the panel and visibly jitters by 1 px
  relative to it. Put the button at `(1292.5, 280.0)`; it then renders at the same resting
  pixel as before (floor `1292, 280`) and snaps in lockstep with the panel. This was verified
  in game with `hf-ccu v0.5.35`.
* **Scaled sprites** (the two CCU knobs and the shell counter icon are scale `0.5`) fail the
  `finalScale == 1.0` snap test and are drawn at the exact fractional position, so they slide
  subpixel against the panel's stepped art. Do not rely on a fractional phase alone. At the
  render seam (`0x14030d620`, before layer `0x43` is drawn) compute the panel correction

  ```text
  correction_x = floor(panel_offset_x + 0.5) - panel_offset_x
  correction_y = floor(panel_offset_y)        - panel_offset_y
  ```

  and add it to the child body's local position (knobs; both sprites share the body) or to the
  sprite offset (counter icon, keeping its resting screen point an integer such as `(1482, 297)`
  via `COUNTER_ICON_OFFSET = [67.5, -1.0]`). The sprite's final screen point is then
  `rest_integer + panel_snapped_delta`, matching the panel art's integer steps. The native
  `Gui_ApplyMapModePanelShake` pass still owns the panel position; CCU only adjusts its own
  scaled children by the subpixel correction.

This is the same reason native unscaled children on the same panel stay visually glued to the
panel art while a half-pixel-off or scaled custom control appears to jitter only during pan
shake.

## Unknowns

* The shake is **[code]** only. No play test has compared a shaken panel against a
  seam-drawn sprite.
* Whether `FAST_SHAKE_*` is ever non-zero on the strategic map: `UpdateZoom` decays it by
  `x -= x * 1.2` every frame, and the writers were not traced.
* `Gui_RenderElementPass` (`0x14014f370`) did not decompile within the tool timeout (60 s,
  600 s and `force_decompile`). It was read by instruction scan instead: 6,642 instructions,
  12 hits on the `+0x110` / `+0x118` / `+0x11c` / `+0x120` / `+0x98c` offsets. Its control flow
  is still unread, so the element-name dispatch that reaches the two colour writes is only
  partly understood.
* The measured `pnl_shadows` alpha table comes from the PNG in the local Steam install, not
  from the running game. The overlay is static (it is not in the shake list), so a fixed
  table is valid, but the knob positions it was measured against are the mod's.
* `Sprite_PrepareRenderQuad` writes `ambient` to quad `+0x16c`, which
  `highfleet-allies/ally/src/ally_reticles.rs` calls `SPRITE_SCALE` and writes `1.0` to.
  Which of the two the renderer reads is not established.
* Whether `HGE` (`0x143a119e0`) and `newValidHGE` (`0x1439e8670`) hold the same object.
* The cursor body's art is whatever `Gui_ShowCursor` (old name `Gui_ShowCursorTooltip`) was last called with
  (`cursor_main`, `cursor_land`, `cursor_wheel`, `cursor_ruler`, ...). Which function keeps the
  body positioned at the pointer was not traced; `Gui_GetHoveredElementPosition` (`0x140188b00`)
  is used at creation only.
* The stage loop's second pass is behind `QWORD_1403bd0a0._2_1_`, which was not identified; it
  is assumed off in normal play.
