# GUI shell initializer frame and the HGBB shop icon (1.163)

[All findings](../README.md) · [Engine index](README.md) · [Native GUI cookbook](../../../hf_graphics/native-gui.md) · [Images and sprites](../../../hf_graphics/images-and-sprites.md) · [Supplies-room hover/tooltip](supplies-room-hover-tooltip.md)

The body virtual slot `+0x2c0` is `Body_ConfigureGuiShell` at `0x14016a350`. It is the native initializer behind many panels, labels and shop controls: it copies the identifier and shell strings into the `Body`/`Gui`, sets the GUI metadata, and calls `CreateShell` (`0x14004edd0`) for the mesh box and world position.

> **Modding caveat: do not call the `+0x2c0` initializer with stack arguments from a Patchy callback.** Patchy saves clobberable registers onto the stack, which shifts the stack arguments the game function reads. A CCU build that called the 14-slot frame this way crashed at `0x14016a463` with `RSI = 0x41900000` (18.0f, the position Y) where the background name was expected. The 14-slot frame below is reverse-engineering evidence, not a usable fix. Build the control by writing the GUI fields directly (as CCU v0.2.35 does), or from a native assembly stub that sets up the stack frame itself.

Status: addresses and body reads re-checked read-only in Ghidra on `Highfleet.exe.unpacked.exe v1.163` on 2026-12-02. The HGBB layout and icon resource were read from the local `highfleet-allies` CCU source and shipped media. The crash and the v0.2.35 replacement are recorded in the CCU changelog. Tags: legend in [`../../README.md`](../../README.md).

## Native frame (RE evidence, not a call recipe)

This is the semantic frame of the native function. It is not a recommendation to call it from a Patchy callback.

| Slot | Where | Role | Body field |
|---|---|---|---|
| 1 | `RCX` | `this` (`Body`/`Gui`) | - |
| 2 | `RDX` | identifier / element name | `+0xa40` |
| 3 | `R8` | ignored pointer | - |
| 4 | `R9` | ignored pointer | - |
| 5 | `XMM0` | mesh box width | `CreateShell` extent |
| 6 | `XMM1` | mesh box height | `CreateShell` extent |
| 7 | `XMM2` | shell position x | `+0x128` |
| 8 | `XMM3` | shell position y | `+0x12c` |
| 9 | stack | text (optional; `null` skips the copy) | `+0xca8` |
| 10 | stack | background resource name | `+0xab8` |
| 11 | stack | background_focus resource name | `+0xad8` |
| 12 | stack | background_use resource name | `+0xaf8` |
| 13 | stack | font name | `+0xd88` |
| 14 | stack | font scale | `+0xda8` |

The function body reads the stack arguments at `[RSP+0x100]`..`[RSP+0x128]` into `RBP`, `RSI`, `R14`, `R15`, `R12` and the font scale, then copies them to the fields above:

```asm
14016a38a MOV RBP,[RSP+0x100]   ; text          -> +0xca8
14016a392 MOV RSI,[RSP+0x108]   ; background    -> +0xab8
14016a39a MOV R14,[RSP+0x110]   ; focus         -> +0xad8
14016a3a2 MOV R15,[RSP+0x118]   ; use           -> +0xaf8
14016a3aa MOV R12,[RSP+0x120]   ; font          -> +0xd88
14016a4d9 MOVSS XMM0,[RSP+0x128] ; font_scale  -> +0xda8
```

The identifier is copied to `+0xa40`. `CreateShell` is called with `XMM2`/`XMM3` as the position and with the mesh box extents from the two stack slots immediately before the text.

### Verified call sites

