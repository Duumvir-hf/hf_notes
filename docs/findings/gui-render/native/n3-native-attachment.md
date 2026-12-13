# Native attachment and lighting of the overlay art (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date 2026-12-09.
Read-only. Nothing was renamed, plated, commented or saved.

Scope: how the game draws `MAPMODE_FLEET` and the `MAPMODE_MISSILE_TYPE_SELECT` /
`MAPMODE_FUEL_HANDLE` panels and their knob sprites, what a sprite attached to an element
inherits (brightness, stage, visibility), and the concrete native attachment recipe for
CCU's counter, button and knobs.

Status: **complete for the draw/attachment model; two layer/ordering questions stay open**
(§9). Everything below is `[code]` unless tagged otherwise; the in-game symptom statements
come from the parent's 2026-12-09 reconciliation ([04](../04-draw-order-and-symptoms.md)).

## What was read

| address | function (body) | method | result |
|---|---|---|---|
| `0x1401e2300` | `GUI_initializeFleetMapGui` (0x2785) | `disassemble_function`, targeted windows + offset scan | `MAPMODE_FLEET` and the knob children: creation, identifiers, attach, sprites, stages |
| `0x14012b230` | `Panel_Constructor` (0x4d) | disassemble | `MAPMODE_FLEET` is a `Panel`: vtable `0x140362098`, allocation `0xe98` |
| `0x140167310` | `Panel_Draw` (`Panel` vtable `+0x238`) | disassemble | draws the panel **label text** only |
| `0x140202e30` | `Gui_CreateStdChild` (0x110) | decompile | 5x5 `gui_std` child; no sprite, no stage |
| `0x14001be50` | `Body_AddSprite` (0x10c) | decompile | appends/inserts a new `Sprite` into `+0x8c0`; returns it |
| `0x1402dfc60` | `Sprite_InitDefaultFields` | decompile | every default a fresh sprite starts with |
| `0x14002d7b0` | `Body_UpdateHudMarkers` (0x5e2) | decompile | **builds one type-2 HUD marker per sprite, per frame** |
| `0x1402e2170` / `0x1402e21e0` / `0x1402e2190` | `Hud_MarkerInitType1` / `Type2` / `Type4` | decompile | marker descriptor layout |
| `0x1402e0a20` | `Hud_DrawChildMarkerFiltered` (0x1ab) | decompile | **type-2 draw**: `sprite[index]` -> `Sprite_PrepareRenderQuad` |
| `0x1402e11f0` | `Hud_MarkerType2Render` (0x222) | decompile | second type-2 draw (same data, `HGE` submit) |
| `0x1402e1140` | `Hud_MarkerType1Render` (0x4c) | disassemble | type-1 -> body vtable `+0x238` |
| `0x1402e1190` | `Hud_MarkerType4Render` (0x52) | disassemble | type-4 -> body vtable `+0x2c8` (text grid) |
| `0x14030a6b0` | `VideoTask_RenderMapScene` (0x3fb4) | `disassemble_function` windows | both marker loops, shader-float upload, `MAPMODE_FLEET` composite |
| `0x14004dd50` | `Body_UpdateRenderTransform` | disassemble | cached transform block, `+0x954`/`+0x98c` use |
| `0x140033b00` / `0x140033ac0` | `Body_GetInheritedStage` / `_LightShift` | disassemble | stage and opacity accumulate up the master chain |
| `0x140052a10` | `Gui_SetSpriteAnimation` | decompile | swap one sprite's resource by index |
| `0x1401a9170` | `FindGuiElement` | decompile | active-only, sorted, `StrCmp` on `+0xa40` |
| `0x140159440` | `GUI_WheelFunc` | instruction scan (`+0x8c8`) | rotates **every** sprite of the knob element |
| `0x1402e8d40`..`0x1402e8dcf` | `VideoTask_Constructor` | disassemble | builds the two runtime quads `0x14800efb0` / `0x14800efc0` |
| `0x1400839d0` | `RenderTarget_Create` | decompile | those quads wrap render targets, not `.res` animations |
| `0x14030d9b5` | inside `VideoTask_RenderMapScene` | disassemble | the `MAPMODE_FLEET` post-post composite |

Not decompiled, by rule: `Gui_RenderElementPass` `0x14014f370`, `GUI_initializeFleetMapGui`
`0x1401e2300`, `setupPropsSecondaryMapModes` `0x140146840`, `GUI_ClickFunc` `0x14012f120`,
`Screen_UpdateLevelSeria` `0x1402ac970`.

---

## 1. The two surfaces, as objects

### 1.1 `MAPMODE_FLEET` is a `Panel`, and its stage is never set

`GUI_initializeFleetMapGui` allocates `0xe98` bytes at `0x1401e2f03` and runs
`Panel_Constructor` `0x14012b230`, which is `GUI_DefaultConstructor` (`0x14012a910`) plus the vtable write
`0x140362098` (`Panel`) and a `Panel`-only field init. The 12-argument initializer is called
at `0x1401e2f7d` with:

| argument | value | site |
|---|---|---|
| identifier | `"MAPMODE_FLEET"` (`0x14036d050`) | `0x1401e2f73` |
| x | `graphicsFrameWidth * 0.5 - 414.5` (`0x140372594` = 414.5) | `0x1401e2efb` |
| y | `540.0` (`0x14035deb8`) `- graphicsFrameHeight * 0.5` | `0x1401e2edf` |
| width / height | `829.0` (`0x14037264c`) / `1080.0` (`0x140356904`) | `0x1401e2f51`/`0x1401e2f67` |

