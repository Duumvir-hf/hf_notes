# Native GUI and render signatures, and call-site argument truth (1.163)

Program: `Highfleet.exe.unpacked.exe v1.163`, project `HighfleetServer`, image base
`0x140000000`. Study date: 2026-12-09. Read-only.

Scope: the HGBB supplies-shop lesson (a native call stayed broken until all seven real
arguments matched) applied to GUI and render functions. Reconstruct true register + stack
argument lists from call sites and flag every argument Ghidra's prototype hides.

Related: [render pass](00-element-render-pass.md), [lighting](01-sprite-lighting.md),
[lifecycle](02-map-gui-lifecycle.md), `docs/findings/engine/gui-shell-initializer-frame.md`,
`docs/findings/engine/supplies-room-hover-tooltip.md`.

Status: complete for the 17 assigned targets. Every function was verified with
`get_function_by_address` on 2026-12-09 (entries and body sizes below are from that call).
No bodies over `0x2000` bytes were decompiled; `GUI_initializeFleetMapGui` was read from its
prologue and call sites only. All claims are `[code]` unless tagged otherwise.

## Method

1. `get_function_by_address` for every assigned address, recording entry and body span.
2. `get_function_signature` + `get_function_variables` for Ghidra's prototype and its
   claimed register/stack storage.
3. Reading the callee prologue/body (`disassemble_function` or `disassemble_bytes`) to see
   which registers and stack slots it actually consumes before overwriting them.
4. Reading at least two call sites and reproducing the exact register/stack setup.
5. Decompiling only bodies under `0x2000` bytes, and only to cross-check semantics
   (`Gui_ShowCursorTooltip`, `Gui_BuildBuyAmmoPanel`, `Gui_BuildAmmoPurchasePanel`).

## Calling convention on this binary

This is plain **Microsoft x64** (`x86:LE:64`, compiler `windows`). The critical rule for
this whole note is that **argument position decides the register slot, not the type**:

| argument position | integer / pointer | float |
|---|---|---|
| 1 | `RCX` | `XMM0` |
| 2 | `RDX` | `XMM1` |
| 3 | `R8` | `XMM2` |
| 4 | `R9` | `XMM3` |
| 5 | `[rsp+0x20]` | `[rsp+0x20]` |
| 6 | `[rsp+0x28]` | `[rsp+0x28]` |
| n | `[rsp + 8·(n-1)]` | `[rsp + 8·(n-1)]` |

Consequences that matter here:

* A float that is the **3rd** argument arrives in `XMM2`, not `XMM0`. This is why
  `Gui_CreateStdChild(parent, name, x, y)` uses `XMM2`/`XMM3` for x/y and why a
  `(body, name, x, y, width, height, ...)` prototype puts width/height at stack slots 1/2.
* Caller must reserve **0x20 bytes of shadow space** at `[rsp+0x00..0x1f]`; stack arguments
  begin at `[rsp+0x20]`. At callee entry, `[rsp]` is the return address and the first stack
  argument is `[rsp+0x28]`.
* `RSP` must be 16-byte aligned at the `call` (entry `RSP ≡ 8 mod 16`).
* Each stack slot is **8 bytes**. A `float` occupies the low 4 bytes of its slot; the high
  4 bytes are not part of the argument (the game stores them with `MOVSS`). A pointer slot
  is a full 8-byte pointer. Never pack two floats into one slot.
* **`get_function_variables` `Stack[n]` is the entry-frame offset**: `Stack[0x28]` is the
  first stack argument (caller `[rsp+0x20]`), `Stack[0x30]` the second, and so on. Ghidra's
  prototype for a correct function usually lists `Stack[0x28]` for arg 5.

### Decompiler pseudo-names

Ghidra models each vtable entry as a 0x38-byte struct of 7 pointers, so:

* `vfTable[0xb].destructor_` = vtable **`+0x2c0`** = `Body_ConfigureGuiShell` (the 12-arg
  shell initializer). Decompiled calls that look like a destructor are usually this
  initializer, e.g. `0x1401cbbe2` and `0x140202f08`.
* `vfTable[1].Serialize` = copy/attach helper (`+0x38` style slot used by `Body::Add`).
* `vfTable[2].field1_0x8` = `GUI::Load` (`+0x88`).
* `vfTable[0xb].Desearialzie` = `Gui_LayoutText` (`+0x2d8`).

Do not read a decompiled `destructor_` call as destruction when it has a name, floats and
six stack arguments; it is the shell initializer.

## Signature table

Body spans are `entry..end` from `get_function_by_address` (end exclusive). "Verified"
means register/stack reads seen in the callee body and reproduced at the listed call sites.
`+0xa40` etc. are `Body`/`Gui` fields from the existing structure notes.

