# Ghidra implementation: GUI functions and vtable slots (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`, project
`HighfleetServer`. Kata `0cdv`, agent G1 (functions + vtable slots only; G2 owns
`Body`/`GUI` struct fields). Input guide:
`/home/maksim/Development_Highfleet/custom_gui_agent_guide.md`.

Every change below was verified against the live 1.163 bytes (`decompile_function`,
`disassemble_function`, `read_memory`, xrefs) before writing. No `save_program`, no
`create_function`, no tags, no transactions, no struct edits. Signatures were left
unchanged (corrections recorded, not applied).

## Verdict on the guide's addresses

| guide item | 1.163 reality | action |
|---|---|---|
| `Body::Draw` `0x14004bed0` (was `handleAmmoInBattle?`) | Body vtable `0x140352a30` slot `+0x238`; `+0x8ec` gate calls `+0x248`, then `+0x268` | renamed `Body_Draw`, plated |
| `GUI::_HandleClick` `0x14012d0fd` "region" | entry is `0x14012d050` (body to `0x14012d190`); `0x14012d0fd` is the `ClickFunc` call area, not the entry | renamed `GUI_HandleClick`, plated |
| `GUI::Load` `0x140163110` | correct; GUI vtable `0x140360ed8` `+0x88` -> `0x140163110` | renamed `GUI_Load`, plated |
| "the engine's GUI constructor `0x14012a620`" | `0x14012a620` is the **copy/from-source constructor** (only caller `CopyObject`; ends in `Gui_CopyConstructor(this, source)`). The default constructor is `GUI_2` `0x14012a910` (called by every widget + prototype constructor). `GUI_Constructor` was **already taken** by `Gui_Constructor` `0x14012aca0` (different, `vftable_GuiMapMap`/grid class) | renamed `GUI_CopyConstructor`, plated; did **not** use `GUI_Constructor` (collision + wrong semantics) |
| `ClickFunc` `0x14012f120` | correct; caller `GUI_HandleClick` ignores its return | renamed `GUI_ClickFunc` (removed `!`), plated |
| `GUI::Draw (0x140361110 / vtable +0x238)` | `0x140361110` is the **slot address**; its pointer is `0x140166420` (`Gui_Draw`) | plated `Gui_Draw`; did not rename (already correct) |
| `Panel_Draw (0x1401675ce)` | `0x1401675ce` is the `CALL [vtable+0x350]` **inside** `Panel_Draw`; entry `0x140167310`, body to `0x14016760a` | plated `Panel_Draw`; did not rename (already correct) |
| `Gui_RenderElementPass` "30-branch chain" | 30 `memcmp` rows = **34 identifiers / 30 distinct bodies** (see `05-gui-render-element-pass.md`) | plated; did not rename |
| `Gui_DrawElement 0x14012e7e0`, vtable `+0x350` | correct: 16-byte thunk `Gui_RenderElementPass(this); return 1` | plated; did not rename |
| `Gui_ResolveMediaName 0x14016bc70` failure nulls `mediaHandle` | correct: failed `Media_FindByNameAndApply` result (0) stored at `+0xb78` | plated; did not rename |
| `Gui_DrawFlashOverlay 0x1401680f0`, vtable `+0x2d0` | correct; GUI base vtable `0x140360ed8` `+0x2d0` -> `0x1401680f0` | plated; did not rename |

## Functions renamed + plated

| address | old name | new name | evidence | plate |
|---|---|---|---|---|
| `0x14004bed0` | `handleAmmoInBattle?` | `Body_Draw` | Called at `0x14004c484` gated on `+0x8ec`, calling `[vtable+0x248]`; then `[vtable+0x268]`. Body vtable `0x140352a30` `+0x238` = `0x14004bed0` (read). | body/mesh/link chain, old name kept |
| `0x14012d050` | `?HandleClick` | `GUI_HandleClick` | `clickable` `+0xca0`, `checkable` `+0xca1`, toggle `+0x318`/`+0x320`, `backnameFocus` `+0xad8` -> `Gui_ResolveMediaName`, `ClickFunc` call, `return 1`; otherwise `return 0` | full click flow, old name kept |
| `0x140163110` | `Load` | `GUI_Load` | Resolves `backname +0xab8` via `Gui_ResolveMediaName` (`mediaHandle +0xb78`), `forename +0xb38` -> `+0xb90`, `bagetname +0xb58` -> `+0xb98/+0xba0`, then `Body::Load`; vtable `+0x88` pointer read as `0x140163110` | load order + slot, old name kept |
| `0x14012a620` | `GUI_1` | `GUI_CopyConstructor` | Ends in `Gui_CopyConstructor(this, source)`; only xref call is `CopyObject 0x1401bff32`; `GUI_2 0x14012a910` is the default constructor (all widget/prototype constructors) | copy-constructor role + default pointer, old name kept |
| `0x14012f120` | `!ClickFunc` | `GUI_ClickFunc` | `GUI_HandleClick` calls it then `return 1` (result ignored); guid compare chain | custom-widget intercept entry, old name kept |

