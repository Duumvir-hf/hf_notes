# The ship panel's render pass: the target clear, the three composites and the sprite path (1.163)

Status: **read statically** in the 1.163 Ghidra program on 2026-11-29 (`Highfleet.exe.unpacked.exe`,
base `0x140000000`), cross-checked against `hf-dynamic-hud` play logs
(`Highfleetcracked_2026-11-29_08-22-50.log`), and **the clear fix is verified in game** (user,
2026-11-29: "the panels are now gone"). Companion pages: [the panels and how to add
more](battle-ship-panels.md), [HUD and render targets](hud-and-panels.md), [the sprite blend
byte](sprite-blend-byte.md). Tags: legend in `../README.md`.

This page exists because a whole suite of wrong hypotheses about the panels' backdrop ("the noise
layer", "the composites", "a stale render target", "the part loop") survived eleven releases of a mod
before a cheap draw probe and a careful read of one engine helper settled it.
The answer is at [The backdrop is a clear](#the-backdrop-is-a-clear): the game clears the panel's
render target to `0xff323c3c` every frame with `ID3D11DeviceContext::ClearRenderTargetView`.

## What one `DrawBattleShipPanel` call does, in order

`DrawBattleShipPanel` (`0x1402fde80`, body to `0x140300518`), called twice per battle frame (own ship
mode 2 at `0x140309ab4`, target mode 3 at `0x140309b55`):

| # | site | what |
|---|---|---|
| 1 | `0x1402fdfc2` | `Gfx_DrawScreenRect` (`0x1402ee520`) builds the panel's **350 x 300 ortho matrix** (scale y -1, translate y +300, ortho off-centre `0..350` x `0..300`), then the screen-rect object's vtable slot `+0x80` receives it |
| 2 | `0x1402fdffd` | `MOV R8D, 0xff323c3c` - the colour argument of the next call |
| 3 | `0x1402fe00d` | `D3DEngine_SetVertexColor(engine, surface, 0xff323c3c)` - **really a clear of the panel target** (see below) |
| 4 | `0x1402fe01c` | `Gfx_ClearDepthBuffer(engine, depth_surface)` - `ClearDepthStencilView(*(depth + 8), 1, 1.0, 0)` |
| 5 | `0x1402fe1e0` | `composite pre`: `DrawVertices1(engine, [0x143a13980], surface, 0, 0)` |
| 6 | part loop | one quad per HUD marker of the panel's ship, layers 1..39, `blend 0x6` (see [the panels page](battle-ship-panels.md)) |
| 7 | `0x1402fe760` | `composite mid`: `DrawVertices1ToTarget(engine, surface, 0, resize = true)` - **the one a real battle runs** |
| 8 | after 7 | the panel text: `Gui_LookupStringByKey` `0x1401ae090` and friends, in the space that step 7 set up |
| 9 | `0x140300323` | `composite post`: the same `DrawVertices1ToTarget` - reached only from the branch whose player loop found **no player at all**, i.e. dead code in a real battle |
| 10 | `0x1402f7f00` | `DrawNoiseHudOverlay(0, 0, 350, 300)` - `noise_01` plus the three noise strips over everything |

Full call inventory of the function (2026-11-29 disassembly, 2282 instructions, 196 calls): three
composite sites, the part loop (`Hud_DrawChildMarker` `0x1402e08b0` + `Hud_DrawQueuedSprite`
`0x1402e0cf0`), `DrawNoiseHudOverlay`, one `Array_Resize40` (`0x1402e69c0`), and the rest text/string
work.

## The backdrop is a clear

`D3DEngine_SetVertexColor` (`0x1400837a0`) is a misnomer carried over from the pre-release build; it is
`D3DEngine_ClearTarget(engine, target, argb)`:

```
context = *(engine + 0x20)                                   // ID3D11DeviceContext
context->vtable[+0x190](context, *(target + 0x58), &rgba)    // ClearRenderTargetView(view, colour)
```

The address chain, in the order it was derived:

| fact | evidence |
|---|---|
| the device context is `*(engine + 0x20)`, the device is `*(engine + 0x18)` | `Gfx_ClearDepthBuffer` `0x140083760` calls `ClearDepthStencilView(*(hge + 0x20), *(record + 8), 1, 1.0, 0)`; `Render_SetRasterizerState` `0x1400863c0` creates blend states on `*(engine + 0x18)` and binds them on `*(engine + 0x20)` |
| a **colour** target record keeps its view at **`+0x58`**, a **depth** record at `+8` | `0x1400837a0` passes `*(param_2 + 0x58)`; `0x140083760` passes `*(param_2 + 8)` |
| `ClearRenderTargetView` = vtable `+0x190` | three slots below the `ClearDepthStencilView` (`+0x1a8`) the game calls, i.e. `ID3D11DeviceContext` indices 50..53 |
| the colour is `0xff323c3c` | `MOV R8D, 0xff323c3c` at `0x1402fdffd`, six bytes `41 b8 3c 3c 32 ff` |
| it is called once per panel, at the panel's entry | `0x1402fe00d`, argument `RSI` = the panel's colour surface (`[0x14800efa8]`, `[0x14800efb8]`) |

The colour is the plate the panels show: `(50, 60, 60)`.
Measured in game with **every atlas blank** it is exactly `(50, 60, 60)`; measured in play with the
scanline layer removed it is about `(75, 90, 90)`, the same R:G ratio, because the additive sprite
compositing adds it to whatever is behind.

**Why the attribution kept failing.** The plate is not drawn, so no draw-level investigation could see
it: skipping the noise layer, the composites, the part markers and the whole target content changed
nothing, a per-draw log inside a live panel render showed only the clear, the `pre` composite and
`100x100`/`70x70` part quads, and the mod's own clear of the target had no effect because the game
clears it again immediately afterwards.

**How to remove it.** Patch the instruction's immediate to zero - `41 b8 00 00 00 00` at
`0x1402fdffd` (immediate at `0x1402fdfff`) - and the game clears the panel to transparent black, so the
target carries only the schematic and the text.
Verify the whole six-byte instruction before writing it; `hf-dynamic-hud` 1.2.0 does exactly this and
its additive composite then adds only those bright pixels to the level art.

The pre-release cockpit the art comes from had no plate, which is why a recomposed dashboard wants the
clear transparent.

## The three full-panel composites

All three are **one-vertex submissions**, not quad draws:
`D3DEngine_SubmitVertices` (`0x1400830f0`) takes a single vertex record and **switches the engine's
current shader (`engine + 0x1a0`) to its second argument**; the shader expands that one vertex over its
own rect.

| helper | arguments | second argument is |
|---|---|---|
| `D3DEngine_DrawVertices1` `0x1400834e0` | `(engine, object, src, arg4, flag)`; `src + 0x58` is the vertex, `src`'s vtable `+8`/`+0x10` the size | the **shader** |
| `D3DEngine_DrawVertices1ToTarget` `0x1400835a0` | `(engine, src, state, resize)` | 0, meaning the default shader at `engine + 0x228` |

Consequences worth knowing:

* `engine + 0x228` is `ShaderDefault` (vtable `0x1403570c8`), the same object the dashboards swap in for
  their own batches - so the "render target at `+0x228`" wording in older notes is wrong.
* `[0x143a13980]` is a **screen-rect shader instance**, not a "pre-built full-screen quad": its slot
  `+0x80` receives the matrix that `Gfx_DrawScreenRect` builds (row 1 above), and the `pre` composite
  draws the panel through it.
* the `resize` flag of `DrawVertices1ToTarget` calls the default shader's `+0x88` with the source's
  `(height, width)` and then submits. **That call is what sets the coordinate space the panel's text is
  drawn in**: skip `mid` and the text lands tiny in the target's top-left corner (verified in play
  2026-11-29). `mid` is therefore not skippable on any dashboard that wants the text.