| address | function (span) | Ghidra prototype | verified parameters in order (reg / stack) | evidence (call sites) | hidden / misleading args | breaks if called as Ghidra says |
|---|---|---|---|---|---|---|
| `0x14016a350` | `Body_ConfigureGuiShell` (0x26c) | `void(Body* body, char* name, float width, float height, float x, float y, char* id, char* link2, char* owner, char* routeSlot, char* errorText, int slotType)` | RCX=`body`; RDX=identifier→`+0xa40`; `XMM2`=x→`+0x128`; `XMM3`=y→`+0x12c`; `[rsp+0x20]`=width (f32)→`CreateShell` extentX; `[0x28]`=height (f32); `[0x30]`=text→`+0xca8` (NULL skips); `[0x38]`=background→`+0xab8`; `[0x40]`=focus→`+0xad8`; `[0x48]`=use→`+0xaf8`; `[0x50]`=font→`+0xd88`; `[0x58]`=fontScale (f32)→`+0xda8` | `0x1401cc39c`, `0x1401cc56c` (`Gui_BuildBuyAmmoPanel`); `0x1401e1c18` (`Map_RenderSky`); `0x1401dafb5` (`Title_BuildControlsPanel`); `0x140202f08` (`Gui_CreateStdChild`). Reads: `0x14016a38a`–`0x14016a4d9`, `0x14016a52a`–`0x14016a54b` | Count is right (12 slots) but the **four floats are permuted**: Ghidra's width/height are really x/y, Ghidra's x/y are really width/height; `slotType` is a **float** font scale, not int | Panel appears at `(width, height)` with size `(x, y)`; e.g. a 240×85 panel at (0,0) becomes a 0×0 panel at (240,85). From a Patchy hook the stack slots are also shifted (see below) |
| `0x140202e30` | `Gui_CreateStdChild` (0x110) | `void(void* parent, char* name, float argXmm2, float argXmm3)` | RCX=parent; RDX=child name; `XMM2`=x; `XMM3`=y. No stack args | `0x1400b0159`, `0x1400b0178`, `0x1400b0197` (`mainDialogWithChoices`); internal init call `0x140202f08` | None. `argXmm2/argXmm3` are x/y. Adds a 5×5 child with `sprite_unset` / `gui_std` / `gui_std_focus` / `gui_std_click` / `flash_large_shadow` | Nothing if the 4 arguments are used. Any wrapper that adds a dummy argument shifts x/y |
| `0x14001be50` | `Body_AddSprite` (0x10c) | `Sprite*(Body* this, int stage, char* animName, float animSpeed, bool asFileName, int insertIndex)` | RCX=`body`; EDX=`index`→sprite`+0x114`; R8=animation resource name; `XMM3`=float→sprite`+0xdc` via `0x1402e21b0`; `[rsp+0x20]`=byte `asFileName` (arg 3 of `Sprite_SetAnimationName`); `[0x28]`=int insertion position, `-1` = append. Returns `Sprite*` in RAX | `0x14026a533` (`Part_ApplySideBackdrops`); `0x1400bd5dd` (`Body_ApplyEditorLogicCommands`); `0x1401c5cd6` (`Gui_ShowCursorTooltip`). Decompiled `Gui_BuildBuyAmmoPanel` call drops the two stack args entirely | The current prototype stores `asFileName` and `insertIndex`; older notes saw them as `<UNASSIGNED>` / `Stack[0x30]`. The decompiled call shape (`Body_AddSprite(gui,0,name,-1.0f)`) still hides both stack args | With 5 arguments the int `insertAt` lands in slot 1 and is read as `asFileName`; slot 2 (real insertion index) is whatever the caller left there, so the sprite is inserted at an arbitrary index or the vector corrupts |
| `0x140052070` | `Gui_DrawScaledShape` (0x33) | `undefined(Body* body, float width, float height, int sides)` | RCX=`body`; `XMM1`=width; `XMM2`=height; `R9D`=sides (`-1` = 4-sided/1/√2 octagon factor). Tail-jumps to `handleBodyMesh?` with xDir=width·0.5, yDir=height·0.5 | `0x1401cc41b` (`Gui_BuildBuyAmmoPanel`, `R9D=EDI`, XMM1/XMM2 from sprite `+0x188/+0x18c` × 1/7); thunk `0x14016a100`–`0x14016a11c` (XMM1=`+0xd70`, XMM2=`+0xd74`, `R9D=-1`) | None | Nothing; 4 slots are correct |
| `0x14001c300` | `handleBodyMesh?` (0x198) | `undefined(void* body, undefined4 vertex_count, undefined4 xDir, undefined4 yDir)` — `XMM2/XMM3` typed as `undefined4` | RCX=`body`; EDX=vertexCount; `XMM2`=xDir (float); `XMM3`=yDir (float). Requires `body+0x1b8` mesh, xDir>0, yDir>0, count>0; fills ellipse points and calls vtable `+0x1f8` | `0x14005209f` (tail of `Gui_DrawScaledShape`); `0x14004ee7f` (`CreateShell`: EDX=4 or stack vertexCount, XMM2=0.5·extentX, XMM3=0.5·extentY); `0x1401c5f79` (`Body_SetBalloonAppearance`: EDX=4) | None in placement; only the two `float` parameter types are wrong | Nothing at ABI level; a caller that passes the floats in `XMM0/XMM1` (wrong position) instead of `XMM2/XMM3` builds a degenerate mesh and skips the vtable call |
| `0x140052a10` | `Gui_SetSpriteAnimation` (0x68) | `undefined(GUI*, undefined4 XMM1, undefined4 R8D, undefined1 R9B, undefined4 <UNASSIGNED>)` | RCX=`GUI`; RDX=animation name (passed straight to `Sprite_SetAnimationName` `0x1402e2030`); R8D=sprite index (0-based into the `+0x8c0` sprite vector); R9B=`asFileName`; `[rsp+0x20]`=float→sprite`+0xdc`, skipped when 0 | `0x1401bc587` (`Gui_ApplyMissionShipMapMode`: RDX=`"button_03_on"` @`0x1403645e8`, R8D=1, R9D=0, `[rsp+0x20]`=0.0); `0x14014f2f1` (`setupPropsSecondaryMapModes`: R8D=1, R9D=0, `[rsp+0x20]`=0.0) | **RDX is missing from the prototype**, and the `XMM1` float it invents does not exist | The animation name is read from whatever RDX holds; `Sprite_SetAnimationName` then reads a garbage pointer. The float value is also interpreted from a slot the caller never set |
| `0x1401c5b40` | `Gui_ShowCursorTooltip` (0x3d8) | `undefined(EscadraName* textureName, EscadraName* backgroundName, EscadraName* tooltipText)` | RCX=cursor texture/animation name; RDX=tooltip background style name; R8=tooltip markup text. Three mutable `EscadraName*`; no stack args. Calls `String_Tidy` on all three at `0x1401c5ec4`–`0x1401c5ed9` | `0x1401ddaec` (`Gui_ShowRepairMerchantCity`), `0x1401eb874` (`Precombat_BuildCardLayout`); prologue `0x1401c5b76`–`0x1401c5b87`; tidy tail `0x1401c5ec4` | No hidden args, but the **arguments are consumed/destroyed**, not borrowed. Decompiled body creates the cursor body at stage `0x45` and wraps the text in `dinpro_25_bold` | Passing C strings or Rust buffers cast to `EscadraName*` makes `String_Tidy` read fake length/capacity and free a non-heap pointer - a crash, not a cosmetic bug |
| `0x140172aa0` | `Gfx_QuadRenderEx` (0x3e) | `void(GfxQuad* quad, float x, float y, float rotation, float halfWidth, float halfHeight)` | RCX=`quad`; `XMM1`=x; `XMM2`=y; `XMM3`=rotation; `[rsp+0x20]`=scaleX/halfWidth; `[rsp+0x28]`=scaleY/halfHeight. Tail-submits through quad vtable `+0x2e0` | `0x14030ca5e` (`VideoTask_RenderMapScene`); `0x140166c9d` (`Gui_Draw`: XMM1 computed, XMM2=XMM6, XMM3=XMM15, stack XMM9/XMM10) | None hidden in count; the two scales are **stack** arguments, not `XMM4/XMM5` | A 5-argument call leaves `halfHeight` to be read from caller `[rsp+0x28]`; quads render with a stale/uninitialised height |
| `0x140244b00` | `Gfx_DrawCircleClipped` (0x2d8) | `undefined(undefined ×9)` — every parameter is `<UNASSIGNED>` | RCX=`Vec2*` centre; `XMM1`=radius; R8D=ARGB colour (e.g. `0x55ffffff`); R9B=zoom-radius flag; `[rsp+0x20]`=byte; `[0x28]`=int (2/3); `[0x30]`=int (1/2); `[0x38]`=`Vec2*` clip bound A; `[0x40]`=`Vec2*` clip bound B | `0x14010b410` (`displayLables`: R8D=`0x55ffffff`, R9D=0, stack `0/3/1/&A/&B`); `0x140249e3b` (`Hud_DrawTargetDistanceLabel`: R8D=EBX, R9D=0, stack `0/3/2/&A/&B`) | **Everything**: Ghidra gives no storage, so a call built from the prototype puts all arguments in the wrong registers | Colour/flag read from unset registers; the clip pointers come from caller stack, so the circle is clipped against garbage and may disappear |
| `0x1402e30e0` | `playSFXSound` (0x49c) | `float(int channel, char* soundName, Node* owner, float volume, float pitch, float* fadeVolume, float* pitchScale, bool loop, int falloffBand, bool, bool persistent, float pan, bool freeOnLevelLoad)` | ECX=channel; RDX=name; R8=owner; `XMM3`=volume; `[rsp+0x20]`=pitch; `[0x28]`=fadeVolume; `[0x30]`=pitchScale; `[0x38]`=byte; `[0x40]`=int falloff; `[0x48]`=byte; `[0x50]`=byte persistent; `[0x58]`=float pan; `[0x60]`=byte | `0x14004afcf` (`PlayMorseSound`); `0x140052e71` (`Body_InitializeCannonShell`); reads `0x1402e315a`–`0x1402e3548` | Prototype is structurally complete. But **volume is `XMM3`** (it is argument 4), every other float is on the stack, and the last two slots are not set by every caller | A declaration putting `volume` in `XMM0` (wrong position) makes the function read XMM3 from a caller scratch value; pitch/pan/fade are then read from stack slots the caller never wrote |
| `0x1401cbb30` | `Gui_BuildAmmoPurchasePanel` (0x765) | `undefined Gui_BuildAmmoPurchasePanel(void)` — **no parameters** | RCX=parent GUI/body; RDX=`Vec2*` screen position in pixels. Two args, no stack | `0x1401fbb9f` (`supplyRoom`: RCX=`RDI`, RDX=`&{800.0,650.0}`); decompile confirms `(longlong *parent, float *pos)`, position divided by 7 | **Both arguments**; Ghidra says `void` | RCX/RDX are whatever the caller had live: wrong parent (or null) and a garbage position pointer. Usually a crash inside `GUI::GUI_DefaultConstructor` / `attach`, or an orphan panel |
| `0x1401cc2a0` | `Gui_BuildBuyAmmoPanel` (0xa2c) | `void(char* context, char* background, Vec2* screenPosition, void* parentGui, float scale, Vec2* textAnchor, int stageIncrement)` | RCX=context/ammo name; RDX=background sprite; R8=`Vec2*` screenPosition (px); R9=parent GUI; `[rsp+0x20]`=float scale; `[0x28]`=`Vec2*` textAnchor; `[0x30]`=int stageIncrement | `0x1401f9cf5` (`supplyRoom`: `[0x20]`=XMM6, `[0x28]`=`&[rsp+0x68]`, `[0x30]`=R14D, R9=RDI, R8=`&[rsp+0x60]`); 16 more supplyRoom sites `0x1401f9d58`–`0x1401fa402`; decompile parameter list agrees | None hidden; the three stack args are correct. Risk is only that a re-declaration stops after the 4 register args | Scale becomes 1.0 or garbage, text anchor a stale pointer, stage increment garbage; row text lands somewhere else and the panel stage is wrong |
| `0x1401d1740` | `Gui_BuildAmmoPurchaseWindow` (0x1db5) | `void(char* ammoName)` — **one parameter** | RCX=`char*` ammo name; `XMM1`=float x; `XMM2`=float y. Three args, no stack reads found | `0x140137119` (`GUI_ClickFunc`: RCX=`EscadraName_GetBuffer` result, `XMM1=0.0`, `XMM2=0.0`); prologue `0x1401d17a3`–`0x1401d17ae` saves XMM11=XMM2, XMM8=XMM1 | **The two floats** | An anchor of `(XMM1,XMM2)` read from caller scratch: the purchase window is offset by an arbitrary amount, or the name is fine but the panel is off-screen |
| `0x140166420` | `Gui_Draw` (0xedf) | `void(GUI* body, float value)` | RCX=`body`; `XMM1`=value. Two args, no stack | `0x14016640c` (`Gauge_Draw` tail `JMP`, RCX=RDI, XMM1=XMM9); vtable data refs `0x14007f9f8`, `0x140361110`, … | None | Nothing |
| `0x1402743b0` | `setMissionBackground?` (0x1437) | `undefined setMissionBackground?(void)` | No incoming argument is read before being overwritten in the prologue (`0x1402743b0`–`0x14027442f`); all 10 code call sites set no argument registers | `0x1401b350f` (`ramConsequences?`), `0x1401e4a01` (`GUI_initializeFleetMapGui`), `0x140201d68`, `0x140252044`, … | None observed; **body not exhaustively scanned** | Unknown only if a deep path reads a register saved before a call (not seen) |
| `0x1401e2300` | `GUI_initializeFleetMapGui` (0x2785) | `undefined GUI_initializeFleetMapGui(void)` | No incoming argument read; prologue `0x1401e2300`–`0x1401e235b` only saves RBX/RSI/RDI and frames `RBP`; callers set nothing | `0x1400af701` (`mainDialogWithChoices`), `0x1402b3d6a`; 0x2785 body **not decompiled** | None observed | Unknown only in unscanned paths |
| `0x1401bc500` | `Gui_ApplyMissionShipMapMode` (0xff) | `undefined Gui_ApplyMissionShipMapMode(void)` | No arguments; full body `0x1401bc500`–`0x1401bc5ff` read. Finds `"MAPMODE_MISSION_SHIP"` elements (`0x14035b440`), sets the first sprite's `+0x114=1`, calls `Gui_SetSpriteAnimation(*(GUI**)(element+0xbd8), "button_03_on", 1, 0, 0.0)` at `0x1401bc587`, then `element+0xc7d=0` | `0x1401bc587` target call; string `0x14035b440` = `MAPMODE_MISSION_SHIP` | None | Nothing |