`GUI_2` (`0x14012a910`) was **not** renamed (per assignment); its existing plate already
describes it as the GUI object constructor. Recommendation for the parent: consider
`GUI_DefaultConstructor` for `0x14012a910` so that no reader mistakes
`GUI_CopyConstructor 0x14012a620` for the default one.

## Plates refreshed (no rename)

| address | function | key content |
|---|---|---|
| `0x140166420` | `Gui_Draw` | GUI vtable `+0x238`; proximity fade `+0xca4`; calls `Body_Draw`; text/note vs `valueStr +0xa60`; jitter `+0xdb0`; `+0x2d0` then `+0x350` (disassembly confirms `CALL [RAX+0x2d0]`, `CALL [RAX+0x350]`); old name `Gui_DrawAmmoPanel` preserved |
| `0x140167310` | `Panel_Draw` | caption + rich label; `fontcolor` is **added** as `(opacity*255)<<24 + fontcolor` (so `0x00RRGGBB`); calls `+0x2d0`, `Body_Draw`, `+0x350` (disassembly confirms the order); notes guide's `0x1401675ce` is the `+0x350` call inside it |
| `0x14012e7e0` | `Gui_DrawElement` | `+0x350` thunk: `Gui_RenderElementPass(this); return 1` |
| `0x14014f370` | `Gui_RenderElementPass` | custom guid = no-op; 34 identifiers / 30 bodies; `GUI *`; oversized (no decompile) |
| `0x14016bc70` | `Gui_ResolveMediaName` | cache at `+0xa98`/`+0xaa8`/`+0xab0`; failed lookup writes NULL to `mediaHandle +0xb78` |
| `0x1401680f0` | `Gui_DrawFlashOverlay` | `alarm +0xe08` gate; SFX cooldown `+0xe40`/`+0xe44`; colour `+0xe50`; `+0x98c`; `+0x2d0` |

## Vtable slots commented (data addresses)

Pointers were read before commenting; only the proven target is stated.

| slot address | table + offset | target | comment |
|---|---|---|---|
| `0x140360f60` | GUI `0x140360ed8` `+0x88` | `GUI_Load 0x140163110` | `GUI vtable 0x140360ed8 +0x88 -> GUI_Load 0x140163110` |
| `0x140361110` | GUI `+0x238` | `Gui_Draw 0x140166420` | `... +0x238 -> Gui_Draw 0x140166420` |
| `0x140361120` | GUI `+0x248` | `Body_DrawMeshPolygon 0x14004d8e0` | `... +0x248 -> Body_DrawMeshPolygon 0x14004d8e0` |
| `0x140361140` | GUI `+0x268` | `Creature_DrawLinkSprites 0x14004dfa0` | `... +0x268 -> Creature_DrawLinkSprites 0x14004dfa0` |
| `0x1403611a8` | GUI `+0x2d0` | `Gui_DrawFlashOverlay 0x1401680f0` | `... +0x2d0 -> Gui_DrawFlashOverlay 0x1401680f0` |
| `0x140361228` | GUI `+0x350` | `Gui_DrawElement 0x14012e7e0` | `... +0x350 -> Gui_DrawElement 0x14012e7e0` |
| `0x140361800` | **Slider** vtable `0x1403615c8` `+0x238` | `Slider_Draw 0x140167cc0` | `Slider vtable 0x1403615c8 +0x238 -> Slider_Draw 0x140167cc0 (main draw override; NOT Body_DrawMeshPolygon 0x14004d8e0, which is Body vtable 0x140352a30 +0x248) ...` |

### Vtable correction for the parent

The blackboard/assignment called `0x140361800` "Body vtable `+0x248`". It is actually the
**Slider vtable `0x1403615c8` slot `+0x238`**:

* `Slider_Constructor 0x14012b4a0` does `LEA RAX,[0x1403615c8]; MOV [RBX],RAX` (`0x14012b4b5`).
* `0x1403615c8` holds `Slider_ScalarDeletingDestructor 0x14012ce30` at index 0.
* `0x1403615c8 + 0x238 = 0x140361800` -> `Slider_Draw 0x140167cc0` (read `c0 7c 16 40`).
* The base Body vtable is `0x140352a30` (`Body_Constructor`/`Body_Destructor`/
  `Body_CopyConstructor` xrefs); its `+0x238` is `Body_Draw 0x14004bed0` and its `+0x248`
  is `Body_DrawMeshPolygon 0x14004d8e0`. `+0x248` is **not** Slider_Draw.