It is attached to the global root `*(0x147fc6f88)` through root vtable `+0x50` at
`0x1401e2f96`. At 1920x1080 that is `(545.5, 0)` in the centre-origin frame, which the
`hf_ally` GUI dump confirms (`MAPMODE_FLEET[Panel] act=2 pos=(546,11) size=829x1080
vt=0x362098`).

Three backgrounds are added to the same element:

| call | index | resource | sprite `+0x58` / `+0x5c` |
|---|---|---|---|
| `0x1401e2fb9` | `-1` (append) | `"detachment_back"` (`0x14036db20`) | `259.0` / `238.0` |
| `0x1401e3090` | `2` | built string `"fleet_panel_01"` or `_04` (`0x1403c0e1c == 2` swaps the tail) | `338.0` / `2.0` |
| `0x1401e3198` | `0` | `"fleet_panel_04"` (`0x14036db50`) | `-109.0` / `230.0` |

(`Body_AddSprite`'s non-append path assumes `index <= size` — it copies `end[-1]` to `end`,
bumps `end`, then `memmove`s — so the `index = 2` call either found two entries already
present or went through the capacity-growth helper `VectorStride8_InsertValueMemmove`.
Which of the two happened was not traced; for mod code only `-1` is safe, see §6.)

**No write of `+0x8d8` for this element exists in `GUI_initializeFleetMapGui`.** I scanned
every `[r* + 0x8d8]` write in the function: the only values it sets are `0x3f` (three
elements, one of them `MAPMODE_SHADOW` with `+0x8f8 = 0.75`), `0x40` (one), `0x2` (four),
`0x3`, `0x41` and `0xfffffffc` (seven). `MAPMODE_FLEET` keeps the constructor default, and
`Body_InitDefaultFields` does not initialise `+0x8d8` to anything else (`Body_GetInheritedStage`
`0x140033b00` simply starts from it), so its stage is **0**.

Consequence: the panel's own markers land in layer 0, which neither GUI marker loop in the
map scene iterates (§2.3). Its visible art is therefore **not** the element's sprite stack;
it is the composite drawn after the map post-process at `0x14030d9b5` (§1.3).

### 1.2 The two knobs are children of `MAPMODE_FLEET`

The knob elements are created later in the same function, still with `RBX =
MAPMODE_FLEET` (the element created at `0x1401e2f1f`):

| step | `MAPMODE_FUEL_HANDLE` | `MAPMODE_MISSILE_TYPE_SELECT` |
|---|---|---|
| identifier | `0x140365a78` `"MAPMODE_FUEL_HANDLE"` | `0x140365a90` `"MAPMODE_MISSILE_TYPE_SELECT"` |
| allocate `0xe70` + `GUI_DefaultConstructor` | `0x1401e468a` / `0x1401e46a3` | `0x1401e47b5` / `0x1401e47ce` |
| attach to parent (`RBX` vtable `+0x50` = `Add` `0x140019ab0`) | `0x1401e46bf` | `0x1401e47ea` |
| 12-arg initializer | `0x1401e4721`, x `359.0` (`0x140372564`), y `-51.0` (`0x140372764`), 72x72 (`0x140354848`) | `0x1401e4844`, x `-433.0` (`0x1403728c8`), y `105.0` (`0x14035de78`), 72x72 |
| shadow sprite | `Body_AddSprite(el, 0, "radio_switch_01_sh", -1.0f, 0, -1)` at `0x1401e4744`; then `+0x58 += 5.0` (`XMM8`) and `+0x5c += 10.0` (`0x140352818`) at `0x1401e4753` / `0x1401e4769` | `0x1401e4867`..`0x1401e4884` |
| knob sprite | `Body_AddSprite(el, 0, "radio_switch_01", -1.0f, 0, -1)` at `0x1401e478b` | `0x1401e48a6` |
| load + reset strings | `vtable +0x88` `0x1401e4796`, `0x14015cc30` `0x1401e479f` | `0x1401e48b1` / `0x1401e48ba` |
| flag | `+0xa3b = 1` `0x1401e47a4` | `+0xa3b = 1` `0x1401e48bf` |
| stage | `+0x8d8 = 2` `0x1401e47ab` | `+0x8d8 = 2` `0x1401e48c6` |

So the native knob stack is exactly two sprites on one `Gui` child: the
`radio_switch_01_sh` silhouette offset `(+5, +10)`, and `radio_switch_01` itself.