## How to call

### General skeleton (any of these functions)

```asm
; caller already has 0x20 shadow bytes at [rsp+0..0x1f]
; and is 16-byte aligned at the call
mov   rcx, <arg1>            ; or movss xmm0, <arg1 float>
mov   rdx, <arg2>            ; or movss xmm1, <arg2 float>
mov   r8,  <arg3>            ; or movss xmm2, <arg3 float>
mov   r9,  <arg4>            ; or movss xmm3, <arg4 float>
movss dword ptr [rsp+0x20], <arg5>
mov   qword ptr [rsp+0x28], <arg6>
...
call  <target>
```

`float` arguments that are 5th or later are written with `MOVSS` into the low half of the
8-byte slot. A pointer argument of the same position is a full `MOV qword ptr [...]`.

### `Body_ConfigureGuiShell` (`0x14016a350`, vtable `+0x2c0`) - 12 arguments

This is the one that produced the HGBB crash. The correct shape is the 12-argument order in
`native-gui.md`: **x, y before width, height**.

```asm
; RCX = Body* (the new GUI)
; RDX = identifier string          -> +0xa40
; XMM2 = x                         -> +0x128
; XMM3 = y                         -> +0x12c
movss dword ptr [rsp+0x20], width        ; -> CreateShell extentX
movss dword ptr [rsp+0x28], height       ; -> CreateShell extentY
mov   qword ptr [rsp+0x30], text         ; -> +0xca8, may be NULL
mov   qword ptr [rsp+0x38], background   ; -> +0xab8
mov   qword ptr [rsp+0x40], focusBg      ; -> +0xad8
mov   qword ptr [rsp+0x48], useBg        ; -> +0xaf8
mov   qword ptr [rsp+0x50], font         ; -> +0xd88
movss dword ptr [rsp+0x58], fontScale    ; -> +0xda8
call  qword ptr [rax+0x2c0]
```

