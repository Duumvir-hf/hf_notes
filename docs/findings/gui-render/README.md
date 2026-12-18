# Strategic-map GUI render path (1.163): lighting, flashing, disappearing elements

[Findings index](../README.md) · [Graphics knowledge base](../../../hf_graphics/README.md) ·
[Strategic-map GUI](../../../hf_graphics/strategic-map-gui.md) · [Ghidra log, 2026-12-07](../../ghidra/2026-12-07/ghidra-changes-2026-12-07.md) · [Ghidra name state, 2026-12-13](../../ghidra/2026-12-13/ghidra-changes-2026-12-13.md)

Why a mod-added control on the Highfleet **strategic map** does not light, blink or survive
like the Shipworks GUI, and which native calls must be given their full argument list.

Study date 2026-12-09. Program `Highfleet.exe.unpacked.exe v1.163`, image base
`0x140000000`. All Ghidra work was read-only; no names, comments, functions or saves were
written. The four per-topic notes are raw agent findings; **[04](04-draw-order-and-symptoms.md)
is the parent reconciliation** and resolves the one place they disagreed.

## Contents

| Note | Topic |
|---|---|
| [00-element-render-pass.md](00-element-render-pass.md) | `Gui_RenderElementPass`, two draw paths, gates G0–G5, per-element dispatch |
| [01-sprite-lighting.md](01-sprite-lighting.md) | sprite colour, `ambient`/quad `+0x16c`, blend, shade/flash/bloom, event globals |
| [02-map-gui-lifecycle.md](02-map-gui-lifecycle.md) | registry, `+0x48` states, map modes, per-frame property pass, destroy/rebuild |
| [03-signatures-and-call-sites.md](03-signatures-and-call-sites.md) | true native signatures and hidden stack arguments (HGBB lesson) |
| [04-draw-order-and-symptoms.md](04-draw-order-and-symptoms.md) | verified frame order, symptom → mechanism, routing rules, corrections |
| [05-gui-render-element-pass.md](05-gui-render-element-pass.md) | rewritten, verified branch reference for `Gui_RenderElementPass` (34 identifiers, 30 bodies) |
| [06-part-tiles-captions-tooltips.md](06-part-tiles-captions-tooltips.md) | `INV_SLOT` part tiles, CP1251 captions (`Gui_LookupStringByKey`), the stuck part-info card |
| [watch-alarm-ring.md](watch-alarm-ring.md) | strategic-map watch red alarm ring: `MAPMODE_CLOCK_HR` branch, `Profile.alert` raise/decay, failed silent-strike warning path |
| [element-pass-dispatch.md](element-pass-dispatch.md) | dispatch/control-flow evidence: compares, bodies, exits, artifacts |
| [element-pass-semantics-a.md](element-pass-semantics-a.md) | rows 1–15 evidence, helper/ABI census, field offsets |
| [element-pass-semantics-b.md](element-pass-semantics-b.md) | rows 16–30, globals/statics, `END_BRIEFING_TRAJ` evidence |
| [gui-layout.md](gui-layout.md) | **automation view**: GUI object fields, registry walk, click chain (`vtable+0x108`), `Input_PushEvent` and the input pump, scene gates |

## The short answer

1. **There are two independent lighting layers, and draw order decides which applies.**
   Per-element fields (`opacity`, `ambient`, sprite colour) are one; the whole-frame
   `ShaderMapPostProcessing` pass is the other. The second one explains the event behaviour.
2. **The map post-process is drawn at `0x14030d9b0`, before the M11 seam
   (`0x14030dae4`).** P1 body sprites and the stage loop are inside it; the game's own
   `MAPMODE_FLEET` panel is explicitly re-drawn *after* it (`0x14030d9b5`), and an
   M11-drawn mod sprite is after it too. The ESC/transition screen shade is *after* M11.
   So "vanilla panels change, my overlay does not" is structural, not a field mistake.
3. **The event brightness is `ShaderMapPostProcessing`, not ambient light.** `brightness`
   (`0x143a1198c`, 0 = 1.0), `contrast` (`0x143a11990`), `glitchPower` (`0x1403c0e60`),
   `isOffsetY` (`0x143a11978`) and `screen_on` (`0x1403c0e68`) are globals written by
   `UpdateStrategicFleet` (take-off/landing), `creatureLogic` (missile hit) and
   `Screen_UpdateLevelSeria`. `Escadra+0x168` (0..9000) drives the vertical roll and
   glitch; the 0.9/1.2 brightness/contrast state is separate and sustained.