**Slot order, and a correction to the earlier note.** Both `Body_AddSprite` calls pass
`index = 0` (`XOR EDX,EDX` at `0x1401e473f` and `0x1401e4786`), not `-1`. On an empty vector
the first call appends; the second is a genuine insert at slot 0
(`VectorStride8_InsertValueMemmove` `0x140006270` memmoves the old element to slot 1). The
final vector is therefore **[0] = radio_switch_01, [1] = radio_switch_01_sh**: the shadow is
the *higher* slot. `Body_UpdateHudMarkers` appends markers in slot order and the stage loops
draw markers ascending, so the shadow is submitted **after** the knob. The older statement
in `hf_graphics/strategic-map-gui.md` ("`radio_switch_01_sh` is added first, so it is the
lower sprite") is an assumption about the art, not about the draw order; the code says the
opposite. Whether the art is a ring/gradient that only reads as a drop shadow when drawn on
top was not verified in game (`[code]` order, `[guess]` visual).

Their layer is `Body_GetInheritedStage(child, 0) = child->+0x8d8 (2) + parent (0) = 2`, i.e.
they inherit the parent's (unset) stage plus their own 2, exactly like the sibling controls
below.

The sibling controls built into the same parent confirm the pattern: `MAPMODE_MISSILE_FIRE`
(`button_red`, `0x1401e4427`, stage 2), `MAPMODE_INTERCOM` (`button_std`, `0x1401e452f`,
stage 2), `MAPMODE_THRUST_SLIDER` (a `Slider`, `0x1401e462d`), and the panel's own
`fleet_altitude` sprite (`0x1401e464d`).

### 1.3 `MAPMODE_FLEET` is re-drawn by name, after the post, from one built quad

`0x14030d9b5`..`0x14030da75`, read instruction by instruction:

```text
14030d9b5  LEA RCX, "MAPMODE_FLEET"        ; 0x14036d050
14030d9bc  CALL FindGuiElement             ; 0x1401a9170
14030d9c1  RBX = element ; JZ skip         ; hidden when the element is inactive
14030d9cd  local = {90.0f, -312.0f}        ; 0x42b40000 / 0xc39c0000, body-local point
14030d9e5  CALL [element->vtable + 0xe8]   ; Panel virtual, transforms that local point
14030d9ff  CALL Body_ProjectPointToScreen  ; 0x14004ec80 -> screen point
14030da14  CALL D3DEngine_DrawVertices1ToTarget (0x1400835a0)
14030da19  RAX = [0x14800efc0]             ; the built quad
14030da20  [RAX + 0x168] = 6               ; blend state
14030da3b  CALL 0x140172ee0                ; quad field setter (called the sprite Z setter), corner -1
14030da51  CALL 0x1401725c0                ; hgeSprite::Render(quad, x, y)
14030da67  CALL displayShortage (0x1402f84d0)  ; text entries from a stack list at [RBP+0xb0]
14030da75  CALL D3DEngine_FlushAndRestoreDefaultShader
```

`[0x14800efc0]` is written in `VideoTask_Constructor` at `0x1402e8daf`: it is a
`GfxQuad_Constructor` (`0x140171d50`) wrapping the result of HGE vtable `+0x300` ->
`RenderTarget_Create` `0x1400839d0` (a 0x60-byte `RenderTarget : TextureSingle`). The two
built quads `0x14800efb0` / `0x14800efc0` are the frame's render-target composites; the
battle scene draws the first one (`0x140308faf`…`0x14030914a`), the map scene draws the
second here.

**Answer to the brief's question: the `MAPMODE_FLEET` re-draw draws exactly one fixed quad
plus the `displayShortage` text list. It does not walk `+0x8c0`, it does not walk children,
and it does not call `Gui_RenderElementPass`.** It is gated on `FindGuiElement`, i.e. on the
element being present and `+0x48 != 0`, so it inherits the element's *existence* but none of
its sprite/child state.

---

## 2. The sprite vector and who reads it

### 2.1 Layout and writer

`Body+0x8c0` begin, `+0x8c8` end, `+0x8d0` capacity end; element = `Sprite*`, stride 8.
`Body_AddSprite` `0x14001be50` is the only creator:

```text
sprite = New(0x1a8); Sprite_ConstructorDefault(sprite, body->field_0x40)
Sprite_SetAnimationName(sprite, name, asFileName)      ; 0x1402e2030, loads the Animation
*(u32*)(sprite + 0x114) = index                   ; "joints+4" in Ghidra's struct
Hud_MarkerSetTextFields(sprite, float)            ; 0x1402e21b0 -> sprite+0xdc
index == -1 ? push_back : insert_at(index)        ; returns sprite in RAX
```

A fresh sprite is fully "on": `Sprite_InitDefaultFields` `0x1402dfc60` writes
`+0x114 = 0` (stage offset), `+0x118..+0x124 = 1.0` (colour), `+0x128 = 1.0` (opacity),
`+0xdc = -1.0`, `+0xd4 = 2` (alpha blend), `+0x48 = 0`, `+0x50 = 0`.

### 2.2 Draw: one type-2 HUD marker per sprite

`Body_UpdateHudMarkers` `0x14002d7b0` is the body virtual `+0xb0`. Per frame
(`initialise == 0`) it:

1. returns immediately when `opacity (+0x8f8) <= 0`;
2. computes the body layer
   `L = clamp(Body_GetInheritedStage(0) + 4*floor(+0x9b8) + sprite->+0x114, 0, 0x45)`;
3. for **every** sprite with `sprite->+0x128 != 0`:
   `Hud_MarkerInitType2(&g_pHudMarkerTable[L][count++], body, spriteIndex, 1.0 - 0.05*dL)`
   (the `sprite->+0x50 & 1` branch selects the clamped *upper* bound instead of the raw
   layer, so a "tall" sprite spans down from `0x3c`);
4. adds one type-4 marker for `CODE_GUI` nodes and one type-1 marker for the body at
   `max(layer used)`;
5. recurses into children through `Node_ChildCallB0` with the same flag.

Table `g_pHudMarkerTable` `0x143faa680`; per-layer counts `g_nHudMarkerCounts`
`0x1403a51160 + layer*4`; 40 000 entries per layer, 24 bytes each.

Marker descriptor (`Hud_MarkerInitType1/2/4` `0x1402e2170` / `0x1402e21e0` / `0x1402e2190`):

| offset | field | set by |
|---|---|---|
| `+0x00` | type (`1`, `2`, `4`) | init |
| `+0x08` | owner `Body*` | init |
| `+0x10` | sprite index (`0` for types 1/4) | init |
| `+0x14` | scale (float bits, `1.0`) | init |

Dispatch (each function re-tests the type, so the scene can call all of them per entry):

| type | renderer | what it draws |
|---|---|---|
| 2 | `Hud_DrawChildMarkerFiltered` `0x1402e0a20` (and `Hud_MarkerType2Render` `0x1402e11f0`) | `sprite = body->sprites[index]`, then `Sprite_PrepareRenderQuad(sprite, out, body, &screenPos, angle, &matrix, &scale, zoomScale, opacity, &sprite->+0x118, …)` and `HGE vtable +0x2e0` |
| 1 | `Hud_MarkerType1Render` `0x1402e1140` | `body->vtable[+0x238](body, XMM1)` — for a `Panel` that is `Panel_Draw` `0x140167310`, the label text |
| 4 | `Hud_MarkerType4Render` `0x1402e1190` | `body->vtable[+0x2c8]` — the text grid `+0xb78` |

`Hud_DrawChildMarkerFiltered` also writes the layer scalar into the sprite
(`*(u32*)(sprite+0x48) = param3`) and into every 0x58-byte record of
`sprite+0x178..+0x180` at `+8`. Semantics of that scalar not resolved (§9, item 5).

### 2.3 Where the loops are, relative to the post-process

`VideoTask_RenderMapScene` iterates the marker table twice, both **before** the map
post-process at `0x14030d9b0`:

| loop | layers | index | bound test |
|---|---|---|---|
| A | `0x28..0x3b` | `0x14030c3e1` (`EDI=0`), base `RSI` pre-offset to layer 0x28 | `CMP R15D,0x3c` at `0x14030c626` (`JL`) |
| B | `0x3c..0x45` | `0x14030cea6` (`MOV EDI,0x3c`) | `CMP EDI,0x46` at `0x14030d73b` (`JGE` out) |

Each entry goes through: `Body_UpdateRenderTransform(entry->body, stamp)` ->
`Hud_MarkerType4Render` -> `Hud_DrawChildMarkerFiltered` -> `Hud_MarkerType1Render`
(loop B and loop A use the same order; loop A also calls `Hud_MarkerType2Render` with the
layer pulse in `XMM6`).

**Layers `0..0x27` are not iterated by this scene at all.** That is the structural reason
the `MAPMODE_FLEET` element (layer 0) needs the bespoke composite, and the reason a sprite
attached to an element whose inherited layer is below `0x28` would never be drawn here.

Both loops run **before** the map post-process, so every sprite they draw is inside it and
gets the frame's `brightness` / `contrast` / `glitchPower` / `isOffsetY` / `screen_on`.
`MAPMODE_SHADOW` (layer `0x3f`, `opacity 0.75`, pure black, created at `0x1401e28f2`) is
drawn in loop B *after* loop A, so everything in loop A and the `0x3c..0x3e` part of B is
multiplied by `1 - 0.75*alpha` under it.

---

## 3. What a sprite attached to an element inherits

### 3.1 The transform block

`Body_UpdateRenderTransform` `0x14004dd50` runs **once per body per frame** (it early-outs
when `+0x958` equals the stamp) and caches, in the body:

| field | meaning |
|---|---|
| `+0x95c` / `+0x960` | projected screen position |
| `+0x96c` | angle |
| `+0x970..+0x97c` | rotation matrix |
| `+0x980` / `+0x984` | scale X / Y (`+0x90c` folded in up the chain) |
| `+0x988` | `ZOOM_LEVEL * 0.142857` when scalable, else `1.0` |
| `+0x98c` | `+0x8f8 * every ancestor's +0x8f8` (`Body_GetInheritedLightShift` `0x140033ac0`) |

Every type-2 marker draw passes exactly these fields (`&body->+0x95c`, `+0x96c`,
`&body->+0x970`, `&+0x980`, `+0x988`, `+0x98c`) plus `&sprite->+0x118` into
`Sprite_PrepareRenderQuad`. A sprite of a body therefore inherits **the body's position,
rotation, scale, zoom scale and the full opacity chain** with no per-sprite effort.

### 3.2 `+0x954` -> `floatParam1` of both map HUD shaders

Immediately after the transform call, loop B does:

```text
14030d2e7  RDX = body
14030d2ea  XMM6  = [RDX+0x95c]   XMM8  = [RDX+0x960]
14030d2fb  XMM9  = [RDX+0x980]   XMM10 = [RDX+0x984]   XMM11 = [RDX+0x90c]
14030d316  RDX = body + 0x954
14030d31d  RCX = [0x143a13a20] ; RCX = [RCX+0x1c0] ; CALL Property_SetFloat (0x1400a0010)
14030d333  RDX = body + 0x954
14030d33a  RCX = [0x143a13a30] ; RCX = [RCX+0x1c0] ; CALL Property_SetFloat
```

So `Body+0x954` is uploaded, **per marker body, right before that body's markers are
drawn**, into `floatParam1` of the two map HUD shaders `0x143a13a20` and `0x143a13a30`.
`Body_InitDefaultFields` writes `1.0` at `0x140049b43`; the GUI builders that care write
`0.0` (`Gui_ShowCursorTooltip` `0x1401c5c9d`, `Gui_ShowHelpIcon` `0x1401ff1ac`) or `0.5`
(`Dialog_BuildBriefingPanel`, `Radio_BuildContactMessage`). `MapMode_BindCargoPanel` also
writes `+0x954` at `0x140270641` / `0x1402707aa` (element not identified).

This is why `hf-ccu`'s stage detour resets `floatParam1` to `0.0` before submitting seam
sprites: at the moment the detour fires (inside `Body_UpdateRenderTransform` at the
`0x14030d2e2` call), the *previous* body's `+0x954` is still bound. A sprite that is a real
member of the body is uploaded with **its own body's** value — the game does it for you.

### 3.3 Ambient cannot change a GUI panel

`Sprite_PrepareRenderQuad` `0x1402e02c0` writes
`quad+0x16c = clamp(sprite->+0x12c + body->+0xa14, 1.0)`. GUI builders write
`body->+0xa14 = 1.0` (`Body_ConfigureGuiShell` `0x14016a406`, `Shell_Constructor`), and a
fresh sprite has `+0x12c = 0.0`, so the clamp saturates at `1.0` and the deferred lighting
grid contributes nothing. The scene light grid, `lightPow` (`+0x92c`) and the day/night sky
ramp therefore cannot explain a brightness difference between two GUI sprites.

The only per-sprite colour inputs are `sprite->+0x118` RGB (multiplied), `sprite->+0x128`
opacity, `body->+0x98c` inherited opacity, and the blend byte `+0xd4`.

### 3.4 Why the seam knobs get the wrong brightness and the panel does not

Ranked, all confirmed unless marked:

1. **Different draw sites.** The native panel art is composited at `0x14030d9b5`, i.e.
   *after* the map post (`0x14030d9b0`) and *above* `MAPMODE_SHADOW` (`0x3f`). Everything a
   seam draws from `Body_UpdateRenderTransform` (`0x14030d2e7`) or M11 (`0x14030dae4`) is
   either inside the post (stage detour) or outside it (M11) — never at the panel's own
   point in the frame.
2. **`MAPMODE_SHADOW`.** The knobs' layer (2, via parent 0 + own 2) sits under the
   `0x3f` overlay, so their atlas art is multiplied by `1 - 0.75*alpha` wherever
   `pnl_shadows` is opaque. The panel composite is drawn above it.
3. **`MAPMODE_SHADOW` shape.** Its lower edge runs through the knob region, so no single
   seam tint is right across a knob — `hf-ccu`'s `0xff999999` is a compromise, not a match.
4. **`+0x954` / `floatParam1`.** A seam sprite must reset the shader float or inherit the
   previous element's highlight value; a native sprite gets its body's value.
5. **Post-process state.** The knobs are inside `brightness 0.9 / contrast 1.2 /
   glitchPower / screen_on`, so their absolute level moves with landing, take-off and hits.
   A seam sprite at M11 is outside that and a seam sprite at the stage detour is inside it —
   the two can never be made to agree for both the panel and the knobs.

A sprite that is a real member of the element's `+0x8c0` vector inherits 1-5 by
construction: same body, same layer, same opacity chain, same `+0x954`, same side of the
post. **That is the whole native answer.**

---

## 4. The four attachment options

| option | mechanism | inherits lighting | inherits stage/layer | inherits visibility | inherits destruction | verdict |
|---|---|---|---|---|---|---|
| **a. append a sprite** | `Body_AddSprite(element, idx, name, -1.0f, 0, -1)` -> `+0x8c0` | yes (same body, same marker) | yes (element's layer; `sprite+0x114` can shift it) | yes (`+0x48`, `+0x8f8`, `+0x98c`) | yes (body dtor frees the vector) | **recommended for art on an element that is itself drawn** |
| **b. native child `Gui`** | `Gui_CreateStdChild` `0x140202e30`, or `New(0xe70)`+`GUI_DefaultConstructor` `0x14012a910`+parent `vtable+0x50`+12-arg init; set `+0x8d8` yourself | yes (child of the same body; own `+0x954` default 0) | yes, **plus its own** `+0x8d8` (parent's stage is 0 here, so set 2 to match the knobs) | yes (parent opacity chain, parent active gate) | yes (parent death kills children; `KillAndQueueDead` `0x1402805e0`) | **recommended when the art must not touch a vanilla element** |
| **c. swap an existing sprite's art** | `Gui_SetSpriteAnimation(element, name, index, false, 0.0f)` `0x140052a10` | yes (identical) | yes | yes | n/a | good for *replacing* vanilla knob/button art, not for adding |
| **d. hook the element's draw** | detour `vtable+0x350` / `+0x238` | no (you own the submission) | no | no | no | **not needed**; the only per-element content dispatch (`Gui_RenderElementPass`) has no branch for these identifiers (`MAPMODE_FLEET`, `MAPMODE_FUEL_HANDLE`, `MAPMODE_MISSILE_TYPE_SELECT` are all absent from its switch) |

Notes per option:

* **(a)** `Body_AddSprite` *appends*, so call it once per element build and keep the
  returned `Sprite*` for later `Gui_SetSpriteAnimation`/field edits. A second call is a
  second sprite (two copies, shimmer). Position is body-local: write `sprite+0x58` /
  `+0x5c` exactly as the native shadow does.
  **Side effect:** `GUI_WheelFunc` `0x140159440` rotates *every* sprite of
  `MAPMODE_FUEL_HANDLE` / `MAPMODE_MISSILE_TYPE_SELECT` (it walks `+0x8c0..+0x8c8` and adds
  to `sprite+0x60`). Art appended to the knob element turns with the vanilla knob — good for
  a knob face, bad for a fixed plate. Append to a *different* element of the same panel if
  the art must stay put.
* **(b)** `Gui_CreateStdChild` attaches through the parent's `vtable+0x50` and then runs the
  12-argument initializer with `5.0 x 5.0`, `"gui_std"` family and `"flash_large_shadow"`.
  It adds **no sprite** and **no stage**; both must be set afterwards. It returns `void`, so
  to get the child pointer use `FindGuiElement(name)` (it is attached before returning) or
  build it by hand. Attaching a child does not move the parent's own art.
* **(c)** Reuses the vanilla slots: slot 0 is `radio_switch_01` and slot 1 its shadow
  (see §1.2). Swapping slot 0 changes the visible knob; the shadow keeps its `(+5,+10)`
  offset in slot 1. The call also does a
  `Sprite_Load`, so a missing resource leaves the sprite blank rather than crashing.
* **(d)** Not just unnecessary but wrong: `Gui_RenderElementPass` is an identifier switch and
  the three identifiers have no branch. Detouring `Panel_Draw` (`+0x238`) only replaces the
  panel's label text, not its art.

---

## 5. Concrete recipe

### 5.1 Element lookup and identifier rules

* `FindGuiElement(char* name)` `0x1401a9170` walks the sorted `GUI_ELEMENTS` list
  (`head 0x143a13ac8`, count `0x143a13ad0`; node `+0` next, `+0x10` object), returns the
  first element with `+0x48 != 0` and `StrCmp(element+0xa40, name) == 0`, and stops early
  once the list has passed the name. It works for heap-backed names because `StrCmp`
  understands the native string; it does **not** reject state `1` (dying), so verify
  `*(i32*)(el+0x48) >= 2` before use, and never cache the pointer across a screen rebuild.
* Identifier storage: data `+0xa40`, length `+0xa50`, capacity `+0xa58`. Capacity `> 15`
  means `+0xa40` is a heap pointer. Keep invented identifiers **<= 15 characters** or read
  the pointer form; a `cstr_is` on inline bytes silently never matches a long vanilla name
  (`MAPMODE_INSTRUMENTS` = 19, `MAPMODE_MISSILE_TYPE_SELECT` = 25).
* `MAPMODE_FUEL_HANDLE`, `MAPMODE_MISSILE_TYPE_SELECT`, `MAPMODE_FLEET` are all
  `FindGuiElement`-visible (the dump shows them active with `act=2`).

### 5.2 Knobs — recommended native route

Two equivalent shapes; pick by whether the art should turn with the vanilla knob.

**K1 (own child, art independent of the vanilla knob).** Parent `MAPMODE_FLEET`:

```text
parent = FindGuiElement("MAPMODE_FLEET")        ; 0x1401a9170, verify +0x48 >= 2
child  = New(0xe70)                             ; 0x140334094
         GUI_DefaultConstructor(child, 0)                        ; 0x14012a910
         parent->vtable[+0x50](parent, child, 0, 0)      ; 0x140019ab0 = Node::Add
         child->vtable[+0x2c0](child, "CCU_KNOB_L", x, y, 72.0f, 72.0f,
                               text, "gui_std", "gui_std_focus", "gui_std_click",
                               "flash_large_shadow", 1.0f)   ; 12 args, see 03
         ; or, if a 5x5 gui_std child is enough:
         ; Gui_CreateStdChild(parent, "CCU_KNOB_L", x, y)  0x140202e30 (4 args, no stack)
shadow = Body_AddSprite(child, 0, "radio_switch_01_sh", -1.0f, 0, -1)   ; 0x14001be50
         shadow->+0x58 += 5.0f ; shadow->+0x5c += 10.0f
         Body_AddSprite(child, 0, "radio_switch_01", -1.0f, 0, -1)
         child->vtable[+0x88](child)            ; 0x140163110 GUI::Load
         resetGuiStrings(child)                 ; 0x14015cc30
         child->+0x8d8 = 2                      ; same layer as the vanilla knobs
```

`Body_AddSprite` takes **6** arguments: `RCX body`, `EDX index`, `R8 name`,
`XMM3 -1.0f`, `[rsp+0x20] u8 asFileName = 0`, `[rsp+0x28] i32 insert = -1`. Passing five
lets the insert index come from stale stack (see 03).

With `index = 0` on both calls this reproduces the native slot order exactly
(`[0]` knob, `[1]` shadow, shadow drawn last). With `index = -1` on both the order is
reversed (`[0]` shadow, `[1]` knob) — visually the classical drop shadow. Pick one and keep
it: a mixture of the two conventions is the only thing that changes the look.

**K2 (append to the vanilla knob element, art turns with it).**

```text
el = FindGuiElement("MAPMODE_FUEL_HANDLE")      ; or MAPMODE_MISSILE_TYPE_SELECT
s  = Body_AddSprite(el, -1, "<art>", -1.0f, 0, -1)
s->+0x58 = <body-local x> ; s->+0x5c = <body-local y> ; s->+0x124 = alpha if needed
el->vtable[+0x88](el)                            ; reload once
```

Then the sprite is one more type-2 marker at the knob element's layer, with the element's
`+0x98c`, `+0x954`, stage and active state, and is rotated by the game's own wheel handler.

Do **not** append sprites to `MAPMODE_FLEET` itself: its stage is 0, its own sprites are
never drawn by the marker loops, and its art is the post-post composite. Parenting a child
to it (K1) is fine and is what its own controls do; *putting art into its vector* is not.

### 5.3 Counter and button on `MAPMODE_FLEET`

The panel's visible pixels come from the composite at `0x14030d9b5` (after the post, above
`MAPMODE_SHADOW`). Nothing that is a sprite or child of the element is drawn at that point,
so **a native sprite/child cannot match the panel's brightness** — it will be drawn in the
marker loops, before the post. The honest options:

| route | brightness match | notes |
|---|---|---|
| M11 seam `0x14030dae4` (current CCU fallback) | **yes** (after `0x14030d9b5`, before the shade) | outside the post, inside the ESC shade; above the cursor, so the `Hud_DrawSpriteAt` re-submit for the pointer still applies |
| stage detour `0x14030d2e7` | no (inside the post) | only correct if the panel were also inside it |
| sprite/child of `MAPMODE_FLEET` | no | drawn in the marker loops (if at all; layer 0 is below both loops) |
| the composite block itself | yes | would need a second hard-coded quad/text draw in `VideoTask_RenderMapScene`; not an attachment API |

So for the counter and the button the native answer is: **they are not attachable to
`MAPMODE_FLEET`; keep them on the M11 seam**, which is the same side of the post as the
panel. What *can* be made native there is the *text*: `Panel_Draw` `0x140167310` draws the
element's label from `+0xca8`/`+0xce8` with the font at `+0xd88`, scale `+0xda8`,
colour from `+0xa8c` and alpha `+0x98c` — but a `Panel`'s type-1 marker is also in layer 0,
so it too is only drawn if the panel's stage is raised. Treat that as an open experiment,
not a proven route.

### 5.4 Keeping it hidden and lit exactly like the panel

* Hidden when the panel is hidden: the child/sprite is under the parent's `+0x48` and
  `+0x8f8`; setting the parent to `+0x48 = 0` removes it from the marker set in the same
  frame (`Body_UpdateHudMarkers` returns when `opacity <= 0`, and the loops call
  `Node_IsStateActive` -> `+0x48 >= 2` before the transform).
* Dimmed by the ESC shade: yes, both loops are before `0x14030db31`.
* Dimmed by `MAPMODE_SHADOW`: yes, if the layer is below `0x3f` (layer 2 is).
* Shaken with the panel: yes — `Gui_ApplyMapModePanelShake` `0x1402641f0` moves the body
  (`setXposYpos` on `+0x128`), and children/sprites follow the body.
* No manual tint, no `floatParam1` juggling, no frame-stamp bookkeeping.

---

## 6. Risks and lifetime

| risk | mechanism | mitigation |
|---|---|---|
| duplicate sprites | `Body_AddSprite` allocates a new `Sprite` every call, including `insert = -1` | call once per element build; keep the returned pointer; re-use via `Gui_SetSpriteAnimation` `0x140052a10` |
| vector corruption on insert | `index != -1` path does `end[-1]` copy + `memmove` and assumes `index <= size` | only use `-1`, or clamp against `(+0x8c8 - +0x8c0)/8` |
| stale element pointer | rebuild destroys the element and its children; `FindGuiElement` skips inactive | re-find every use; never cache across a rebuild |
| child outlives its parent | a hidden child (`+0x48 = 0`) is skipped by `KillAndQueueDead` `0x1402805e0` | do not hide a mod child that must die with the parent, or re-show it before the parent dies |
| art rotated unexpectedly | `GUI_WheelFunc` `0x140159440` rotates all sprites of the knob elements | attach to a non-knob element, or accept the rotation |
| art not drawn at all | inherited layer below `0x28` (no loop) or `sprite+0x128 == 0` | keep the element's stage as the vanilla siblings have it (2 here); leave sprite opacity at 1.0 |
| shared resource tint | `Sprite_PrepareRenderQuad` writes colour/ambient into the shared `Animation` object on every draw | save/restore `sprite+0x118..+0x124` if tinting a *shared* animation (CCU does this today for `radio_switch_01`) |
| wrong resource | `Sprite_SetAnimationName` stores a null animation handle at `+0x78` if the name is unknown; `Sprite_PrepareRenderQuad` then draws nothing | check `sprite+0x78` after `GUI::Load` |

Nothing here needs `Body_ConfigureGuiShell` to be called from a Patchy callback. If the
12-argument initializer is needed, call it from a normal `extern "win64"` function pointer
(its own frame supplies the 0x40 bytes of stack arguments) or use `Gui_CreateStdChild`,
which has no stack arguments.

---

## 7. Confirmed / uncertain

Confirmed `[code]`:

1. `MAPMODE_FLEET` is a `Panel` (vtable `0x140362098`, `0xe98` bytes), created at
   `0x1401e2f03`..`0x1401e2f96`, with three backgrounds (`detachment_back`,
   `fleet_panel_01|_04`, `fleet_panel_04`) and **no stage write** -> stage 0.
2. `MAPMODE_FUEL_HANDLE` and `MAPMODE_MISSILE_TYPE_SELECT` are `Gui` **children of
   `MAPMODE_FLEET`**, 72x72, stages 2, each carrying `radio_switch_01` (slot 0) and
   `radio_switch_01_sh` (slot 1, offset +5/+10) — shadow created first, inserted second.
3. A body's sprite stack is drawn as one **type-2 HUD marker per sprite**, built every
   frame by `Body_UpdateHudMarkers` `0x14002d7b0`, at layer
   `clamp(inherited stage + 4*floor + sprite+0x114, 0, 0x45)`.
4. Marker layout: `+0` type, `+8` owner, `+0x10` index, `+0x14` scale
   (`Hud_MarkerInitType1/2/4`).
5. Type 2 -> `Hud_DrawChildMarkerFiltered` `0x1402e0a20` /
   `Hud_MarkerType2Render` `0x1402e11f0`, which fetch `body->sprites[index]` and call
   `Sprite_PrepareRenderQuad` with `body+0x95c/0x960/0x96c/0x970/0x980/0x984/0x988/0x98c`
   and `sprite+0x118`.
6. The map scene iterates GUI markers for layers **0x28..0x3b** (`0x14030c3e1`) and
   **0x3c..0x45** (`0x14030cea6`), both before the map post at `0x14030d9b0`.
7. `Body+0x954` is uploaded into `floatParam1` (`+0x1c0`) of `0x143a13a20` and
   `0x143a13a30` per marker body, immediately after its transform (`0x14030d31d`,
   `0x14030d33a`).
8. The `MAPMODE_FLEET` post-post block (`0x14030d9b5`) draws **one built quad**
   `[0x14800efc0]` (a `RenderTarget_Create` result wrapped by `GfxQuad_Constructor`) plus
   `displayShortage` `0x1402f84d0`; it does not walk sprites or children.
9. `Body_AddSprite` `0x14001be50` appends/inserts into `+0x8c0`, writes the index to
   `sprite+0x114`, and returns the `Sprite*`.
10. `Gui_CreateStdChild` `0x140202e30` creates a 5x5 `gui_std` child with **no sprite and no
    stage**, attached through the parent's `vtable+0x50`.
11. `GUI_WheelFunc` `0x140159440` iterates the whole sprite vector of the knob
    elements (writes `sprite+0x60`).

Uncertain / not read:

* **Layer 0..0x27.** Neither marker loop covers it. `MAPMODE_FLEET` (0) and the knobs (2)
  therefore cannot be drawn by the map scene as markers — yet the knobs are visible in game.
  Either some other renderer draws the low layer band, or the panel subtree reaches the
  screen through the `0x14800efc0` composite. I did not find the render-target *write* side.
  (This does not affect the recipe's correctness: a sprite of a drawn element is drawn with
  it, by whatever pass draws it.)
* What `Hud_DrawChildMarkerFiltered`'s layer scalar (`sprite+0x48`, vertex record `+8`) is.
  It is `Progress_GetFractionFromPair(layer, 0)` (`0x140216450`,
  `((0x46-layer)*100+10)/7020`), a monotone per-layer value; it is stored into the sprite,
  not read back in either renderer read here.
* The content and bind order of the render targets behind `0x14800efb0` / `0x14800efc0`;
  `0x1400835a0` (`D3DEngine_DrawVertices1ToTarget`) is called just before the composite.
* Whether `Panel_Draw`'s label (layer 0) can be used for the counter if the panel's stage is
  raised — untested.
* Exact in-game layer of the knobs (assumed `parent 0 + own 2`; only inheritance arithmetic
  is proven).

---

## 8. Rename and improvement suggestions

Recorded only; nothing applied.

| address | current | suggestion | evidence |
|---|---|---|---|
| `0x14030d9b5` region | none | `MapScene_DrawFleetPanelComposite` | `FindGuiElement("MAPMODE_FLEET")` + one built quad + `displayShortage` |
| `0x14800efc0` | `DAT_14800efc0` | `g_pFleetPanelQuad` | written in `VideoTask_Constructor` `0x1402e8daf` from `GfxQuad_Constructor` over `RenderTarget_Create` |
| `0x1402e0a20` | `Hud_DrawChildMarkerFiltered` | `Hud_RenderSpriteMarker` | draws `body->sprites[index]`; "child" is misleading |
| `0x1402e11f0` | `Hud_MarkerType2Render` | `Hud_RenderSpriteMarkerDirect` | same data as above, submits through `HGE` inline |
| `0x14002d7b0` | `Body_UpdateHudMarkers` | keep; plate "one type-2 marker per sprite" | decompiled body |
| `0x140216450` | `Progress_GetFractionFromPair` | `MapScene_GetLayerFade` (if that is what it is) | called with the layer index in both marker loops |

Two corrections to existing pages:

* `04`/`00` call `body+0x8b8` "the first sprite". It is the body's **mask sprite**
  (`Body_UpdateHudMarkers` tests `this->mask != 0` and P1 `0x14030ba3e` draws exactly that
  one sprite). The rest of the stack is drawn by type-2 markers, not by P1.
* `00` §1 states "P2 draws the per-identifier content" but implies sprites come from P1.
  For GUI elements the sprite stack is P1-*only if* it has a mask sprite; normal GUI sprites
  are type-2 markers in the two stage loops.

---

## 9. Remaining questions

1. Which renderer draws GUI marker layers `0..0x27` (the cockpit band that contains
   `MAPMODE_FLEET` at 0 and the knobs at 2)? Candidates: `VideoTask_RenderMenuScene`
   `0x14030f250`, the `Scene_RenderView` path `0x1402fb1e1`, or the render-target pass
   behind `0x14800efc0`.
2. Whether the `0x14800efc0` render target contains the panel subtree (knobs included) or
   only a snapshot of the panel art. Answering this decides whether the knobs are outside
   the map post as well, i.e. whether a seam sprite could ever match them.
3. The meaning of `Body+0x954` beyond "per-body shader float": which values besides
   `0.0`/`0.5`/`1.0` are written during normal map play.
4. Whether `Panel_Draw` `0x140167310` is reached for `MAPMODE_FLEET` at all (it would need
   a marker in a drawn layer).
5. `GUI_WheelFunc`'s exact per-element sprite loop for the two knob identifiers
   (the `+0x8c8` reads are there; the per-element branch was not disassembled).
