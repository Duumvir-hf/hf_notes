# Native `MAPMODE_FLEET` children: knobs, counter and artillery button

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Implemented in
`hf_ccu v0.3.64`. **Code-derived** (`[code]`); the maintainer runs the in-game check.

This replaces the seam-drawn overlay with native cockpit controls. The engine now owns their
visibility, lighting, depth, shake and lifetime; no per-frame draw decision remains.

## Why a return hook

`GUI_initializeFleetMapGui` `0x1401e2300` creates `MAPMODE_FLEET` and its vanilla controls in one
pass, then sets the panel `Link` at `0x1401e332b`. The function has exactly one `RET`
(`0x1401e4a85`); the epilogue block at `0x1401e4a7c` is:

```text
1401e4a79  MOV RSP, R11
1401e4a7c  POP R15        <- detour site, 6 bytes stolen
1401e4a7e  POP R14
1401e4a80  POP R13
1401e4a82  POP R12
1401e4a84  POP RBP
1401e4a85  RET
```

The hook is `detour_trampoline(0x1401e4a7c, 6)`: call the native builder, replay
`pop r15/r14/r13`, jump to `0x1401e4a82`. At the detour site `RSP` is 16-byte aligned (five
saved registers below the entry `RSP`), which is what `preserved_call` expects; the saved
registers are restored by the replayed pops, so the callback may clobber them. `R11` is no
longer needed because `MOV RSP,R11` has already run. The panel Link is set, the cockpit tree
is complete, and no early-return path exists.

## Parent

`MAPMODE_FLEET` is the node of the global `Link` at `0x143a13e90` (`node = +8`, i.e.
`0x143a13e98`). It is stage `0x41`, so a child stage of 2 lands on layer `0x43` and stage 3 on
`0x44`.

## Seven-step native build

For each of `CCU_BTN`, `CCU_KNOB_L`, `CCU_KNOB_R`, `CCU_COUNT`:

1. `New(0xe70)` then `GUI_DefaultConstructor` (`0x14012a910`).
2. Attach through the parent's vtable `+0x50` (`Node::add`) with two trailing zero arguments.
3. `Body_ConfigureGuiShell` (`0x14016a350`, GUI vtable `+0x2c0`). The **caller** stack layout is
   width `[rsp+0x20]`, height `[rsp+0x28]`, text `0x30`, backname `0x38`, focus `0x40`, use
   `0x48`, font `0x50`, scale `0x58`; x/y are `XMM2`/`XMM3`. (The maintainer's list starts at
   the callee-entry `[rsp+0x28]`, one slot higher because the return address is on the stack.)
   All string pointers must be non-null; unused ones are `""`.
4. `Body_AddSprite(child, 0, name, -1.0f, false, -1)`. The index becomes `Sprite+0x114` and is
   added to the body stage by `Body_UpdateHudMarkers`; 0 keeps the campaign layer.
   * Button: `button_artillery`.
   * Knobs: `radio_switch_01_sh`, offset its sprite position `+0x58/+0x5c` by `+5/+10`, then
     `radio_switch_01`.
5. `GUI_Load` (`0x140163110`, vtable `+0x88`).
6. `resetGuiStrings` (`0x14015cc30`), immediately after Load. The 1.163 body clears only
   `mediaHandle` (`+0xb78`) and the four backname strings (`+0xab8`, `+0xad8`, `+0xaf8`,
   `+0xb18`); it does **not** touch sprites, `guid`, fontname or text. That is why the click
   path cannot resolve a missing `backnameFocus` and make the widget vanish.
7. Set the final fields, in this order: sprite offsets/scales (knobs), fontname `+0xd88`
   (`EscadraName_AssignFromCStr` `0x140015390`), fontcolor `+0xa8c` (`0x00RRGGBB`),
   text `+0xca8`, align `+0xdb4`, stage
   `+0x8d8`, and the flags. `Body::Add` rebases the stage at attach time, so the stage write
   belongs after the build.

## Control layout

| guid | stage | layer | clickable | focusable | wheelable | art/text |
|---|---|---|---|---|---|---|
| `CCU_BTN` | 2 | `0x43` | 1 | 1 | 0 | `button_artillery`, 86x41 at `(1292.5,280.5)` |
| `CCU_KNOB_L/R` | 2 | `0x43` | 0 | 1 | 1 | shadow + `radio_switch_01`, 40x41 at `(1355/1417,253)` |
| `CCU_COUNT` | 3 | `0x44` | 0 | 0 | 0 | `radio_20`, white, blend 2, align 2, 114x21, `sign_shell_hi` icon |

