# Native GUI cookbook and lifetime rules

[Index](README.md) · [Calling guide](calling-guide.md)

Primary source: `highfleet-allies/ally/src/precombat.rs` and `shipworks.rs`
at `d44dd49`. Native verification record:
[GUI tester contracts](../../highfleet-allies/docs/ally-gui-v0.14.5-tester.md#native-contracts-checked-for-this-build).
Do not confuse native GUI `Gui`/Body Sprite objects with stock HGE `hgeGUI`
controls or the low-level `hgeSprite` returned by `GetAnimation`.

## A Shipworks-style button or label

`shipworks::tick`, `show_control`, and `create_control` are the most recent
compact example; they share the pre-combat lifecycle rather than installing a
second click/input detour.

1. From a game-thread input callback, obtain a **complete** GUI-list snapshot.
2. Locate the current active `EDC_TEST` control as the template. Read its actual
   width/height, position, stage/layer, normal/focus/pressed resource names and
   font. Reject non-finite/invalid geometry and malformed strings.
3. Use `get_or_make_with` to reuse a current valid owned control or construct a
   fresh one. A persistent identifier is a key, **not** a native pointer lifetime.
4. Allocate with the game's allocator `0x140334094` and run its constructor
   `0x14012a910(mem, 0)`. Current `Gui` allocation is `0xe70`; derive with
   `size_of::<highfleet::v1_163::Gui>()` plus a compile-time assertion.
5. Invoke virtual slot `+0x2c0`, the **12-argument initializer**:

   ```text
   init(gui, identifier, x, y, width, height,
        text, background, focus_background, pressed_background, font, font_scale)
   ```

   This copies borrowed input strings into native storage. It is not merely
   a name setter; the floating arguments and Win64 stack layout matter. The
   historical shape above is incomplete: the body reads six stack strings/scale
   slots and two mesh extents. Do **not** call this initializer with stack
   arguments from a Patchy callback - Patchy's register-save frame shifts them,
   which crashed the 14-slot CCU experiment at `0x14016a463`. Read the
   [GUI shell initializer frame](../docs/findings/engine/gui-shell-initializer-frame.md)
   and prefer direct field writes.
6. Apply the template's stage/layer and intended flags. A button is focusable
   and clickable; a label is neither, with empty backgrounds. Shipworks roster
   labels use `flash_large_shadow`, scale 1, left alignment.
7. Attach **only the fresh object** to the global root `*(0x147fc6f88)` through
   root virtual `+0x50(root, gui, 0, 0)`.
8. Call GUI virtual `+0x88` (`GUI::Load`, `0x140163110`) to load media.
   The initializer path registers the GUI synchronously; do not invent an
   extra registry insertion.
9. On reuse, update text with native string assignment `0x1400056e0`, move
   through `0x1400520b0`, update hit-box floats `+0x218/+0x21c`, and reload
   resources when required after a rebuild/show transition.

Native strings use SSO: the current Shipworks reader bounds length to 256,
checks length/capacity and NUL, then copies bytes into a Rust `CString`.
It never copies/drops a native `EscadraString`. Never memcpy an entire GUI
template: its strings, sprites, links and registration are owning native state.

The Shipworks ADD/FIGHT feature was user-confirmed in game at v1.2.1.
CLEAR remains pending independent in-game verification in the v1.2.4 record.
This is not evidence that every control recipe, resolution and lifecycle is tested.

## Registry membership before dereference

Registry head/count: `0x143a13ac8` / `0x143a13ad0`; sentinel list node `+0`
is next, `+0x10` is the GUI pointer. Current `scan_gui_list`:

- walks to the sentinel with `clamp(count + 16, 256, 4096)` iterations;
- records whether it actually reached the sentinel;
- includes inactive objects, unlike the native active-only find helper;
- returns incomplete on an invalid traversal or bound exhaustion.

For a cached address, **first** prove membership in this callback's snapshot.
Only then inspect:

| Field | Required interpretation |
|---|---|
| `Gui.identifier` (`+0xa40`) | Expected namespaced identifier |
| `Node.state` (`+0x48`) | 0 hidden/unused or 2 shown; not 1 removed/dying |
| Registry cell (`+0xba8`) | Nonzero registered membership |
| `Node.master.target` (`+0x88`) | Still owned by the current GUI root |

An incomplete walk is not proof that an object/screen is gone. Do not create
duplicates, revive cached objects, or run an unbounded native fallback search.
Explicit exit handling may hide positively observed members and retry later.

Detached/foreign-parented/dying elements are abandoned and replaced only after
the appropriate complete scan. **Never re-add them to the root:** `Node::add`
does not remove their pending native deletion entries. Reading a cached name
first already risks a use-after-free; readable-page checks do not solve that.

The motivating capture in `mail/gui_troubles/` read
`old ALLY_TOGGLE_2 pointer + 0xa40` after that pointer disappeared from the next
registry. See the [report analysis](../../highfleet-allies/docs/ally-gui-v0.14.5-tester.md#evidence-from-the-reporters-v0144-logs).

## Own exactly one background sprite where that is the recipe

`Body_AddSprite` (`0x14001be50`) **allocates/appends**, including when the final
argument is `-1`; that argument is an insertion position, not a replacement slot.
Calling it on every repaint accumulates sprites.

Current pre-combat `paint_button`:

1. Validate the `Body.sprites` vector header (`+0x8c0`), ordered begin/end/capacity,
   pointer-size alignment and a bounded capacity (4096 maximum in current code).
2. With one sprite, use native name setter `0x1402e2030` on that existing Sprite.
   The setter skips an unchanged resource name.
3. With none, call native `Body_AddSprite` once.
4. With multiple accumulated sprites, validate their pointers, clear through
   `ObjectArray_DeleteAll` (`0x14004bb10`), then create one. This uses native
   deleting destructors, not Rust `drop` or a guessed `free`.
5. Call `GUI::Load` on the validated control outside rendering.

The Body Sprite's loaded animation handle at `+0x78` distinguishes missing
resources from a missing sprite entry. That wrapper is **not** the same object
as the low-level HGE animation and must not use its offsets.

Hit-box size does not resize the sprite: `precombat_capital` on a 64×64 hit box
once covered the screen with a large paper texture. Start with known small
`order_*` resources or the actual native button backgrounds.

## Clicks, movement and hiding

- `GUI_ClickFunc` (`0x14012f120`) receives `(context, gui, button, id)` in
  RCX/RDX/R8/R9. Ally's entry hook can consume its names and skip the original;
  unowned events continue unchanged. The native caller ignores its return.
- Check the screen/visibility gate and left button (`1`) before acting.
  Debounce **per control**; current ADD/CLEAR and pre-combat code use 120 ms.
  One physical click was observed arriving twice. Debounce is not a general
  replacement for proper press/release/text-input semantics.
- Use unique prefixes; route handlers through one dispatcher instead of
  each feature patching GUI_ClickFunc independently.
- For moving pre-combat cards, follow actual card geometry each input tick.
  Slot position and ship identity differ when cards swap: plane columns follow
  their ship. Do not use one-time build positions or stale slot-to-ship mapping.
- Set state to 0 only for positively identified owned live controls on exit;
  do not free arbitrary GUI nodes. Revalidate on re-entry and after RETRY/rebuild.
- **Do not rebuild a list just to change a row's number while that row can be hovered.** The
  row's own hover-leave closes its part-info card (`Body_ClosePartInfoPanel`), so a body freed
  under the cursor strands the card on screen. Write the displayed field instead; see
  [part tiles, captions and the stuck card](../docs/findings/gui-render/06-part-tiles-captions-tooltips.md).
- Seam-drawn labels bypass native GUI occlusion. Existing pre-combat code gates
  them for `ROLL_DESK` and `QUIT_BLACK`. Prefer native text controls when
  participation in native layering is desired.
- Stock click sound uses `sound.rs::button`, `button_01`, base volume 30.
  Its native status/volume pointer is retained; stack-local storage is unsafe.
  Keep sound playback optional and preserve the documented long-lived storage.

## Resizing a GUI body also needs its Box2D fixture rebuilt [code; game 2026-12-17]

`Body_PickAtPoint` `0x14002de30` accepts a point only when it passes both the
`+0x218/+0x21c` rectangle and, when `Body+0x168` (b2Fixture) is non-null, the
fixture test (`vtable+0x1c8`, `0x14002e171..0x14002e18d`).
`Body_BuildEllipseMesh` `0x14001c300` (formerly `handleBodyMesh_`, called by
`CreateShell` `0x14004edd0`) rebuilds the polygon mesh at `Body+0x1b8` and calls
body vtable `+0x1f8`, which for a plain `Body` is `Body_ComputeMeshBounds`
`0x140054720` (refreshing the centre `+0x210/+0x214` and bounds
`+0x20c`, `+0x218/+0x21c`). It does **not** touch the fixture: a resized root
`Panel` keeps its old Box2D pick/drag box while drawing and reporting its new
size.

- Play-verified in `hf_extended_editor` probe35 (2026-12-17): `ED_LIBRARY_PANEL`
  resized from 500x945 to 640x1000 drew at 640x1000, but only the old 500x945
  centre was pickable (outer ~70 px left/right and ~28 px top/bottom missed).
  Rebuilding the fixture made the full 640x1000 drag box work.
- Rebuild after the mesh/bounds update: `fixture = *(b2Fixture**)(this+0x168)`,
  `body = *(b2Body**)(this+0x178)` (or the master's `+0x178` when the fixture
  belongs to a Frame); call `b2Body::DestroyFixture`
  `0x140319e80(body, fixture)`, clear `this+0x168`, then `Body_CreateFixture`
  `0x14004b530(this, owner)` (`owner = this` for a `Level_m_world` root child,
  else the master whose b2Body owned the fixture).
- Child GUI elements (master is a GUI `Panel`, not `Level_m_world`/Frame) have
  no b2Body/fixture and need nothing; check `+0x168 != 0` first.
- The same stale-fixture issue affects `ED_MAIN_PANEL` and `ED_PROP_PANEL` after
  their restyle resizes. Existing fixture notes: [ship bodies, fixtures and
  breakup](../docs/findings/physics/ship-bodies-fixtures-and-breakup.md).

## A native text-entry field [code, 2026-12-17]

A fresh GUI element becomes an editable native text field without special
classes: use the normal `GUI` allocation/constructor (`0xe70`), set `+0xca0
clickable=1`, `+0xa38 focusable=1`, `+0xca2 textable=1`, font color `+0xa8c`
(`0x00RRGGBB`; `Gui_Draw` adds the alpha), alignment `+0xdb4` and text shift
`+0xdbc/+0xdc0`. Native `ED_PROP_*` fields use `backname +0xab8="gui_std"`,
`backnameFocus +0xad8="gui_std_focus"`, `backnameUse +0xaf8="gui_std_text"`;
set those before calling `GUI::Load` (`vtable+0x88`, `0x140163110`).

- Display: with `+0xca2 != 0`, `Gui_Draw`'s textable branch draws the
  `EscadraName` at `+0xa60` (value string, not `+0xca8` rich text), plus a
  blinking cursor while `+0xc98 isEditing` is set. Write it through
  `Gui_SetTextAndValue` (`vtable+0x2e8`, `0x14016bea0`; copies the C string and
  parses `atof` into `+0xa80`); `Gui_GetText` (`vtable+0x300`, `0x14015f930`)
  returns the `+0xa60` pointer.
- Focus: `Map_HandleMouseInput` `0x140186ad0` on a left click invokes the
  clicked element's `vtable+0x100` `GuiElement_HandleMouseButton 0x14012d370`
  (at `0x1401870c8`, inside the 0.142857 cursor-proximity gate). With
  `+0xca0`/`+0xca2` it calls `Gui_SetActiveElement 0x14025f1f0`, which links
  the element into the global active link `0x143a13e00` (pointer at
  `0x143a13e08`) and calls its `vtable+0x328` `0x14012ebe0`: copies `+0xa60`
  into the edit backup `+0xcc8`, sets `+0xc98=1`, and resolves `backnameUse`
  through `Gui_ResolveMediaName 0x14016bc70`.
- Typing: `Input_HandleKeyDown 0x140187100` forwards key-down to the active
  element's `vtable+0x308` `Gui_HandleTextInputKey 0x14012d830`. Backspace
  removes the last byte of `+0xa60`; printable keys go through
  `Gui_AppendTextCharacter 0x14015c410` (GetText `+0x300`, append, then
  SetTextAndValue `+0x2e8`). Key-up path `0x140189ab0` forwards to the active
  `vtable+0x310` `Gui_HandleTextInputCommit 0x14012d920`: Enter (`0x0d`)
  commits, Esc (`0x1b`) copies `+0xcc8` back to `+0xa60` first; both call
  `Gui_ClearActiveElement 0x14024c660`, whose active `vtable+0x330`
  `0x14012ec60` calls the commit seam (`0x14012ec8b` -> `0x14015a600`),
  clears `+0xcc8` and sets `+0xc98=0`.
- `Map_HandleMouseInput` clears the active element on its click path
  (`0x140186c5c` sets `RCX`; `Gui_ClearActiveElement` is called at
  `0x140186c5f`) before dispatching the clicked control, so clicking another
  control ends editing (committing the old value) and clicking the field again
  reactivates it. `Gui_Update 0x14016c6d0` runs a generic typewriter echo: when
  the target count (`+0xd78`) differs from the shown glyph count (`+0xd7c`), it
  advances `+0xd7c` by up to 3 toward `+0xd78`, throttled by `+0xd80` with sound
  `type_01`. It is not gated on `isEditing` or textable.
- Built and loaded in `hf_extended_editor` probe35 (a search field on the
  CREATE panel); its native `ED_PROP_*` counterparts were already verified in
  play, the custom field's typing was not separately logged in play yet.

## Filtering an ObjectList grid without touching the owner node [code, 2026-12-17]

`ObjectList_SetupGridLayout` `0x14012e1e0` (called every frame by `Gui_Update`
through `vtable+0x348`) fills a static scratch array at `0x1439e6060` and dword
count `0x1439e7f98` by walking the linked owner node's `+0x100` child list
(`+0xe78` link), then assigns cells from the scratch array in page order.
Compacting the scratch array and lowering the count before cell assignment
shows only matching children while every body stays in the live owner node;
the next layout call rebuilds both from the owner children.
A detour on the 7-byte seam `0x14012e32e` (`mov rax,[rbx+0xeb8]`, right after
the scratch fill) with `RCX = RBX` (the live ObjectList) lets `hf_extended_editor`
filter the CREATE library search this way; `ObjectList_UpdateScrollRange
0x14016c830` still sizes the scrollbar from the owner's `+0x108` child count,
so reset the slider to 0 after changing a filter.

## Layout dependency, not an allocation API

Ally pins logdot's `highfleet-rs` to full revision
`05c62078c6f896c141713a68b3991663e121b7bf` in Cargo.toml/lock.
`native_layout.rs` derives offsets/sizes and asserts the contract.
The workspace's separate `highfleet-rs/` checkout is older and has no `Gui`
definition; the pinned Cargo checkout does. Do not conclude a layout is missing
from upstream from that older working directory.

Use `highfleet::v1_163::{Gui, Body}` and `highfleet::general::{Node, Link}` where
covered. This audit did not check current upstream HEAD or change dependencies.
Before actual library implementation, review upstream and the chosen pinned
revision. Raw scalar/pointer reads do not transfer native ownership; never
read an owning GUI/string/vector/Link into a Rust value or use Rust drop on it.

## A fresh element's uninitialised fields [code, 2026-12-14]

`New` (`0x140334094`) is `malloc` plus a `_callnewh` retry loop: it does **not** zero [code]. The
constructors write a finite field list, not a memset:

* `GUI_DefaultConstructor 0x14012a910` — the `Body` base, the GUI vtable, the string members
  (`guid`, `valueStr`, `text`, `note`, `str`, `fontname`, `backname*`, `forename`, `bagetname`,
  `guiS1..3`, `unknown_0cc8/0dd0`, `alarmSpriteName`), the two vectors at `+0xd28`/`+0xd58` (0x40
  bytes zeroed), `textShiftX/Y`, `+0xdc4`, `field68_0xdf0`, the alarm position.
* `Body_Constructor 0x140015ed0` — its own finite list of `Body` fields; it never touches any
  `+0x9xx`/`+0xa14`/`+0xca4` GUI field.
* `Body_ConfigureGuiShell 0x14016a350` (vtable `+0x2c0`) — identifier `+0xa40`, text `+0xca8`, the
  three backnames `+0xab8/+0xad8/+0xaf8` (`+0xb18` is `backnameChecked` and is not written here),
  font name `+0xd88`, font scale `+0xda8`, meta
  `+0x1c0`, gui/scalable/shake `+0x91c/+0x91d/+0x91e`, **ambient `+0xa14` = 1.0**, helpIndex
  `+0xa34`, layer `+0x1f0`, the body flags, then `CreateShell`.

Three fields on the text/label path are written by **none** of them: `+0xdac` (font glyph param),
`+0xd84` (glyph colour override) and `+0xca4` (interactive opacity). They are equally random for
native elements, so they are not a difference against vanilla — but a mod that builds an element by
direct field writes should set them (`2`, `0`, `0`) so a run is reproducible instead of depending on
what the freed block held.

What a hand-built control still needs, in the order `hf_cargo` (v0.1.11+, in play) does it:

1. `New(0xe70)` + `GUI_DefaultConstructor(mem, 0)`.
2. Identifier through `EscadraName_AssignFromCStr 0x140015390` (**before** registration); keep it
   inside the 16-byte SSO buffer if you want it to survive cheaply.
3. The flags above plus `ambient = opacity = computedOpacity = 1.0`, `helpIndex 1`, `focusable 1`,
   `dragable/selectable 0`, `+0x920/+0x924` (body scale) = 1.0 — the constructors leave the scale to
   the `m_scale` property, and a non-scalable element's rich label is multiplied by `+0x920`.
4. The mesh: `New(0x58)` + `Mesh 0x14027e9e0` into `+0x1b8`, then `handleBodyMesh? 0x14001c300(body,
   sides, halfX, halfY)`. `Gui_LoadAndInitElements` recomputes the hit box from `Body.mesh` through
   vtable `+0x1f8` = `Body_ComputeMeshBounds 0x140054720`, so **a control with no mesh gets a 0x0
   box** and `Gui_Draw` draws nothing. A 4-gon with the `-1` shortcut uses half-extents
   `size/sqrt(2)`, which makes the bounding box exactly the requested size.
5. `Gui_LoadAndInitElements 0x1401636b0` — the registration step (`LoadAllGuiElementsIntoGlobal
   0x140224ae0` is the only inserter; `Node::add`/`Body::ConfigureGuiShell` do not register).
6. Attach with `parent->vtable[+0x50](parent, gui, 0, 0)`. `Body::Add` subtracts the parent's
   inherited stage from the child's `+0x8d8` **and transforms the requested position**, so the final
   stage and position must be written **after** the attach.
7. `Body_UpdateHudMarkers 0x14002d7b0(gui, 1)` sets the `+0x910` ready byte and registers the draw
   markers; the per-frame rebuild skips bodies whose `+0x910` is clear, and it only recurses into
   children while the *parent's* state is >= 2.
8. `gui->vtable[+0x88](gui)` (`GUI::Load 0x140163110`) resolves the backname/font sprites; it does
   not lay out text. Call `Gui_LayoutText` last.

For the rich label specifically, see [rich-text-cells.md](rich-text-cells.md): the label's scale is
`+0x920`, its quad scale is `ambient (+0xa14)`, and its alpha is `computedOpacity (+0x98c)`, so those
three are the ones to check first when a hand-built label is invisible.

## Pixel-snap phase for custom GUI sprites [code; game 2026-12-20]

`Sprite_PrepareRenderQuad 0x1402e02c0` floors a sprite's final screen point to whole pixels when
`Sprite.snapPixels` is nonzero (default `1`), the effective draw scale is exactly `1.0` on both
axes, and the angle is a multiple of π/2. The floor is applied **after** adding
`Sprite.position` (`+0x58/+0x5c`) to the body's `screenPos` (`+0x95c/+0x960`).

* A unit-scale child drawn over a native panel must use the same fractional rest phase as the
  panel art, or it will cross integer pixel boundaries at a different fractional shake offset
  and jitter by 1 px relative to the panel. On `MAPMODE_FLEET` (screen rest `1505.5, 540.0`)
  the phase is X `.5`, Y `.0`; the CCU artillery button uses `(1292.5, 280.0)`.
* A scaled sprite (for example the CCU knobs and shell icon at scale `0.5`) fails the
  `finalScale == 1.0` test and is never snapped. To align it with a moving panel, read the
  panel's live offset (`position - base` at `+0x128/+0x12c` vs `+0x488/+0x48c`) at a render seam
  before the panel's marker layer is drawn, compute
  `correction = (floor(offset_x + 0.5) - offset_x, floor(offset_y) - offset_y)`,
  and add that subpixel correction to the child body position or the sprite offset. Keep the
  child's resting screen point on an integer so it lands on the panel's snapped grid.

Full derived formula and validation notes: [strategic-map-gui.md §4](strategic-map-gui.md#4-pixel-snapping-and-map-mode-control-alignment).