* `Render_SetBlendEnabled(engine, 0)` runs immediately before `mid`, and the pass starts from a blend
  descriptor that `RenderState_ConstructorEx` `0x140082290` builds for the caller
  (`SrcBlend 5`/`DestBlend 6`, `RenderState_Destructor` `0x140082700` restores the previous one).

## The sprite geometry path

Every textured quad in the panel path passes through one function:

| symbol | notes |
|---|---|
| `Gfx_QuadSetGeometry` `0x1401720e0` | `(quad, x = XMM1, y = XMM2, rotation = XMM3, halfWidth, halfHeight)`; the two scales arrive **on the stack** (`[RSP+0x28]`/`[RSP+0x30]` at the call site), so an entry hook must read them itself rather than rely on register marshalling |
| `Gfx_QuadRenderEx` `0x140172aa0` | `Gfx_QuadSetGeometry` then `HGE vtable +0x2e0` (`hgeSprite::Render`) |
| `Hud_DrawQueuedSprite` `0x1402e0cf0` | same two calls, from a 0x28-byte record: sprite at `+0`, position `+0x10/+0x14`, three more floats, and a "has geometry" byte at `+0x24` |
| `sprite + 0x168` | the blend byte, see [sprite-blend-byte.md](sprite-blend-byte.md); the panel writes **6** for part markers |
| `sprite + 0x188/+0x18c` | the sprite's own artwork extents, which is what identifies a sprite in a log (part markers are `70x70` and `100x100`) |

Hook `Gfx_QuadSetGeometry`'s entry to log quads: it is the single place both routes pass through, and
its arguments are enough to name a draw by position and artwork size.

## Traps this page exists to prevent

1. **The device context is `engine + 0x20`.** Reading the same offset off the HGE *instance*
   (`engine - 8`) lands on the `ID3D11Device` at `engine + 0x18`; calling a context slot there crashes
   the game on the first panel render (cost one play test, `hf-dynamic-hud` 1.1.10).
2. **`+0x58` and `+8` are different views.** `+0x58` is a colour record's render target view, `+8` a
   depth record's depth-stencil view. Mixing them crashes.
3. **Clearing the target from a mod does not survive.** The game clears it itself right after; the
   only durable fix is patching the game's own clear colour.
4. **`Render_SetRasterizerState` `0x1400863c0` early-returns** when the six blend fields it caches
   (`engine + 0x88..0x9c`) already match the descriptor, so "set a `ZERO`/`ZERO` descriptor and draw a
   quad to clear" is not a reliable clear even in principle.
5. **`post` is dead code in a battle.** Skipping `pre` + `post` proves nothing about a live panel;
   `mid` is the composite that runs.
6. **A draw-log budget must be frame-gated and window-scoped.** A 300-line global budget was consumed
   by the pre-battle screen's sky quads (`art 1300x236`) before the first battle frame, which is why an
   earlier probe produced no usable data at all.
7. **The function entry is 8 mod 16**, so a `patchy` trampoline needs `SUB RSP,8` around its
   `preserved_call`; the mid-function sites here must not add it.

## Corrections to earlier notes

* "The panel background is the noise/scanline layer" - the layer is drawn **over** the backdrop; the
  backdrop itself is the clear above. Removing the noise did remove the scanlines and nothing else.
* "`DAT_143a13980` is the pre-built full-screen quad the panel draws itself into" - it is a
  screen-rect **shader** instance, and the panel draws the surface's own texture through it into
  whatever target is bound.
* "The panel's render target is never cleared" - it is cleared every frame; the 1.1.x clear simply
  never ran effectively. What a mod adds to the target has to survive the game's clear that follows.