Positions are parent-local: `screen_centre - half_extents - panel_base(+0x488/+0x48c)`.
The knobs keep the 0.5 sprite scale and the native shadow offset `+5/+10`.

## Input

* `GUI_ClickFunc` (`0x14012f120`): `CCU_BTN` opens the shelling menu and swallows the click (it
  refuses while a warhead is armed, `MAP_TARGET_TOOL`); `CCU_KNOB_L/R` also return true so a
  press on a knob cannot start a map drag.
* `GUI_WheelFunc` (`0x140159440`): an entry hook at `0x140159449` matches the two knobs and
  owns the wheel; see the v0.3.72 section for the dispatcher, the delta units and the hook
  bytes. There is no `Input_PushEvent` detour any more.
* The tick writes the accumulated knob angle into each sprite's `+0x60` and refreshes the
  counter text when `counter_shells()` changes.

## Removed

The `Body_UpdateRenderTransform` stage detour, the M11 fallback draw, the `hgeFont` counter, the
`GetAnimation`/`RenderEx` seam sprites, and the late tick/ensure creation path are gone.

## Notes and risks

* The return hook depends on `0x1401e4a7c` being the aligned saved-register block; the address
  is re-checked in 1.163 and the function has one `RET`.
* `Body_ConfigureGuiShell`'s width/height were verified against the callee: caller `0x20/0x28`,
  callee-entry `0x28/0x30`.
* `resetGuiStrings` clears only the media handle and backnames, confirmed from the 1.163 body.
* Failure is logged once as `CCU: native controls not built: …`; success as
  `CCU: native MAPMODE_FLEET controls built`.
* If a control is missing, first check the parent Link `0x143a13e90+8`, the build log, and the
  child's final `+0x8d8`/`+0x114` layer values.

Related: [n4-panel-composite.md](n4-panel-composite.md), [../04-draw-order-and-symptoms.md](../04-draw-order-and-symptoms.md).

## v0.3.65 follow-up: click and counter text

The v0.3.64 log (`Highfleet_2026-12-09_15-09-30.log`) shows all four children in the GUI
dumps, active and at the intended positions:

```text
CCU_BTN[Gui]    act=2 pos=(-213,-260) size=86x41
CCU_COUNT[Gui]  act=2 pos=(-91,-242)  size=114x21
CCU_KNOB_L[Gui] act=2 pos=(-150,-287) size=40x41
CCU_KNOB_R[Gui] act=2 pos=(-88,-287)  size=40x41
```

Two gaps remained:

* **Button click.** The `GUI_ClickFunc` handler required `OVERLAY_LIVE`, which is set from the
  tick and can be false at the input moment. v0.3.65 removed that gate (keeping only
  `map_ready`, prelanding and the missile-targeting guard), added
  `CCU: button click …` / `CCU: shelling menu open=…` logs, and swaps the button sprite to
  `button_artillery_check` for six ticks as click feedback.
* **Counter text.** *(Superseded by the v0.3.67 correction below: the real cause was the
  broken `CopyString` call, not a missing sprite/marker.)* The text element has no sprite, so
  `Body_UpdateHudMarkers` may not create a marker/transform for it; `GUI.computedOpacity`/
  `screenPos` then stay unset and the native text is invisible. v0.3.65 adds a zero-scale `sprite_unset` backing sprite to force
  marker registration/transform while remaining visually invisible.

If the counter is still invisible, the next check is whether the element receives a **type-1**
marker (`Hud_MarkerType1Render` `0x1402e1140` calls the draw virtual at `+0x238`) or only a
type-2 sprite marker; the fallback is a native `Panel` text child or a `TextGrid`/art label.

## v0.3.66 follow-up

v0.3.65 announced the counter backing sprite but the patch did not actually land; v0.3.66 adds
it for real:

* `sprite_unset` at zero scale gives the counter a sprite/marker while staying invisible.
* `Body_UpdateHudMarkers` registers a body for the **type-1** draw-virtual pass when
  `(*(u8*)(body+0x1c0) & 5) == 5`. A plain `Gui` child only gets the type-2 sprite marker, so
  `Hud_MarkerType1Render` never calls its `Gui_Draw` text path. v0.3.66 copies those low flags
  from `MAPMODE_MISSILE_TYPE` and ORs `5`.
* One-shot probe: `CCU: counter probe flags1c0=… code=… stage=… opacity=… text_len=…
  font_len=… sprites=…`.
