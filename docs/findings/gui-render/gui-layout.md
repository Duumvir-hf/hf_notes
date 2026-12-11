# GUI widget: layout, registry, click and input path

[Index](README.md) · [Evidence legend](../../README.md) · [Full datatype](../../../ref/ghidra_export/2026-12-11/gui_Highfleet.exe.unpacked.exe.h) · [Custom GUI guide](../../../hf_graphics/custom-gui-implementation.md)

Written **2026-12-11** against the shared Ghidra program
(`Highfleet.exe.unpacked.exe`, Steam 1.163, base `0x140000000`). It collects the
facts an external tool needs to *read* the interface and *drive* it, rather than
draw new widgets. Every claim is `[code]` unless marked.

## 1. Object shape

| Item | Value |
|---|---|
| `GUI` size | `0xE70` (3696) |
| `Body` prefix | `0xA40`; `GUI`'s own members start at `0xA40` |
| Class code | `0x4000f` (`CODE_GUI`), written to `IObject.code` at `+0x28` |
| Vtable | `0x140360ed8` (`GuiVFTABLE`), 107 slots, `0x358` bytes + RTTI |
| Allocation | `operator new 0x140334094`; `GUI_DefaultConstructor 0x14012a910` |

`GUI_HandleClick` is vtable slot `+0x108` (`0x14012d050`). `Body_OnClick`
(`0x140018fb0`) is the slot's non-GUI body implementation, so the slot is the
generic "this element was clicked" entry.

## 2. Fields that matter for automation

| Offset | Field | Notes |
|---|---|---|
| `+0xA40` | `m_guid` / identifier | stable element name (`MAP_CITY_BUTTON`, `INV_SLOT`, `START`) |
| `+0xA60` | `m_value_str` | formatted numeric value of sliders/counters |
| `+0xA80` | `m_value` (f32) | raw value |
| `+0xCA8` | `m_text` | primary label |
| `+0xCE8` | `m_note` | appended after the label |
| `+0xD08` | `m_str` | rich-text label |
| `+0xCA0` | `m_clickable` | 1 = will accept a click |
| `+0xCA1` | `m_checkable` | toggle-style element |
| `+0xCA2` | `m_textable` | 1 = draws `value_str` instead of `text` |
| `+0xC7D` | `bIsChecked` | toggle state (inside `unknown_0c78h`) |
| `+0xC98` | `bIsEditing` | text field is capturing keystrokes |
| `+0xC7C` | `bOpacityHalved` latch | non-zero rejects the click in `GUI_HandleClick` |
| `Body+0x95C` | `screenPos` (Vec2) | cached screen-space origin |
| `Body+0x98C` | `computedOpacity` | 0 means the element is not drawn |
| `Body+0x8F8` | `m_opacity` | widget's own opacity |
| `Body+0x91E` | `m_shake_enabled` | camera-shake on projection |

The registry is a `std::list`: head pointer at `0x143a13ac8`
(`GUI_ELEMENTS`), count at `0x143a13ad0`. Each node is `{ next, prev, ... }` with
the element pointer at `node+0x10`; the walk ends when it returns to the head.
This is the same bounded walk used by `hf_mod_support::gui::scan_gui_list`.

## 3. Click path (what a synthetic click must reproduce)

```
mouse-up event (type 4)
  SomethingInputTask 0x14018DBF0
    case 4 → Map_HandleMouseInput(playerRecord, button)      0x140186AD0
      hit test / hover state, editor veto
      element->vtable[+0x108](element, button, playerRecord)  → GUI_HandleClick 0x14012D050
        virtual IsActive (vtable +0x78) must be true
        m_clickable (+0xCA0) must be set
        bOpacityHalved (+0xC7C) must be clear outside the editor
        checkable (+0xCA1) toggles through vtable +0x318 / +0x320
        backnameFocus resolution when unchecked and not editing
        GUI_ClickFunc(ctx=playerRecord, element, button, *(i32*)(element+0xA80))
```

Two consequences:

- **The button argument is 1 = left / 2 = right, not press/release.** The native
  dispatcher already runs on release.
- **A click needs `ctx`.** It is the per-player input record pointer
  (`0x1439e9388` is player 0; vector stride `0xF0`), not a GUI pointer. The
  record is also what `GUI_ClickFunc` uses for link/tooltip state.