The comment at `0x140361800` states the verified Slider mapping and keeps the "not the mesh
polygon" warning.

## Signature observations (recorded, not applied)

The live function signatures are still the old inferred ones. These are the decompiler-verified
shapes; the parent can decide whether to retype them (I did not change any signature):

| address | current signature | verified shape |
|---|---|---|
| `0x14004bed0` | `undefined Body_Draw(void)` | `void Body_Draw(Body *this)` |
| `0x14012d050` | `undefined GUI_HandleClick(void)` | `undefined8 GUI_HandleClick(GUI *this, int button, void *ctx)` |
| `0x140163110` | `undefined GUI_Load(void)` | `void GUI_Load(GUI *this)` |
| `0x14012a620` | `GUI * GUI_CopyConstructor(GUI *this, undefined8)` | `GUI * GUI_CopyConstructor(GUI *this, GUI *source)` |
| `0x14012f120` | `undefined GUI_ClickFunc(void)` | `void GUI_ClickFunc(ISerializable *ctx, GUI *gui, int button, float value)` |
| `0x14012e7e0` | `bool Gui_DrawElement(void)` | `bool Gui_DrawElement(GUI *this)` |
| `0x14016bc70` | `undefined Gui_ResolveMediaName(void)` | `bool Gui_ResolveMediaName(GUI *this, const char *name)` |
| `0x1401680f0` | `undefined Gui_DrawFlashOverlay(void)` | `void Gui_DrawFlashOverlay(GUI *this)` |

`Gui_Draw` (`void __fastcall Gui_Draw(GUI *body, float value)`) and `Gui_RenderElementPass`
(`void __fastcall Gui_RenderElementPass(GUI *param_1)`) already have sensible signatures and
were left alone.

## Claims skipped / not verified

* **`GUI_Constructor` at `0x14012a620` — not applied.** Name collision with existing
  `Gui_Constructor 0x14012aca0` (a distinct `GuiMap` constructor that installs
  `vftable_GuiMapMap`), and the body is a copy constructor. Used `GUI_CopyConstructor`.
* **`Panel_Draw` `0x1401675ce` — not an entry.** It is the `+0x350` call inside
  `Panel_Draw 0x140167310`; plated the entry.
* **`GUI::_HandleClick` `0x14012d0fd` — mid-function.** The entry is `0x14012d050`.
* **`30-branch` wording** — it is 30 `memcmp` rows / 34 identifiers / 30 bodies. Verified from
  `hf_notes/docs/findings/gui-render/05-gui-render-element-pass.md`.
* **`Body_Draw`'s "shell tracer" description** — kept in the new plate; the function does draw
  the tracer quads in addition to the mesh/link chain, so it is not only a generic body drawer.
* **`Gui_Draw` proximity-fade description** — the old plate described only the ammo panel; the
  body actually applies the `+0xca4` proximity fade, then `Body_Draw`, text, `+0x2d0`, `+0x350`.

## What the parent should verify before saving

1. The five renames are live: `Body_Draw 0x14004bed0`, `GUI_HandleClick 0x14012d050`,
   `GUI_Load 0x140163110`, `GUI_CopyConstructor 0x14012a620`, `GUI_ClickFunc 0x14012f120`.
   Note the renames needed `strict_mode:"off"`; the MCP name-quality gate rejects the
   project-conventional `GUI_Load` / `GUI_HandleClick` / `GUI_ClickFunc` as "too short",
   "vague verb" and "weak noun".
2. Decide whether `GUI_2 0x14012a910` should become `GUI_DefaultConstructor` (I left it).
3. Decide whether to apply the signature corrections above (not applied).
4. Re-check the `0x140361800` slot: it is Slider vtable `+0x238`, not Body `+0x248`; I
   annotated the verified mapping.
5. Plate audit: all five renamed functions contain `(was <old>)`; the six refresh-only plates
   were rewritten in place. `Gui_Draw`'s stale "Gemini Neon / ammo panel" plate was replaced.

## Parent reconciliation (2026-12-09)

- Added `GUI_2` `0x14012a910` -> `GUI_DefaultConstructor` with a plate. G1 correctly left
  it because `0x14012a620` is the copy constructor, not the default one.
- Audited all six renames: the live names are correct and every plate contains `(was ...)`.
- The six GUI vtable slot comments (`+0x88`, `+0x238`, `+0x248`, `+0x268`, `+0x2d0`,
  `+0x350`) and the Slider `+0x238` correction were re-read and are in place.
- Saved once (`save_program`, `changed=false`) after G2's field edits.