4. **`ambient` is not the cause for native GUI.** Every GUI builder sets
   `Body+0xa14 = 1.0`; `Sprite_InitDefaultFields` sets `Sprite+0x12c = 0`. The scene light
   grid cannot change native GUI brightness. Quad `+0x16c` is the ambient scalar, **not** a
   sprite scale.
5. **Flashing has four real sources:** switching between the loop-1 transform detour
   (inside the post) and the M11 fallback (outside it); using the `+0x958` frame stamp as a
   "drawn this frame" key; `setupPropsSecondaryMapModes` rewriting opacity/stage by name
   every frame (including a `Math_OscillateSin` pulse and a cross-fade); and repeated
   `Body_AddSprite` appending sprites.
6. **Disappearing has six real sources:** `+0x48 < 2`; opacity `0` dropping the body from
   HUD-marker registration; the `BLACK`/`MAPMODE_SHADOW` overlays covering the pixels;
   prefix destroy (`A_`, `MISSILE_MARK`, `PRESELECT`); a parent's death recursively killing
   children (a hidden child is skipped and orphaned); and the radar-sector half latch
   `+0xc7c`.
7. **The HGBB lesson repeats.** `Body_ConfigureGuiShell` is 12 slots with the four floats
   permuted (x/y in `XMM2/XMM3`, width/height on the stack, font scale in the last float
   slot); `Body_AddSprite` hides a bool and an insertion index; `Gui_SetSpriteAnimation`
   hides the animation name entirely; `Gfx_QuadRenderEx` puts its scales on the stack;
   `Gui_BuildAmmoPurchasePanel` and `Gui_BuildAmmoPurchaseWindow` have parameters Ghidra
   does not show.

## Routing decision for a new map control

| want | draw where | inside map post | inside ESC shade |
|---|---|---|---|
| match the vanilla cockpit panels, including event dimming/CRT | native `Gui` element, or seam in the stage loop / `Body_UpdateRenderTransform` detour at `0x14030d2e7` | **yes** | yes |
| stay clean like `MAPMODE_FLEET` | after `0x14030d9b0`, e.g. the `MAPMODE_FLEET` path | no | yes |
| stay clean like the current M11 overlay | M11 `0x14030dae4` | no | yes |
| escape both | stage loop 2 only | no | no |

Do **not** alternate between the loop-1 detour and the M11 fallback: they are on opposite
sides of the post, so the same sprite steps between two brightnesses.

## Evidence and confidence

* Frame order, globals, `active >= 2`, the sine oscillator and the signature table were
  re-read by the parent with `disassemble_bytes`, `get_xrefs_to`, `read_memory` and
  `decompile_function` on 2026-12-09. The HLSL is from the Steam install
  (`Shaders/MapPostProcessing_ps.hlsl`).
* `[game]` inputs: the user's observation that lighting changes with take-off, flight,
  landing and missile hits, affects vanilla panels too, and is sharp.
* Not verified in game by the agents: the exact brightness sign of the ground/air ramp and
  the visual result of the post-process on a specific panel.
* Superseded older claims: the `140 x 85` ammo icon (now 85 x 140), the "16-slot"
  `Body_ConfigureGuiShell` (now 12 slots), and `SPRITE_SCALE` for quad `+0x16c` (now
  `ambient`). See [04 §5](04-draw-order-and-symptoms.md#5-corrections-to-the-agent-notes-and-older-pages).

## Open questions

* Why `MAPMODE_FLEET` is re-drawn after the map post (placement proven, motive not).
* Which exact strategic event selects the 0.9/1.2 state in `Screen_UpdateLevelSeria`.
* `Gui_RenderElementPass`'s own read/write of `glitchPower` (`0x140154d23`/`0x140154d4a`);
  the body is too large for the decompiler.
* The P1-vs-stage-loop ordering of the `BLACK` overlay body; both notes agree it is before
  M11, the intra-pass order is not fully traced.