The mouse-down phase (type 3) only arms per-button state at `record+0xA8/+0xA9`
and feeds a focused text field through vtable `+0x308`
(`Gui_HandleTextInputKey`); the up phase consumes the armed flag. Calling
`element->vtable[+0x108]` directly therefore reproduces a *release* without the
down phase — sufficient for buttons, toggles and list rows, insufficient for
drag-and-drop.

## 4. Input pump and synthetic events

`SomethingInputTask` drains HGE's event queue with the HGE vtable call `+0x2C0`
(`Input_GetEvent`) and switches on the event type:

| Type | Meaning | Effect in the pump |
|---|---|---|
| 1 | key down | `Input_HandleKeyDown` (bindings, text fields) |
| 2 | key up | `Input_KeyUp` |
| 3 | mouse button down | arms `record+0xA8/+0xA9`, may feed a text field |
| 4 | mouse button up | `Map_HandleMouseInput(playerRecord, button)` |
| 5 | mouse move | adds the delta to `record+0x80/+0x84` |
| 6 | wheel | accumulates at `record+0x90`, zoom in campaign |

`Input_PushEvent 0x140173910` builds the engine's own 40-byte event record and
appends it to the queue at `hge+0xB08`. Signature (7 arguments):

```
Input_PushEvent(HGE *hge, int type, uint key, uint flags, uint modifiers, int x, int y)
```

- type 1/2: `key` is the Windows virtual-key code (`W` = 0x57, `Space` = 0x20);
  `modifiers & 0x40` suppresses the key-state bit.
- type 5: `x`/`y` are client-area coordinates, stored at record `+0x14/+0x18`.
- type 6: `key` is the wheel delta, stored at record `+0x10`; `x`/`y` are
  screen coordinates and are converted with `ScreenToClient`.
- The function also updates HGE's key-state bytes (`hge+0xA06+key`) and
  `hge+0x9F0..0xA00` (last key, last char, cursor), so the normal bindings and
  `Input_GetMousePos` see a self-consistent state.

Pushing events from a game-thread hook is the highest-fidelity route for keys and
for coordinate-based mouse work; element clicks can skip it and call the vtable
entry directly (section 3).

## 5. Scene gates

| Global | Meaning |
|---|---|
| `0x147FC6FD0` | in campaign (strategic map) |
| `0x1403EF369` | in menu |
| `0x147FC6FB7` | arcade battle |
| `0x1403EF368` | in shipworks editor |
| `0x1403EF36A` | loading constructor / editor gate |
| `0x143A158FC`, `0x143A13E5C` | frame width, frame height |

## 6. Practical notes

- Read the registry on the game thread only; element pointers die on scene
  rebuild. Re-resolve by `m_guid` for every action instead of caching.
- `computedOpacity == 0` is the cheapest "not on screen" test; several rebuild
  passes leave the element alive but hidden.
- Hover and highlight are separate globals (`g_pHoveredGuiElement`,
  `g_pHighlightedGuiElement`) updated by the hit test. A direct vtable click
  does not require them, but handlers that special-case `INV_SLOT` /
  `LOADOUT_LIST` inside `Map_HandleMouseInput` do.
- `Gui_HitTestPoint 0x14015F540` and `get_screen_pos` are the native ways to go
  from pixels to an element if coordinate clicks are needed.

## 7. Evidence

- Datatypes: [GUI](../../../ref/ghidra_export/2026-12-11/gui_Highfleet.exe.unpacked.exe.h),
  [Body](../../../ref/ghidra_export/2026-12-11/body_Highfleet.exe.unpacked.exe.h),
  [GUI vtable](../../../ref/ghidra_export/2026-12-11/guivftable_Highfleet.exe.unpacked.exe.h).
- Click entry and arguments: `GUI_HandleClick` 0x14012D050 decompilation;
  dispatcher call at `Map_HandleMouseInput` 0x140186AD0 (`vtable +0x108`).
- Input record layout: [structures.md](../../structures.md) "Per-player input record".
- Event types and `Input_PushEvent`: `SomethingInputTask` 0x14018DBF0 and
  `Input_PushEvent` 0x140173910 decompilations; HGE constants (`INPUT_KEYDOWN`
  … `INPUT_MOUSEWHEEL`) are the supporting guide.
- Field semantics per offset: the per-field comments in the GUI/Body exports
  above, which cite the property registration and the write sites.