Minimum safe argument count: **12**. Total stack-argument footprint: **0x40 bytes**
(8 slots from `[rsp+0x20]` to `[rsp+0x58]`), plus the mandatory 0x20 shadow space.

Calibration with real call sites:

* `0x1401cc39c` (`Gui_BuildBuyAmmoPanel`): `XMM2=XMM3=0`, width=height=`1.0f`
  (`0x1403524d8`), text/bg/focus/use/font/scale all set. This is a 1×1 panel.
* `0x1401cc56c` (same function, the `SUPPLIES_AMMO_ICON` tooltip child): `XMM2=XMM3=0`,
  slot 5 = `85.0f` (`0x140372380`), slot 6 = `140.0f` (`0x14035486c`). Because
  `CreateShell` turns slot 5 into `extentX` (horizontal) and slot 6 into `extentY`
  (`0x14004ee62`/`0x14004ee7f`), the native tooltip shell is **85 wide × 140 tall**.
  The hover note's "width 140 / height 85" is reversed relative to the code; the plate at
  `0x1401cc2a0` in this database already says 85 wide by 140 tall. Reconcile before
  changing any CCU tooltip size.
* `0x140202f08` (`Gui_CreateStdChild`): `XMM2=XMM7`, `XMM3=XMM6` (its own x/y), width =
  height = `5.0f` (`0x140352810`), text `"sprite_unset"`, bg `"gui_std"`, focus
  `"gui_std_focus"`, use `"gui_std_click"`, font `"flash_large_shadow"`, scale `1.0f`.