* Button feedback: hover `button_artillery_on`, pressed `button_artillery_check` for six ticks,
  and `switch_press` again; the click handler no longer requires `OVERLAY_LIVE`.

## v0.3.67 correction: `CopyString` needs an explicit count

The two invisible-font and crash reports have one cause. `CopyString` (`0x1400056e0`) is not a
C-string setter: its prototype is

```text
EscadraName * CopyString(EscadraName *dst, char *src, ulonglong count)
```

so a normal assignment must go through `EscadraName_AssignFromCStr` (`0x140015390`), which sets
`length = 0`, `maxLength = 0xf`, terminates the inline buffer, and calls
`CopyString(this, text, strlen(text))`. Calling `CopyString` with only two arguments leaves the
third register (`r8`) holding whatever the previous code left there:

* a small stale value writes a wrong-length font name/text (usually length 0), which is why the
  counter's `Gui_Draw` had no font and drew nothing;
* a huge stale value makes `CopyString` take the growth path and call `stringTooLongError`,
  which raises the C++ exception `0xe06d7363` seen in
  `hf_ccu_v0.3.66.dll+0x1abec` → `Highfleet.exe+0x56e0` in the 2026-12-09 15:21 crash dump.

v0.3.67 routes both counter assignments through `EscadraName_AssignFromCStr` and removes two
speculative workarounds:

* **No `meta` (`+0x1c0`) write.** `Body_UpdateHudMarkers` emits the **type-1** marker for every
  body that passes the opacity gate and has the ready flag `+0x910`; the `(meta & 5) == 5`
  test only appends a `Link` to `DAT_143faa620` (a map-object list) and is not required for
  `Hud_MarkerType1Render` to call `Gui_Draw` at `+0x238`.
* **No `sprite_unset` backing sprite.** `Gui_Draw` draws `text` with `fontname` from the type-1
  marker; a sprite is not needed to get text on screen. The button and knob sprites are drawn
  by the ordinary sprite-marker path.

The one-shot probe is now:

```text
CCU: counter probe meta=… code=… stage=… ready=… opacity=… computed=… screen=(…,…) text_len=… font_len=… sprites=…
```

`ready` is `+0x910`, `computed` is the cached inherited opacity `+0x98c`, and `screen` is the
cached projected position `+0x95c/+0x960`.

## v0.3.69: the counter's original look

The native counter first used `dinpro_18_black`, which is not what the pre-native CCU counter
looked like. The overlay's original (v0.3.45–v0.3.63) counter was `radio_20`, the same face the
game gives `MAPMODE_CARGO_GOLD` and `MAPMODE_RP`: 19x21 glyph cells with the dark readout box
baked into the art, digits and space only, drawn white with blend 2 and alignment 2. Six cells
are exactly the 114 px box.

The shell label was `Animation sign_shell_hi` of `Media/Tex/Midground2.res` (rect
4056,2512,13x29, hotspot 6,14), drawn at screen `(1481.75, 296.0)`, scale 0.5, tint
`0xFFC2B7A5`. v0.3.69 puts it back as an ordinary sprite of the counter element, so the sprite
pass draws it with the panel:

| field | value |
|---|---|
| sprite | `sign_shell_hi`, index 0 (element stage 3 lands it on layer `0x44`) |
| position | counter centre + `(67.25, -1.5)` (v0.3.71; 10 px above the seam-drawn `(1481.75, 296.0)`) |
| scale | `0.5` (6.5x14.5 px) |
| colour | RGBA `(194, 183, 165, 255)/255` = `0xFFC2B7A5` |

The counter element's centre is `(1414.5, 298.0)`, which is the vertical centre of the old
line (top 287.5 + 21/2), so `Gui_Draw`'s centred label and the sprite land exactly where the
seam-drawn counter and icon were. Probe expectation: `font_len=8`, `text_len=6`, `sprites=1`.

Version note: the v0.3.68 build bumped only the version and changelog; the source patch did not
land in it. The real change is v0.3.69.

v0.3.70 raised the icon 15 px from the seam-drawn point (`+8.5` → `-6.5`) and v0.3.71 lowered it
5 px (`-6.5` → `-1.5`), so it now sits 10 px above the old seam-drawn point. Native sprite
offsets are 1:1 with the panel (the counter is not scalable), so the px are exact.

## v0.3.72: native wheel and the final input cleanup

Rollback anchor for the last build before this change: tag `ccu-known-good-v0.3.71`.

### Dispatch chain

