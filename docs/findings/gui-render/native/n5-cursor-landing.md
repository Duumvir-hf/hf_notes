# Cursor over the M11 button, and the post-landing button (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date 2026-12-09,
round 2. Read-only.

CCU v0.3.61 re-submits the cursor with `Hud_DrawSpriteAt` when the pointer is over the M11
button; the cursor still slides under it. After the prelanding screen and back on the map,
the button disappeared (log `Highfleet_2026-12-09_13-05-10.log`, dumps #20/#25, button click
at 13:07:40).

Status: **complete for both questions**. Tags: `[code]` read in Ghidra, `[game]` from the
log, `[guess]`. Nothing in the program was modified. The shared Ghidra instance stayed on
`Highfleet.exe.unpacked.exe v1.163` (`get_current_program_info`, image base `140000000`).

## What was read

| address | function / data | method | result |
|---|---|---|---|
| `0x14030a6b0` | `VideoTask_RenderMapScene` (0x3FB4 B) | instruction windows | the whole map frame order, the marker band, the abort test, M11, loop 2 |
| `0x14030cea6` | marker band start (inside the map scene) | window | layers `0x3c..0x45`, gated on static byte `0x1403bd0a1 = 1` |
| `0x14030d2e2` | `Body_UpdateRenderTransform` call in the band | window | per-record transform refresh before each marker draw |
| `0x14030d54e` / `0x14030d55e` | `Hud_DrawChildMarkerFiltered` / `Hud_DrawQueuedSprite` calls | window | the type-2 sprite draw (the cursor's own draw) |
| `0x14030d9b5` / `0x14030dae4` / `0x14030de15` | `MAPMODE_FLEET` re-draw / M11 / loop 2 | window | order and the loop-2 resume index |
| `0x1402e0bd0` | `Hud_DrawSpriteAt` (0x111 B) | decompile + full disassembly | the real argument mapping into `Sprite_PrepareRenderQuad` |
| `0x1402e02c0` | `Sprite_PrepareRenderQuad` | decompile | parameter meaning (sprite, out, body, unused, screen pos, angle, matrix, scale pair, scale, alpha, colour, slot flag, snap) |
| `0x1402e0a20` | `Hud_DrawChildMarkerFiltered` | decompile + disassembly | the exact reference call for a cursor sprite, colour and slot flag |
| `0x1402e0cf0` | `Hud_DrawQueuedSprite` | decompile | submits the prepared descriptor through `HGE` vtable `+0x2e0` |
| `0x1402e11f0` | `Hud_MarkerType2Render` | decompile + disassembly | the loop-2 sprite draw, same call shape |
| `0x1402e1140` / `0x1402e1190` | type-1 / type-4 marker renders | decompile | not the sprite |
| `0x14004dd50` | `Body_UpdateRenderTransform` | decompile | what `+0x95c/+0x964/+0x96c/+0x970/+0x980/+0x988/+0x98c` hold |
| `0x14002d7b0` | `Body_UpdateHudMarkers` | decompile | layer formula, the sprite markers, the `+0x8b8`/`+0x8f4` special list |
| `0x140049570` | `Body_InitDefaultFields` | disassembly | `+0x8b8` starts at 0; only the creature-sprite setters write it |
| `0x1401c5b40` | `Gui_ShowCursorTooltip` | decompile | the cursor body: name "cursor", stage `0x45`, one sprite in `+0x8c0` |
| `0x14001be50` | `Body_AddSprite` | decompile | appends a `Sprite` to `+0x8c0/+0x8c8/+0x8d0` |
| `0x140242c10` | `Gui_RemoveCursorTexture` | decompile | cursor tooltip texture list, not the body |
| `0x1401a9420` | `Gui_DestroyElementsByName` | xref scan over `GUI_ClickFunc` | prefix destroy; the only `PRELANDING` call is the CANCEL branch |
| `0x1401356ab` | `GUI_ClickFunc` PRELANDING_CANCEL branch | window | destroy `PRELANDING` + arm a stage-`0x45` blackout |
| `0x1401355be`..`0x140135693` | `GUI_ClickFunc` PRELANDING_OK branch | window | card flags, then `LoadCity?(player)` |
| `0x140263540` | `LoadCity?` | decompile | sets `CURRENT_LOCATION`, calls `Scene_RequestLevelLoad` |
| `0x140040440`..`0x140040496` | `creatureLogic` prelanding branch | window | build guard `+0x461 == 0 && +0x368 == 0` and the city flag `+0x2ec` |
| `0x140040e76` | `creatureLogic` landing-transition branch | window | `Gui_BlackoutOverlay_BeginClear` (fade out, object stays) |
| `0x1402130b0` / `0x140213fc0` | `Gui_BlackoutOverlay_BeginClear` / `_BeginOpaque` | decompile | reuse the singleton, never touch its stage |
| `0x1401ca120` | `Gui_CreateBlackOverlay` | note 02 + xrefs | the stage is the creation argument |
| `0x1402ae06d`..`0x1402ae077` | level-script kill of `BLACK` | window | `[singleton]->vtable[+0x48]` = `Thunk_BodyKill` |
| `0x143a13b08` | `BLACK` singleton | xrefs | 5 readers; kill sites only in level scripts |
| `0x1403bd0a0` | static flags | `read_memory` | `01 01 01 01 00 00 00 00` (band and overlay switches are 1) |

Not decompiled: `Gui_RenderElementPass` `0x14014f370`, `GUI_initializeFleetMapGui` `0x1401e2300`,
`creatureLogic` `0x140033b90` and `GUI_ClickFunc` `0x14012f120` as whole bodies. Every claim about
them below comes from bounded instruction windows, as the blackboard requires.

## Who draws the cursor, and in which pass

### 1. The cursor is an ordinary GUI body with a stage-`0x45` marker

`Gui_ShowCursorTooltip` `0x1401c5b40` builds a new body on each call (it allocates a fresh
`Body` of 0xa40 bytes when the guard at `0x1401c5b7c` holds):

```text
name "cursor"   stage +0x8d8 = 0x45   gui = 1   scalable = 0   layer = 0
one background sprite: Body_AddSprite(body, 0, "<cursor art>", -1.0, 0, -1)
attach to Level_m_world (vtable +0x50), SetLink(0x1403c0d38, body)
```

`Body_AddSprite` `0x14001be50` appends one `Sprite` (0x1a8 bytes) to the body's sprite vector
`+0x8c0/+0x8c8/+0x8d0`. The GUI body's `+0x8b8` (the creature "mask" sprite) and `+0x8f4`
(`maskMesh`) stay **zero**.

### 2. GUI sprites are drawn by the marker band, not by P1

`Body_UpdateHudMarkers` `0x14002d7b0` (vtable `+0xb0`, per body, per frame) does two different
things:

| field | what it feeds |
|---|---|
| every sprite in `+0x8c0` with `sprite+0x128 != 0` | a **type-2** marker record in the per-layer table `g_pHudMarkerTable` `0x143faa680` (40000 records of 0x18 per layer) |
| a GUI node (`code & 0x4000f == 0x4000f` and a second object pointer non-zero) | a **type-4** marker |
| `mask (+0x8b8) != 0` **or** `maskMesh (+0x8f4) != 0` | the body itself into the special list `0x143a51280` (count `0x143a51154`, cap 1000) |
| `focusable` | the per-layer focus list `0x143a531c0` |

The layer of a sprite marker is

```text
layer = clamp(stage + 4*floor(body+0x9b8) + sprite+0x114, 0, 0x45)
```

so the cursor (stage `0x45`, sprite offset 0) lands in layer **`0x45`**, the last one.

`Body_InitDefaultFields` `0x140049570` does `XOR EBP,EBP` at `0x1400495a5`, then
`+0x8b8 = RBP` at `0x1400495c3`. The only writers of `+0x8b8` are `Body_SetCreatureSprite`
`0x140052021`, `Body_DeserializeHeaderProperty` `0x14002552e` and `Body_DeepCopyFields` `0x140017ed4`. A GUI
cursor therefore never enters the special list, and the P1 pass never touches it:

```text
P1  0x14030b9c0..0x14030bb0e
  for each body in 0x143a51280 / count 0x143a51154
    Body_UpdateRenderTransform(body)          0x14030ba36
    sprite = *(u64*)(body + 0x8b8)            0x14030ba3e
    if sprite != 0:  Hud_DrawSpriteAt(...)    0x14030baa8
    else if body+0x8f4 != 0: mesh draw        0x14030bafc
```

`+0x8b8` there is the **creature** sprite, which is why `Creature_DrawParts` and
`Cloud_DrawSprites` are the other `Hud_DrawSpriteAt` callers. This is the origin of CCU's
mistake (§ next).

### 3. The real frame order

```text
VideoTask_RenderMapScene 0x14030a6b0
  P1 creature sprites                       0x14030b9c0
  high-zoom sky layers                      0x14030bc4a
  marker band, layers 0x28..0x3b            0x14030c3e1
  marker band, layers 0x3c..0x45            0x14030cea6   <-- the cursor's sprite (layer 0x45)
      layer loop from EDI = 0x3c           0x14030cea6
      abort test (ESC shade, QUIT_BLACK)   0x14030d299..0x14030d2cf -> 0x14030dab5 (M11)
      Body_UpdateRenderTransform           0x14030d2e2
      type-4 marker                        0x14030d512
      Hud_DrawChildMarkerFiltered          0x14030d54e   <-- sprite: Sprite_PrepareRenderQuad
      Hud_DrawQueuedSprite                 0x14030d55e   <-- HGE vtable +0x2e0
      type-1 marker                        0x14030d56a
  map post (ShaderMapPostProcessing)       0x14030d98b..0x14030d9b0
  MAPMODE_FLEET composite re-drawn         0x14030d9b5
  M11 flush                                0x14030dae4   <-- CCU draws the button here
  screen shade (ESC)                       0x14030db31
  stage loop 2 (only the aborted layers)   0x14030de15   <-- re-draws the cursor under ESC
```

The band is switched on by a static byte: at `0x14030ce3a` the code tests `0x1403bd0a1` and
jumps to `0x14030daed` when it is 0 — that target is the instruction **after** the M11 flush
call (`0x14030dae4 CALL 0x140083b50`), i.e. a zero there skips the whole sprite band, the map
post, the `MAPMODE_FLEET` re-draw and the flush. The image has `0x1403bd0a0 = 01 01 01 01`, so
the band runs. The same block calls
`FindGuiElement("PRELANDING_MINIFIG")` at `0x14030ce24` and keeps the answer in `BL` (stored
at `[RSP+0x70]`, reloaded each layer). Its only use in the frame is a layer-`0x3d` tweak:
`TEST BL,BL` at `0x14030cfb1` skips a call to the engine setter `0x140098d40` while the
prelanding minifig exists. So the game itself knows the prelanding screen from the element
registry — and the band, the post and M11 still run for it.

Loop 2 resumes at the layer where loop 1 aborted (`MOV EBX,EDI` at `0x14030de15`,
`CMP EDI,0x46` at `0x14030de1b`): with no abort, `EDI == 0x46` and loop 2 draws nothing. With
the ESC shade, loop 1 aborts at `QUIT_BLACK` (stage `0x45`), and loop 2 re-draws layer `0x45`
from the record after the shade — including the cursor's type-2 marker at `0x14030df5c`. That
is the only frame in which the cursor is drawn *after* M11, and it is also the frame in which
`OVERLAY_LIVE` is false, so CCU does not re-submit there anyway.

### 4. Consequences

* **M11 is after the game's cursor draw.** `Hud_DrawSpriteAt` at M11 is the right seam if the
  cursor must be above an M11 sprite; a re-submit is not overwritten by the band.
* **The `MAPMODE_FLEET` plate is also after the cursor** (`0x14030d9b5`), so the plate alone
  already hides the cursor where its art is opaque, before CCU draws anything at M11.
* The cursor is drawn *inside* the map post (band is before `0x14030d9b0`), which is why its
  brightness follows the map and CCU's M11 button does not. Re-submit cannot reproduce that;
  the art is white with the sprite's own colour, so the difference is only the post's
  brightness/contrast.

## `Hud_DrawSpriteAt` argument truth

### 1. The native call at `0x14030ba36`..`0x14030baa8` (P1)

```text
14030ba3b  MOV  R10,[RBX]              ; body
14030ba3e  MOV  R11,[R10+0x8b8]        ; sprite (creature mask)
14030ba4a  LEA  RAX,[R10+0x980]        ; scale pair
14030ba51  LEA  RCX,[R10+0x970]        ; matrix
14030ba58  LEA  R9, [R10+0x95c]        ; 4th register arg
14030ba5f  LEA  R8, [R10+0x964]        ; 3rd register arg
14030ba66  MOV  byte [RSP+0x48],1      ; 10th arg
14030ba6b  MOVSS XMM0,[R10+0x98c]      ; alpha
14030ba74  MOVSS [RSP+0x40],XMM0       ; 9th arg
14030ba7a  MOVSS XMM1,[R10+0x988]      ; scale
14030ba83  MOVSS [RSP+0x38],XMM1       ; 8th arg
14030ba89  MOV  [RSP+0x30],RAX         ; 7th arg = +0x980
14030ba8e  MOV  [RSP+0x28],RCX         ; 6th arg = +0x970
14030ba93  MOVSS XMM0,[R10+0x96c]      ; angle
14030ba9c  MOVSS [RSP+0x20],XMM0       ; 5th arg
14030baa2  MOV  RDX,R10                ; 2nd arg = body
14030baa5  MOV  RCX,R11                ; 1st arg = sprite
14030baa8  CALL 0x1402e0bd0
```

Win64 order: `RCX, RDX, R8, R9`, then `[RSP+0x20 .. 0x48]`. So the native signature is

```text
Hud_DrawSpriteAt(sprite, body, body+0x964, body+0x95c, angle, matrix, scale_pair,
                 scale, alpha, slot_flag)
```

### 2. What it forwards

`Hud_DrawSpriteAt` `0x1402e0bd0` is a wrapper over `Sprite_PrepareRenderQuad`:

```text
1402e0c55  MOV  [RSP+0x20],R9     ; callee arg5  = caller's 4th arg  = body+0x95c
1402e0c5a  MOV  R9,R8             ; callee arg4  = caller's 3rd arg  = body+0x964
1402e0c5d  MOV  R8,RDX            ; callee arg3  = caller's 2nd arg  = body
1402e0c60  LEA  RDX,[RSP+0x70]    ; callee arg2  = &out (0x28-byte item)
1402e0c23  MOV  [RSP+0x50],R10    ; callee arg11 = sprite + 0x118 (RGB colour)
1402e0c37  MOVSS [RSP+0x40],XMM1  ; callee arg9  = caller's 8th arg (scale)
1402e0c28  MOVSS [RSP+0x48],XMM0  ; callee arg10 = caller's 9th arg (alpha)
1402e0bea  MOV  byte [RSP+0x60],1 ; callee arg13 = 1 (snap)
```

`Sprite_PrepareRenderQuad` `0x1402e02c0` (decompiled) is

```text
Sprite_PrepareRenderQuad(Sprite *sprite, void *out, Body *body, void *unused,
                         Vec2 *screenPos, float angle, float *matrix, float *scalePair,
                         float scale, float alpha, float *rgb, char slotFlag, char snap)
```

and `param_4` (the `body+0x964` pointer) is **never read**. The position actually used is
`param_5`, i.e. `body+0x95c`, the *projected* screen point written by
`Body_UpdateRenderTransform` (`+0x964` is the pre-projection transformed position, `+0x95c` the
projected copy — confirmed in the decompile of `0x14004dd50`).

### 3. CCU's declaration is correct

```rust
fn(usize, usize, usize, usize, f32, usize, usize, f32, f32, u8)
//   sprite body  +0x964  +0x95c angle matrix +0x970 +0x988 +0x98c slot
```

matches the native order one for one, including the two position pointers and the two floats
after the two pointers. v0.3.61 also passes `body + CURSOR_RENDER_POS (0x964)` third and
`body + CURSOR_PROJECTED_POS (0x95c)` fourth, which is the native order. The argument truth is
therefore **not** the bug.

### 4. The bug: the sprite pointer

CCU reads `CURSOR_SPRITE = 0x8b8`. That is the creature mask / `maskMesh` companion, zero on
every GUI body (`Body_InitDefaultFields` above). `redraw_cursor_over_button` then hits

```rust
if !plausible(sprite) ... { return; }
```

`plausible(0)` is false (`shared/native.rs:196`, range `0x10000..0x7fff_ffff_0000`), so the
re-submit returns before drawing. The cursor is never put back on top; the M11 button and the
`MAPMODE_FLEET` plate stay above the cursor's band draw.

The sprite that is actually drawn is

```text
sprite = (*(u64**)(body + 0x8c0))[marker->index]     // index 0 for the cursor
```

as both `Hud_DrawChildMarkerFiltered` `0x1402e0a20` (`MOV lVar1,[owner+0x8c0]`, index at
`marker+0x10`) and `Hud_MarkerType2Render` `0x1402e11f0` (`MOV RCX,[RAX+0x8c0]`,
`MOV RCX,[RCX+RDX*8]`) do.

The rest of the reference call, from `Hud_DrawChildMarkerFiltered`:

```text
Sprite_PrepareRenderQuad(sprite, &desc, owner, owner+0x964, owner+0x95c,
                         owner+0x96c, owner+0x970, &{marker->scale*owner+0x980,
                                                 marker->scale*owner+0x984},
                         owner+0x988, owner+0x98c, sprite+0x118,
                         *(char*)(owner+0x928) == 0, 1)
```

For the cursor `marker->scale` is exactly 1.0: `Body_UpdateHudMarkers` writes
`1.0 - 0.05*stageDelta` and the cursor's single sprite offset gives `stageDelta = 0`. So
passing `body+0x980` directly is exact. Two details CCU does not reproduce:

* `slotFlag` should be `*(u8*)(body + 0x928) == 0`; CCU hard-codes `1`. For the cursor
  `+0x928` is normally 0, so this is currently harmless, but it is not the native value.
* The band also writes the sprite's draw colour (`sprite+0x48` and every corner record `+8`)
  from the loop's colour argument *before* preparing the quad. Because the band already drew
  the cursor earlier in the same frame, the sprite is left with that colour and the M11
  re-submit reads the same `sprite+0x118`, so colour matches without extra work.

## The post-landing state and the gate

### 1. What the prelanding screen is, in dumps

Log `Highfleet_2026-12-09_13-05-10.log`, all dumps at click time:

| dump | time | elements | `BLACK` | `PRELANDING_*` | what it is |
|---|---|---|---|---|---|
| `#19` | 13:07:18 | 219 | – | – | map, `MAPMODE_LAND` clicked |
| `#20` | 13:07:20 | 228 | yes | TXT, OK, MINIFIG_NUMBER + 5 unnamed | prelanding panel up |
| `#21` | 13:07:22 | 220 | **yes** | none | **map + BLACK only** |
| `#22` | 13:07:24 | 228 | yes | TXT, OK, … | panel rebuilt |
| `#23` | 13:07:25 | 220 | **yes** | none | map + BLACK, `MAP_MAP` clicked |
| `#24` | 13:07:29 | 220 | **yes** | none | map + BLACK, LAND clicked |
| `#25` | 13:07:30 | 228 | yes | TXT, OK, … | `PRELANDING_OK` clicked |
| `#26` | 13:07:36 | 225 | – | – | map, no cover (panel shaken `(-3,+8)`) |
| `#27` | 13:07:39 | 4 | – | – | landed city (`LANDMODE_EXIT`, `HOUSE_SUPPLIES`) |
| `#28` | 13:07:44 | 230 | – | – | map + ESC menu |

Two facts come straight out of this table:

1. **The stage-`0x44` `BLACK` outlives the prelanding text.** `#21/#23/#24` have the cover and
   the map but no `PRELANDING_*`; the player was clicking the map (`#23` is a `MAP_MAP` click),
   so the cover was alive but not visible (opacity 0). That is exactly the state CCU's
   `black != 0 && stage == 0x44` fallback treats as "the landing screen is up".
2. After `PRELANDING_OK` (`#25`) the panel *and* the cover are gone by `#26`; the map returns
   with its shake, and the overlay draws again (the `CCU: map overlay button clicked` lines at
   13:07:40). So the post-OK state is not itself sticky — the sticky state is the dismissed
   panel before OK, or any path that fades the cover instead of destroying it.

### 2. Which native code destroys what

| step | code | effect |
|---|---|---|
| build | `creatureLogic` `0x140040491` -> `Landing_BuildPrelandingPanel` `0x1401dbdc0` | creates `PRELANDING_*` and `Gui_CreateBlackOverlay(fade=1, 0.5, 0xff000000, 1.0, 0, zOrder 0x44, 1)` |
| OK | `GUI_ClickFunc` `0x1401355be`..`0x140135693` | writes each card's `creature+0xb6d` landing flag, then calls `LoadCity?(player creature 0x143a13eb0)` at `0x14013567a`/`0x140135681` |
| OK, continued | `LoadCity?` `0x140263540` | `CURRENT_LOCATION = creature+0x340`, `Scene_RequestLevelLoad(city seria)` -> level transition |
| OK, teardown | level load | the whole GUI world is destroyed (dump `#27` has 4 elements); the map is rebuilt on return (`GUI_initializeFleetMapGui` `0x1401e2300`, dump `#28`) |
| CANCEL | `GUI_ClickFunc` `0x1401356ab` | `Gui_DestroyElementsByName("PRELANDING")` at `0x1401356b2` — **prefix** match, kills TXT/OK/CANCEL/MINIFIG/DESCRIPTION; then `Gui_BlackoutOverlay_BeginOpaque(... zOrder 0x45 ...)` at `0x1401356dc` |
| cover fade | `creatureLogic` `0x140040e76` | `Gui_BlackoutOverlay_BeginClear(delay, 0, 1.0, parent, zOrder 0x3b, 0)` — fades, does not destroy |
| cover kill | level script `0x1402ae06d`..`0x1402ae077` (also `0x1402aee4f`, `0x1402bfd2c`, `0x1402c1eb0`) | `RCX = [0x143a13b08]`, `[RCX]->vtable[+0x48]()` = `Thunk_BodyKill` |

So:

* **OK destroys nothing by name.** The `PRELANDING` prefix destroy exists only in the CANCEL
  branch. OK goes through `LoadCity?` -> level seria, and the panel dies with the whole GUI.
* **`BLACK` survives at stage `0x44` whenever it is dismissed by the fade path.** The two
  blackout helpers are get-or-create wrappers that *never touch `+0x8d8`*:

```text
Gui_BlackoutOverlay_BeginClear(l)  : if [0x143a13b08] == 0 -> CreateBlackOverlay(fade=1,...)
                                     else { +0x3d0 = delay; if (+0x3cc > 1) +0x3cc = 0; }
Gui_BlackoutOverlay_BeginOpaque(l) : if [0x143a13b08] == 0 -> CreateBlackOverlay(fade=0,...)
                                     else { +0x3d0 = delay; if (+0x3cc < 2) +0x3cc = 2; }
```

  The zOrder argument (0x45 from the CANCEL branch, 0x3b from `creatureLogic`) only matters in
  the create branch. A cover created by the prelanding panel keeps stage `0x44` for its whole
  life, including while it is faded to opacity 0. It is finally killed by the level script's
  `Thunk_BodyKill`, or survives until the next level load.
* CCU's fallback is therefore **under-specified**: it checks identity (pointer + stage) but not
  visibility (state/opacity), so an invisible cover at `0x44` latches `PRELANDING_UP`.

### 3. The gate chain

| gate | native source | after the landing | can it stick? |
|---|---|---|---|
| `CAMPAIGN_MAP` | `0x147fc6fd0` | 1 | no |
| `MAP_DIALOGUE` | `0x147fc6fd2` | 0 | only while a dialogue scene runs |
| `IN_COMBAT` | `0x147fc6fb7` | 0 | no |
| `MAP_DETACH` | `0x147fc6fd6` | 0 | while a detach tool is armed |
| `SCENE_FLAGS[2]` | `0x143a11902` | 1 during the level transition, cleared by the first map tick (`0x140229ac6`) | briefly |
| `ACTIVE_DIALOG` | `0x143a13e08` | 0 | a drag latch, not a dialog |
| `COCKPIT_BUILT` | scan of `MAPMODE_INSTRUMENTS` / `MAPMODE_FLEET` | true again by `#26`/`#28` | no |
| `PRELANDING_UP` | `PRELANDING_TXT`/`PRELANDING_OK` names, else `BLACK` at stage `0x44` | **true while the cover lives, even faded** (`#21/#23/#24` show the live cover with the map up) | **yes** — the check ignores opacity (code); one log line would settle the stage |
| `shade_pass_active()` | `0x143a11968` + shade link | false | no |
| `BUTTON_AVAILABLE` | `button_artillery` resolves | true | not a hide gate |

`PRELANDING_UP` is stored only when the registry walk completed (`scan.complete`), so a
truncated scan cannot *set* it, but it also cannot *clear* it — another, narrower way for it to
linger one extra frame.

### 4. Drawn or not drawn? Draw versus hit test

The click log is not evidence that the button was on screen:

* `on_push_event` swallows a press when `OVERLAY_LIVE` is set and the point is inside the
  rectangle. `OVERLAY_LIVE` is a latch written by `draw_sprites` (`map_overlay.rs:1001`), so it
  reflects the last frame in which the overlay drew, not the current one.
* The click itself (sound, `CCU: map overlay button clicked`, `open_menu`) is executed in
  `update_input`, which runs inside `draw_sprites`. A `RELEASE_PENDING` recorded while the
  overlay was live is consumed on the next frame in which the overlay draws again, and logged
  then. A swallow taken in the last live frame therefore surfaces *after* the hide.
* `BUTTON_AVAILABLE` only records that `Media_res` returned `button_artillery`; it is set even
  on a frame where the sprite fails to resolve to a state art.

Conversely, if `map_ready() && !PRELANDING_UP && COCKPIT_BUILT`, `draw_sprites` always draws the
button: the rectangle is the fixed `BUTTON_CENTER (1292.5, 280.5)` plus `panel_shake()`, and the
observed shake at `#26` is `(-3,+10)` from `MAPMODE_INSTRUMENTS` (`368x539`) against `(-3,+8)`
for `MAPMODE_FLEET`, i.e. 2 px of disagreement, not enough to lose an 86x41 plate. So the
disappearance is a **gate** effect, not an offset or a covered-but-drawn case: the button stops
being submitted.

The one position caveat: `panel_shake()` reads `MAPMODE_INSTRUMENTS` while the plate lives on
`MAPMODE_FLEET`'s art. The dumps show both panels shaken together (same sign, ≤2 px apart), so
the route is sound, but it would silently break if the two ever used different factors or if
`MAPMODE_INSTRUMENTS` were missing while `MAPMODE_FLEET` was present.

## Recommended fixes

### A. Cursor over the M11 button

M11 is the correct seam and stays. Only the sprite source is wrong.

1. `redraw_cursor_over_button` (`map_overlay.rs:1178`): read the drawn sprite from the body's
   sprite vector, not `+0x8b8`:

```rust
// sprite 0 is the cursor's single Body_AddSprite sprite, the one the marker band draws.
let begin: usize = read(body + ELEMENT_SPRITES_BEGIN); // 0x8c0
let end: usize = read(body + ELEMENT_SPRITES_END);     // 0x8c8
if end <= begin { return; }
let sprite: usize = read(begin);
if !plausible(sprite) { return; }
```

   Keep everything else in that call: `body+0x964` third, `body+0x95c` fourth, `+0x96c` angle,
   `+0x970` matrix, `+0x980` scale pair, `+0x988` scale, `+0x98c` alpha. Change the slot flag
   from the literal `1` to `read::<u8>(body + 0x928) == 0` for exactness (harmless today).
2. Do not move the re-submit after the shade: the ESC frame already draws the cursor in loop 2
   above the shade, and `draw()` correctly skips the re-submit then (`OVERLAY_LIVE == false`).
3. If a change to the sprite vector is undesirable, the equivalent route is to call the native
   marker path on the cursor's own record
   (`Hud_DrawChildMarkerFiltered(record, &desc, colour, 0)` + `Hud_DrawQueuedSprite(&desc)`),
   but that needs a scan of the layer-`0x45` table for `owner == cursor body`; the single
   `read(begin)` is strictly simpler and identical for index 0.

### B. The post-landing button

1. Make the cover require visibility in `scan_gui_state` (`map_overlay.rs:836`):

```rust
let black = rd::<usize>(BLACK_OVERLAY_SINGLETON);
prelanding = black != 0
    && rd::<i32>(black + ELEMENT_ACTIVE).is_some_and(|state| state >= 2)
    && rd::<i32>(black + ELEMENT_STAGE) == Some(0x44)
    && rd::<f32>(black + ELEMENT_OPACITY).is_some_and(|opacity| opacity > 0.0);
```

   `ELEMENT_ACTIVE = 0x48`, `ELEMENT_OPACITY = 0x8f8` already exist in the file. This is the
   exact "the landing screen is actually up" test: the cover fades in from 0, so an opaque
   cover means the screen is up, and a faded cover means it is not.
2. Keep the `PRELANDING_TXT` / `PRELANDING_OK` name test first; it is the cheap, direct signal
   and it covers the first frames before the fade starts.
3. Use the same predicate in `on_push_event` (it currently gates only on the `OVERLAY_LIVE`
   latch and `map_ready()`), and clear `PRESS_TARGET` / `RELEASE_PENDING` when the overlay goes
   not-live, so a press swallowed in the last live frame cannot produce a click log (and a
   sound, and `open_menu`) on the frame the overlay returns.
4. Do not add a "post-landing" state of its own: `COCKPIT_BUILT` and `map_ready()` recover by
   themselves (`#26`/`#28`), and the only wrong state observed is the invisible `0x44` cover.
   For telemetry, log `PRELANDING_UP`, the cover pointer/stage/opacity and `OVERLAY_LIVE` once
   per transition — that would pin any future recurrence to one of these fields.

## Confirmed / uncertain

Confirmed `[code]`:

* The cursor is a GUI body named "cursor" with stage `0x45` and one sprite in `+0x8c0`; its
  `+0x8b8` (creature mask) is always 0.
* GUI sprites, the cursor included, are drawn by the marker band `0x14030cea6` (layers
  `0x3c..0x45`) through `Hud_DrawChildMarkerFiltered` `0x1402e0a20` +
  `Hud_DrawQueuedSprite` `0x1402e0cf0`, after `Body_UpdateRenderTransform` `0x14030d2e2`, and
  this is **before** the map post (`0x14030d9b0`), the `MAPMODE_FLEET` re-draw (`0x14030d9b5`)
  and M11 (`0x14030dae4`).
* P1 `0x14030b9c0` only draws bodies with `+0x8b8` or `+0x8f4` non-null, so it never draws a
  GUI element.
* `Hud_DrawSpriteAt`'s native argument order is exactly CCU's declaration; the third pointer
  (`body+0x964`) is unused by `Sprite_PrepareRenderQuad`, the fourth (`body+0x95c`) is the
  position used.
* v0.3.61's re-submit returns early because `+0x8b8` is 0 and `plausible(0)` is false; the
  drawn sprite is `(*(u64**)(body+0x8c0))[0]`.
* `GUI_ClickFunc`'s PRELANDING_OK branch calls `LoadCity?(player)`; the panel is destroyed by the
  following level transition, not by a name destroy. The only `"PRELANDING"` prefix destroy is
  the CANCEL branch.
* `Gui_BlackoutOverlay_BeginClear/BeginOpaque` reuse the singleton without touching its stage;
  a prelanding cover stays at stage `0x44` while faded, and is killed only by the level script.
* Dumps `#21/#23/#24` show the map plus a live `BLACK` and no `PRELANDING_*`, i.e. the exact
  state that latches CCU's fallback while the map is interactive.

Uncertain / not read:

* Whether the `BLACK` at `#21/#23/#24` is at stage `0x44` or `0x45`: dumps do not carry the
  stage. The code says the prelanding cover is created at `0x44` and never restaged, so `0x44`
  is the only stage that can be there in those frames; not proven from the log.
* Which input destroyed the `PRELANDING_*` between `#20` and `#21` (the log records a
  `MAPMODE_LAND` click, and the LAND branch's destroy path was not identified; the CANCEL branch
  is the only name destroy in `GUI_ClickFunc`).
* Whether `+0x928` is 0 on the cursor body at runtime (assumed; only affects the unused slot
  filter for a body with no slots).
* The exact `Hud_MarkerSetColor` colour argument for the band (XMM12 at `0x14030d540`); it does
  not matter because the sprite keeps the colour the band already wrote that frame.

## Rename and improvement suggestions

Recorded only; nothing was renamed.

| address | current | suggested | reason |
|---|---|---|---|
| `0x1402e0a20` | `Hud_DrawChildMarkerFiltered` | `Hud_DrawMarkerSpriteFiltered` | it is the type-2 sprite draw: resolves `owner->sprites[index]`, sets the colour and prepares the quad |
| `0x1402e0cf0` | `Hud_DrawQueuedSprite` | `Hud_SubmitPreparedSprite` | it only runs `Gfx_QuadSetGeometry` + `HGE+0x2e0` on a 0x28-byte descriptor |
| `0x14004dd50` | `Body_UpdateRenderTransform` | keep; plate the field meanings (`+0x95c` projected, `+0x964` pre-projection) | the two pointers are swapped in every casual reading |
| `0x1401c5b40` | `Gui_ShowCursorTooltip` | `Gui_BuildCursorAndTooltip` | it creates the cursor body as well as the text child |
| `0x140242c10` | `Gui_RemoveCursorTexture` | `Gui_RemoveCursorTooltipTexture` | it edits the tooltip texture list, not the cursor body |
| `0x140263540` | `LoadCity?` | `Landing_CommitSelection` | its only UI caller is the PRELANDING_OK branch; the city link and seria load are its body |
| `0x1401ca120` | `Gui_CreateBlackOverlay` | keep; plate "stage is the creation argument; BeginClear/BeginOpaque never restage" | the restaging assumption is what produced the CCU bug |

## Remaining questions

1. Which exact click destroyed `PRELANDING_*` between dump `#20` and `#21` (LAND vs a
   `PRELANDING_CANCEL` hit test); the log's click name and the dump's element set disagree.
2. Does the prelanding `BLACK` ever stay alive past a level load (i.e. does the level script's
   `Thunk_BodyKill` at `0x1402ae077` always run)? Dumps `#26`/`#28` say it did in this run.
3. Whether `creature+0x340 -> city+0x2ec` (the `creatureLogic` `0x140040477` branch) is ever
   clear during a normal campaign landing; that branch is the "go straight to the city, skip
   the panel" case.
4. Whether `MAPMODE_INSTRUMENTS` and `MAPMODE_FLEET` always share a shake factor; `#26` shows
   them 2 px apart, which is within tolerance but not identical.