**Why the 14-slot experiment crashed at `0x14016a463` with `RSI=18.0f`.** The 14-slot
declaration added two pointer arguments at positions 3 and 4. Under the positional ABI
those do *not* go on the stack: they take `R8`/`R9`, and the callee never reads them. But
they push the four floats to positions 5-8, i.e. stack slots 1-4. So stack slot 4 - which
the body reads as the **background pointer** at `0x14016a392` (`[RSP+0x108]`) - received
the 4th float, which in the experiment was position Y = `18.0f`. That is exactly the
recorded `RSI = 0x41900000`. The 12-slot order is the only one that puts text at slot 3 and
background at slot 4.

**Do not call it from a Patchy callback.** Patchy's register-save frame moves `RSP`, so the
callee's `[RSP+0xf0]`-style reads land on Patchy's saved registers instead of the caller's
argument area. Use one of:

1. Direct field writes (`+0xa40`, `+0xab8`, `+0xad8`, `+0xaf8`, `+0xd88`, `+0xda8`,
   `+0x128`, `+0x12c`, then `CreateShell`'s equivalent geometry or `Gui_DrawScaledShape`);
2. `Gui_CreateStdChild` if a 5×5 standard child is acceptable;
3. a native assembly stub that owns the whole 12-slot frame.

If you take route 1, these are the writes the initializer makes (all `[code]`, addresses in
the body):

| field | value / source | address |
|---|---|---|
| `+0x1c0` | `0x8000000000000` | `0x14016a3e5` |
| `+0x91d` (word) | `0` (clears `scalable` and `+0x91e`) | `0x14016a3f6` |
| `+0x91c` | `1` (`gui`) | `0x14016a3ff` |
| `+0xa14` | `1.0f` | `0x14016a406` |
| `+0xa34` | `1` (`helpIndex` / pick gate) | `0x14016a410` |
| `+0xa39`, `+0xa3c`, `+0x929` | `0` | `0x14016a41a`–`0x14016a428` |
| `+0x944`, `+0x1f0` | `0` | `0x14016a42f`, `0x14016a50f` |
| `+0xa40` | identifier (RDX) | `0x14016a44a` |
| `+0xab8` / `+0xad8` / `+0xaf8` | background / focus / use | `0x14016a46a`, `0x14016a48a`, `0x14016a4aa` |
| `+0xd88` | font | `0x14016a4ca` |
| `+0xda8` | font scale (f32) | `0x14016a4e2` |
| `+0xca8` | text, only when the pointer is non-NULL | `0x14016a4ef` |
| `+0x128` / `+0x12c` | x / y through `CreateShell` (`0x14004edf9`/`0x14004ee01`) | `0x14016a54b` |

### `Body_AddSprite` (`0x14001be50`) - 6 arguments

```asm
; RCX = Body*
; EDX = index/identifier stored to sprite+0x114
; R8  = animation resource name
; XMM3 = float stored to sprite+0xdc through Hud_MarkerSetTextFields 0x1402e21b0
;        (native callers pass -1.0f, 0xbf800000; 0 is skipped by the sprite path)
mov   byte ptr [rsp+0x20], 0     ; asFileName (bool) -> Sprite_SetAnimationName arg 3
mov   dword ptr [rsp+0x28], -1   ; insertion position; -1 appends
call  0x14001be50                ; returns Sprite* in RAX
```

Minimum safe argument count: **6**. Omitting the bool is the dangerous case: the 5-argument
call puts the insertion index into the bool slot, and the real index is read from caller
`[rsp+0x28]`, which is usually a stale stack value. `-1` means append; any other value
indexes into the body's sprite vector at `+0x8c0`.

### `Gui_CreateStdChild` (`0x140202e30`) - 4 arguments, zero stack

```asm
; RCX = parent Body/Gui
; RDX = child name (identifier)
; XMM2 = x
; XMM3 = y
call 0x140202e30
```

This is the safe high-level route for a strategic-map child: no stack arguments, so no
Patchy frame shift. It allocates `0xe70`, runs the `Gui` constructor, attaches through
vtable `+0x50`, builds a **5×5** control with `sprite_unset` text and `gui_std` family
backgrounds, calls the 12-argument initializer itself, then `GUI::Load` (`+0x88`) and
`resetGuiStrings` (`0x14015cc30`). Resize/move afterwards by writing `+0x218`/`+0x21c` and
the position fields; the function returns `void`.

### `Gfx_QuadRenderEx` (`0x140172aa0`) - 6 arguments

```asm
; RCX = GfxQuad*
; XMM1 = x, XMM2 = y, XMM3 = rotation (radians)
movss dword ptr [rsp+0x20], scaleX   ; halfWidth
movss dword ptr [rsp+0x28], scaleY   ; halfHeight
call  0x140172aa0
```

Two scales are **stack** arguments. `0.0` in Y is used by native box code to mean "match X"
(`calling-guide.md`); the function itself does not special-case it, the caller does.

### Shop chain

* `Gui_BuildAmmoPurchasePanel(parent, &pos)` - 2 args, `pos` in **screen pixels**; the
  function divides by 7 and builds `AMMO_BUY_PNL`. Call it once per supplies-room build
  (`supplyRoom` calls it at `0x1401fbb9f` with `(800, 650)`).
* `Gui_BuildBuyAmmoPanel(context, background, &screenPos, parent, scale, &textAnchor,
  stageIncrement)` - 7 args, last three on the stack. `scale` is the depth/`Body.z`
  (`1.8` shells, `1.4` rockets in the native shelf), `stageIncrement` is added to the
  parent's stage at the end.
* `Gui_BuildAmmoPurchaseWindow(name, x, y)` - 3 args; `GUI_ClickFunc` calls it with zeros.
* `Gui_Draw(body, value)` - 2 args, a draw virtual; `value` is the gauge fill.

### `Gfx_DrawCircleClipped` (`0x140244b00`) - 9 arguments

```asm
; RCX = Vec2* centre, XMM1 = radius, R8D = ARGB, R9B = apply-zoom flag
mov   byte  ptr [rsp+0x20], 0        ; flag (0 in both read call sites)
mov   dword ptr [rsp+0x28], 3        ; int, 3 in both read call sites
mov   dword ptr [rsp+0x30], 1        ; int, 1 or 2
mov   qword ptr [rsp+0x38], clipA    ; Vec2* bound
mov   qword ptr [rsp+0x40], clipB    ; Vec2* bound
call  0x140244b00
```

Both read call sites initialise the two `Vec2` bounds to `+FLT_MAX` / `-FLT_MAX`
(`0x7f7fffff` / `0xff7fffff`) and pass their addresses; the body dereferences both at
`0x140244cd2` and `0x140244cf1` without a null check, so a `NULL` bound faults. Which of the
two slots is min and which is max was not confirmed. This is the function behind map
labels/markers (`displayLables`, `Hud_DrawTargetDistanceLabel`), so it is directly relevant
to map overlays.

## Cases that break a mod (ranked)

1. **`Body_ConfigureGuiShell` `0x14016a350`** - both failure modes: Ghidra's float order is
   wrong (size↔position swap), and every stack slot shifts when called from a Patchy
   callback. Highest-impact because it is the initializer behind most panels, including
   every shop control.
2. **`Gfx_QuadRenderEx` `0x140172aa0`** - every map overlay quad goes through it. The two
   scales are stack args; a 5-argument or register-only declaration silently reads a stale
   `halfHeight`, and if that caller slot changes between frames the quad's height changes
   with it [guess]. It is at least a silent geometry error, not a crash.
3. **`Gui_BuildAmmoPurchasePanel` `0x1401cbb30`** - Ghidra says `void(void)`. A mod that
   trusts it calls with a live RCX/RDX and either crashes in the GUI constructor or builds
   an orphan panel at a garbage position.
4. **`Body_AddSprite` `0x14001be50`** - the `bool asFileName` stack slot is easy to drop;
   the insertion index then comes from uninitialised stack and can corrupt the sprite
   vector at `+0x8c0`. Also note the decompiled call shape omits both stack args.
5. **`Gui_SetSpriteAnimation` `0x140052a10`** - Ghidra hides the name pointer in RDX and
   invents an `XMM1` float. Map-mode code uses it (`button_03_on`, index 1) to swap
   animations; a wrong declaration gives a garbage resource pointer to
   `Sprite_SetAnimationName` and can blank or crash the element.
6. **`Gfx_DrawCircleClipped` `0x140244b00`** - no parameter storage at all in Ghidra.
   Used by map labels and target-distance readouts; wrong colour/flag/clip pointers make
   the circle vanish or draw unclipped across the map.
7. **`Gui_BuildBuyAmmoPanel` `0x1401cc2a0`** - prototype is correct, but it is the easiest
   place to forget the last three stack arguments when copying the 4-register prefix. The
   panel then uses the wrong scale, anchor and stage.
8. **`playSFXSound` `0x1402e30e0`** - `volume` is argument 4 (`XMM3`); pitch, fade,
   pitch-scale, falloff, pan are stack args. A wrong declaration produces silent or
   full-volume UI sounds, and the last two slots are not set by every native caller, so
   treat them as optional-zero.
9. **`Gui_BuildAmmoPurchaseWindow` `0x1401d1740`** - Ghidra shows one argument; the two
   anchor floats default to whatever is in `XMM1/XMM2`. Called from `GUI_ClickFunc` with zeros,
   so a mod calling it from its own click handler with dirty XMM registers moves the window.
10. **`Gui_ShowCursorTooltip` `0x1401c5b40`** - not an argument-count bug but an ownership
    bug: the three `EscadraName*` are tidied/freed at `0x1401c5ec4`. Passing borrowed
    strings is a use-after-free/crash. Also relevant to the HGBB tooltip work.

## Confirmed / uncertain

Confirmed `[code]`:

* The 12-slot frame of `Body_ConfigureGuiShell`, including x/y in `XMM2`/`XMM3` and
  width/height at `[rsp+0x20]`/`[rsp+0x28]`, from four independent call sites and the
  callee's reads. The `RSI = 18.0f` crash is fully explained by the 14-slot order.
* `Gui_BuildAmmoPurchasePanel` takes `(parent, Vec2* pos)`; Ghidra's `void` signature is
  wrong. Position is in pixels and divided by 7.
* `Gui_BuildAmmoPurchaseWindow` reads `XMM1`/`XMM2`; `Gui_SetSpriteAnimation` reads RDX as
  the animation name; `Body_AddSprite` has a bool at `[rsp+0x20]` and an index at
  `[rsp+0x28]`.
* `Gfx_QuadRenderEx` takes `scaleX`/`scaleY` on the stack; `Gfx_DrawCircleClipped` has nine
  slots with no Ghidra storage.
* `Gui_ShowCursorTooltip` tidies (destroys) its three string arguments.
* `Gui_ApplyMissionShipMapMode` and `GUI_initializeFleetMapGui` take no arguments; the former
  operates on `MAPMODE_MISSION_SHIP` elements and sets `button_03_on` on sprite index 1.

Uncertain / not read:

* `setMissionBackground?` (`0x1402743b0`, 0x1437) - prologue and callers show no arguments,
  but the body was not exhaustively scanned.
* `GUI_initializeFleetMapGui` (`0x1401e2300`, 0x2785) - body not decompiled or fully
  disassembled; only the prologue proves no early argument read.
* `Gui_BuildAmmoPurchaseWindow`'s two floats are assumed to be an anchor (called with 0,0);
  their use deeper in the 0x1db5 body was not traced.
* `Gfx_DrawCircleClipped` slot meanings (two ints, byte flags) are inferred from the values
  passed at two sites, not from named fields.
* The native tooltip is **85 wide × 140 tall** per the slots and `CreateShell`; the hover
  note says 140 × 85. Code evidence is unambiguous, but the in-game visual was not
  re-measured here. Treat the note as needing correction, not the code.

## Rename and improvement suggestions

Recorded only; nothing was applied.

| address | current | suggestion | evidence |
|---|---|---|---|
| `0x14016a350` | `Body_ConfigureGuiShell` | fix the parameter list to `(body, identifier, x, y, width, height, text, background, focusBackground, useBackground, font, fontScale)`; `slotType` is a float | `0x14016a38a`–`0x14016a4d9`, `0x14016a52a`–`0x14016a54b`; four call sites |
| `0x140052a10` | `Gui_SetSpriteAnimation` | `(GUI*, char* animationName, int spriteIndex, bool asFileName, float value)` | body `0x140052a2a`–`0x140052a68`; sites `0x1401bc587`, `0x14014f2f1` |
| `0x14001be50` | `Body_AddSprite` | already named in the current program (was `SetBackground?`); keep the bool and insert position in the prototype | body `0x14001bea0`–`0x14001bf49`; `Sprite_SetAnimationName` at `0x1402e2030` |
| `0x14001c300` | `handleBodyMesh?` | `Body_BuildEllipseMesh`; type `XMM2/XMM3` as `float` | `0x14005209f`, `0x14004ee7f` |
| `0x1401cbb30` | `Gui_BuildAmmoPurchasePanel` | add `(longlong* parent, float* screenPositionPx)` | `0x1401fbb9f`; decompile |
| `0x1401d1740` | `Gui_BuildAmmoPurchaseWindow` | add `(char* ammoName, float x, float y)` | `0x140137119`; prologue `0x1401d17a3` |
| `0x140202e30` | `Gui_CreateStdChild` | name the floats `x`/`y`; document the 5×5 defaults and that it wraps the 12-arg initializer | `0x140202e55`–`0x140202f1d` |
| `0x140244b00` | `Gfx_DrawCircleClipped` | give all nine parameters storage: `(Vec2* centre, float radius, uint argb, bool zoomRadius, bool flag, int a, int b, Vec2* clipA, Vec2* clipB)` | `0x14010b410`, `0x140249e3b` |
| `0x1401bc500` | `Gui_ApplyMissionShipMapMode` | plate: operates on `MAPMODE_MISSION_SHIP` (`0x14035b440`), sprite index 1 → `button_03_on` | body `0x1401bc500`–`0x1401bc5ff` |
| doc | `docs/findings/engine/gui-shell-initializer-frame.md` | its "16 declared slots" / "neither 14 nor 12 reproduces the stack order" is an artifact of assuming separate integer/float register files; the 12-slot order is correct and reproduces the crash | this note, "How to call" |
| doc | `docs/findings/engine/supplies-room-hover-tooltip.md` | native `SUPPLIES_AMMO_ICON` is 85 wide × 140 tall, not 140 × 85 | `0x1401cc540`–`0x1401cc556`; `CreateShell` `0x14004ee62` |
| doc | both | decompiled `vfTable[0xb].destructor_` is vtable `+0x2c0` = this initializer, not a destructor | `0x1401cbbe2`, `0x140202f08` |

## Remaining questions

* Does `setMissionBackground?` read any argument in a cold path? The 0x1437 body was not
  fully scanned.
* Does `GUI_initializeFleetMapGui` (0x2785) have any hidden register argument in a branch the
  prologue does not touch? Not read.
* What exactly do `Gui_BuildAmmoPurchaseWindow`'s two floats control (anchor, scale, or
  offset) and are they inherited from the clicked item's position?
* Should `Gfx_DrawCircleClipped`'s two int slots be named as segment count and step? Only
  two call sites were read.
* Are `playSFXSound`'s `pan` and final byte truly optional, or do the native callers rely
  on zeroed stack slots from their own frames?
* Does the strategic-map render pass call any of these through a *different* function
  pointer signature than the direct call sites (vtable slot reuse), which would change the
  argument count again? Only `Gui_Draw` and the initializer were seen through
  vtables here.

## `CopyString` requires an explicit count

`CopyString` (`0x1400056e0`) is `EscadraName * CopyString(EscadraName *dst, char *src,
ulonglong count)`: length is the third argument, not an implicit `strlen`. A plain C-string
assignment must call `EscadraName_AssignFromCStr` (`0x140015390`, resets the name to SSO
capacity and passes `strlen`); a two-argument `CopyString` call leaves `r8` stale, which either
writes a wrong-length string or throws `stringTooLongError` (`0xe06d7363`).