`SomethingInputTask` (`0x14018dbf0`) accumulates wheel events into `InputTask+0x90` as a float
(`case 6` at the event drain: `+0x90 += (float)key`). When it is non-zero, it picks
`g_pHighlightedGuiElement` (or `g_pHeldShipPart` if a ship part is held) and calls the GUI wheel
virtual at vtable `+0x2b0` (`0x14018e486`, `XMM1 = InputTask+0x90`). That slot is
`GUI_HandleWheel` (`0x14012ee40`), which checks active (`[vtable+0x78]`) and `wheelable`
(`Body+0xa3b`), then calls `GUI_WheelFunc(context, element, delta)` with the element in RDX and
the delta in XMM2.

The raw-input wheel handler has already divided the Win32 signed `usButtonData` by 120
(`0x14017e874`: `MOVSX ECX, word ptr [RDI+0x1e]`, then the `0x88888889` magic multiply and
`SAR 6`), so one notch is ±1.

### Vanilla formulas

| guid | rotation formula |
|---|---|
| `RADIO_BEARING_SWITCH` (20 chars) | `delta * mouseWheel / 20.0` |
| `MAPMODE_RADAR_BEARING` (21) | `delta * mouseWheel / 15.0` |
| `MAPMODE_IRST_BEARING` (20) | `delta * mouseWheel / 30.0` |
| `MAPMODE_FUEL_HANDLE` (19) | `delta * mouseWheel * 5.0` (integer fuel, not a sprite angle) |

`mouseWheel` (`0x1403c0e0c`) is 1.0 in the static image and can be changed by the options.
CCU keeps its own `delta * mouseWheel / 10.0` so the feel stays the one already tested.

### Hook

The function's first bytes are `48 85 D2` (`test rdx,rdx`) and `0F 84 B5 11 00 00`
(`jz 0x14015a5fe`) — the null guard — then `48 8B C4` (`mov rax,rsp`) and `48 89 58 08`
(`mov [rax+8],rbx`) at `0x140159449`, and `push rbp` at `0x140159450`. The only code caller is
`GUI_HandleWheel`, which already dereferenced the element, so the hook is placed *after*
the null guard and steals the two `mov`s (7 bytes). The trampoline calls the handler, and on a
match returns a bare `ret` (skipping the whole native body, which swallows the wheel); otherwise
it replays the two stolen instructions and jumps back at `0x140159450`.

On a match CCU turns the knob (`KNOB_ANGLE`, wrapped to ±π), plays `switch_on` (15.0, pitch
0.7), applies `delta.round()` steps of the knob's 100/10 shell increment, re-writes the sprite
angles and refreshes the counter text. The one-shot line
`CCU: native wheel reached knob N` proves the native dispatch reaches the child.

### Removed

`PUSH_EVENT`, its six-byte prologue, the event-type constants, `PRESS_TARGET`, `WHEEL_STEPS`,
`DRAG_TOTAL`, `OVERLAY_LIVE`, `LAST_SHAKE`, `LAST_POINTER`, `pointer_checked`, `knob_at`,
`update_input`, `on_push_event` and `clear_input_capture`. Knob dragging is gone with them; the
wheel is the only knob input, as on the vanilla knobs. `set_flags` now gives the knobs
`clickable = 1` so `GUI_ClickFunc` sees and swallows their press.

`shade_pass_active` and its `QUIT_SHADE_*`/`SHADE_AMOUNT`/`ELEMENT_CODE`/`CODE_GUI` constants are
retained as the verified shade-test reference (marked `#[expect(dead_code, ...)]`); they no
longer gate CCU input.

### Verified on 2026-12-09 (v0.3.72, `Highfleet_2026-12-09_15-59-07.log`)

* `CCU: native MAPMODE_FLEET controls built` — all four children.
* `CCU: counter probe meta=0x8000000000000 code=0x4000f stage=3 ready=0 opacity=1.0
  computed=1.0 screen=(0,0) text_len=6 font_len=8 sprites=1` — the probe runs at build time,
  before the game's HUD-initialise pass sets `+0x910`; `ready=0` and `screen=(0,0)` there are
  expected, and the strings are the restored `radio_20` (8) and six digits.
* `CCU: native wheel reached knob 0` — the `GUI_WheelFunc` hook is reached with a CCU knob as
  the highlighted element, so the hovered-element pick does return the custom child.
* `CCU: button click …` / `CCU: shelling menu open=true`, and a full barrage ran with no CCU
  warning, error or crash. The last crash dump in `Modloader/logs` is still the v0.3.66
  `CopyString` one from 15:21.