| Site | Caller | Use |
|---|---|---|
| `0x1401cc39c` | `Gui_BuildBuyAmmoPanel` (`0x1401cc2a0`) | main ammo shop panel |
| `0x1401cc56c` | `Gui_BuildBuyAmmoPanel` (`0x1401cc2a0`) | ammo icon label, then `+0xd88` is overwritten with `flash_large` |
| `0x1402d7a69` | pre-combat builder (`0x1402d7620`) | `PRECOMBAT_OK` and related pre-combat controls |
| `0x1401e1c18` | `Map_RenderSky` (`0x1401e1750`) | full-frame map sky/blackout controls |

## The 14-slot call was an unsafe experiment

CCU v0.2.33 declared this 14-slot shape and called it from a Patchy callback:

```rust
type GuiShellInitFn = unsafe extern "C" fn(
    *mut u8,
    *const u8,
    *const u8,
    *const u8,
    f32,
    f32,
    f32,
    f32,
    *const u8,
    *const u8,
    *const u8,
    *const u8,
    *const u8,
    f32,
);
```

It crashed, and it is **not** a working recipe. The crash was at `0x14016a463`: the faulting `RSI` was `0x41900000` (18.0f, the caller's position Y) instead of the background resource name. The Patchy developer confirmed that stack arguments are unreliable from a Patchy callback: Patchy's register-save frame pushes saved registers onto the stack, so the callee's `[RSP+0x100]`-style reads land on shifted data.

A read-only pass over the same function and its native callers also shows **two more stack floats immediately before the text**:

* `[RSP+0x20]` = mesh width;
* `[RSP+0x28]` = mesh height;
* `[RSP+0x30]` = text;
* `[RSP+0x38]` = background;
* `[RSP+0x40]` = focus;
* `[RSP+0x48]` = pressed/use;
* `[RSP+0x50]` = font;
* `[RSP+0x58]` = font scale.

`Body_ConfigureGuiShell` reads its six string/scale slots starting at `[RSP+0x100]` (`entry RSP + 0x38`), i.e. the **third** stack slot, and reads `[RSP+0xf0]` / `[RSP+0xf8]` (the first two stack slots) for `CreateShell`'s extents:

```asm
14016a52a MOVSS XMM3,[RSP+0xf8]   ; entry+0x30: mesh height
14016a533 MOVSS [RSP+0x20],XMM3
14016a539 MOVSS XMM3,[RSP+0xf0]   ; entry+0x28: mesh width
14016a542 MOVAPS XMM2,XMM7        ; entry XMM3: position y
14016a545 MOVAPS XMM1,XMM6        ; entry XMM2: position x
```

So the native Win64 frame has **16 declared slots**, not 14: four pointers, six floats (two ignored, then x, y, width, height), five string pointers and the font scale. Neither the 14-slot nor the legacy 12-slot declaration reproduces that native stack order. The 12-argument shape with only two pointers before the floats puts text and background in `R8`/`R9`.

### Safe alternatives

1. **Write the fields directly.** Allocate and construct the GUI, attach it to the parent, assign the native strings, then write the scalar fields. This is what CCU v0.2.35 does for the HGBB offer. It avoids stack arguments entirely.
2. **Use a native assembly stub** when a stack-argument call is unavoidable: the stub owns the register/stack setup and calls the game function from native code, rather than from Patchy's shifted callback frame.
3. Keep calls such as `GUI::Load` (`0x140163110`) and `Gui_LayoutText` (`0x1401636d0`) as register-only calls; they do not need a reconstructed stack frame.

## Why a misaligned initializer shows a visible but empty GUI

The initializer only stores strings and geometry. Text is laid out later:

* **`Gui_LayoutText`** `0x1401636d0` (vtable `+0x2d8`) clears the grid at `+0xd08`, resolves the font name from `+0xd88` through `Font_SetupByName`, builds the glyph/icon grid, applies the font scale from `+0xda8`, and writes the metrics at `+0xd70` (width) and `+0xd74` (height).
* If `Font_SetupByName` returns null, the function tidies the input string and returns **without writing the grid or metrics**. The control still exists, still has its geometry and backgrounds, and still draws - it just has no text cells. That is the visible-but-empty result of a shifted font argument.
* **`GUI::Load`** `0x140163110` (vtable `+0x88`) only resolves the background (`+0xab8`), foreground (`+0xb38`) and badge sprites, then calls `Body::Load`. It does not lay out text.

The safe order is: set the strings and fields, call `+0x88` to load the sprites, then call `+0x2d8` when the text/icon markup is final.

## HGBB shop case study

The original HGBB shop offer used a **grandchild label** under an invisible parent. The supplies-room pass draws its direct children, so the label was never visible. Ammo Extended's proven shop grid ([`shop.rs`](https://github.com/logdot/ammo-extended/blob/main/ammo_extended/src/shop.rs)) uses one **direct room child** that owns the label, background and font. CCU keeps that direct-child layout but does **not** call the initializer.

CCU v0.2.33 (14-slot call) was rolled back; v0.2.34 restored the older 12-argument call; v0.2.35, the installed build, avoids the initializer entirely. It uses `allocate_gui` + `attach_child`, writes the fields the initializer would have written, then calls `GUI::Load` (`0x140163110`) and `Gui_LayoutText` (`0x1401636d0`), both register-only calls. It also clears `gui` on the offer so room-space picking works; the tooltip is now a manual native-shaped child (v0.2.55), not a cloned native child. The full hover chain is in the [supplies-room hover/tooltip page](supplies-room-hover-tooltip.md).

The direct field construction writes:

* identifier, `backname`, `backname_focus`, `backname_use`, `font`;
* `font_scale = 1.0` on the offer, `align = 2`, `text_color`, and the `stage = 4` value;
* the `Body` flags the initializer sets (`meta`, `scalable`, `gui`, `ambient`, `help_index`, `dragable`, `selectable`, `renderlines`, `shadow`, `layer`, `focusable`, clickable, opacity);
* the hit box through `move_gui_rect`.

The offer is one direct `SUPPLIES_HGBB` child with:

* the `HGBB_ICON` background sprite; the manual tooltip child supplies the translucent box, font and rich-text grid;
* `stage = 4`, `align = 2`;
* the manual tooltip's mesh uses `mesh_render = 1` and `mesh_color = 0x77000000`;
* the label markup:

```text
{font=flash_large}{color=4293514025}{align=2}HGBB x250@00 1 GOLD@5 {animation=HGBB_ICON} @ 100 LEFT
```

The `{animation=HGBB_ICON}` directive is resolved by `Gui_LayoutText`, which is why the icon only appears after the text layout path runs with a valid font.

Local source: [`highfleet-allies/ccu/src/hgbb_shop.rs`](../../../../highfleet-allies/ccu/src/hgbb_shop.rs).

### Icon resource: `Media/Tex_Extra`, not the 4096 atlas

The `Media/Tex/Midground7.res` 4096-atlas route was tried and produced a **black square**. The working v0.2.35 icon is a plain **64 x 64** PNG in `Media/Tex_Extra`, which is already included from `media.res` line 1. The CCU media block is:

```text
Texture HGBB_TEX
{
 filename = Media/Tex_Extra/HGBB_ICON.png
 resgroup = 0
}

Animation HGBB_ICON
{
 texture = HGBB_TEX
 rect = 1,1,53,54
 hotspot = 26,27
 zorder = 0.000000
 resgroup = 0
 frames = 1
}
```

The 64 x 64 animation is drawn at texture size; scale it by `53 / 64` to match a native 53 px icon, multiplied by the icon's depth (1.8 at the supplies-room crate, CCU v0.2.67), and set the pick rect to `53 / (7 * 1.8)` by `54 / (7 * 1.8)` room units. The full resource and diagnostic detail is in [supplies-room hover/tooltip](supplies-room-hover-tooltip.md#custom-icon-texture); the depth rule is in [Depth and the room's art layers](supplies-room-hover-tooltip.md#depth-and-the-rooms-art-layers).
