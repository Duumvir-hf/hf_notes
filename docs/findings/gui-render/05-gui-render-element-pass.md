# `Gui_RenderElementPass` (1.163): verified branch reference

Program `Highfleet.exe.unpacked.exe v1.163`, project `HighfleetServer`, image base
`0x140000000`. Rewritten 2026-12-09 from the maintainer's
`gui_renderelementpass_re_notes.md`; every row was re-anchored in the live program.

Evidence tags: `[code]` = instruction read in 1.163 at the cited address; `[not read]` =
claimed but not checked here; `[guess]` = inference from proximity, not proof. Where a row
was verified by another agent of this study, the note says so.

Executable facts used below: entry `0x14014f370`, body `0x14014f370`–`0x1401574a4`
(0x8134 bytes, 6642 instructions, 922 basic blocks). The function cannot be
whole-decompiled (timeouts at 60 s, 600 s and with `force_decompile`); everything here was
read with bounded `disassemble_bytes` windows and instruction scans.

## 1. Executive summary

`Gui_RenderElementPass` is the **per-identifier content pass** of a GUI element, reached
from `Gui_DrawElement` `0x14012e7e0` (GUI vtable `+0x350`; the thunk is 16 bytes and always
returns `true`). It is not a generic "draw my sprites" routine: it first requires
`(node->code & 0x4000f) == 0x4000f` at `0x14014f421`–`0x14014f42f` (non-GUI nodes return
without drawing), then compares the element's identifier against **34 strings** and runs one
hand-written body per match. A mod element with an unknown identifier gets no content from
this pass, while its sprite (P1) and text grid (P3) can still be drawn by other passes — see
`00-element-render-pass.md` §1.

Two facts that the first version of this document got wrong, and that change how the code
should be read:

* **Branch count.** It is **34 identifiers in 30 distinct bodies**, not 30 identifiers.
  "30" was the number of *table rows* in the old document; four rows grouped several
  identifiers. `MAP_SKY`/`MAP_SKY2`/`MAP_SKY3` share the body at `0x1401512e7`, and
  `MAPMARK_MARK`/`MAPMARK_RULER1`/`MAPMARK_DEVIDER1` share `0x1401514aa`. The "~70 branches"
  figure that circulated later is the count of **exits**: 75 in total — 71 flows to
  `0x14015743d`, 3 to the `String_Tidy` tail `0x140157438`, and 1 bare `RET` — not branches.
  Counts re-run in the live program. Details in §3 and in `element-pass-dispatch.md`.
* **Parameter type.** The maintainer retyped `param_1` from `Body *` to `GUI *` on
  2026-12-09, so the old `param_1[1].*` array forms are gone. `GUI` embeds `Body` (size
  `0xa40`) at `+0`, so **no offset changed**; only the expression shape did. The
  identifier the pass dispatches on is the 32-byte `EscadraName` at `+0xa40` — Ghidra labels
  it `GUI::guid`, and it is also the field `Body_ConfigureGuiShell` writes from its name
  argument `[code: 03-signatures-and-call-sites.md]` (whether "guid" is its semantic name is
  `[guess]`). Treat `param_1->guid` as the dispatch key.

## 2. Reading the decompiler output

The function inlines `std::string`/`EscadraName`, `std::vector` and `std::list` operations
across every branch into one frame, so the decompiler output is dominated by six recurring
shapes. Five are still worth filtering for; the sixth (the old `Body *` mismatch) is now
obsolete.

### 2.1 `param_1` is `GUI *` (supersedes the old `Body *` mismatch)

The old document's §2A said `param_1` was mistyped as `Body *` and that every
`param_1[1].*` access was really a `GUI` field. That is history: the retype makes the
accesses direct (`param_1->guid`, `param_1->guiI1`, …), and the offsets this study verified
are all `≥ 0xa40`, i.e. past the end of `Body`:

| field | offset | evidence |
|---|---|---|
| `guid` (identifier, `EscadraName`) | `+0xa40`, len `+0xa50`, cap `+0xa58` | dispatch read `0x14014f435`–`0x14014f44c` `[code]` |
| `value` (float) | `+0xa80` | `Gui_GetNormValue` `0x14015f8d0` is `MOVSS XMM0,[RCX+0xa80]` `[code]` |
| `guiI1` (int mode/launch id) | `+0xc00` | `0x1401535ad`, `0x140155153`, `0x1401552c8` `[code]` |
| `+0xc0c` (unnamed float timer) | `+0xc0c` | `TITLE_COUNTER` `0x140153d9a`, `TITLE_MARK` `0x140154653`, `BRIEFING_COUNTER` `0x140154818` `[code]` |
| `guiS1`, `guiS2` | `+0xc10`, `+0xc30` (length at `+0x10` inside each) | `SUBSYSTEM` `0x140153aea`–`0x140153b8a` `[code]` |
| `text` | `+0xca8` | clock writers `0x140153e6b`, `0x1401548d4` `[code]` |

Whether the retyped decompiler now prints exactly these names was **not re-read** (the body
is still not decompilable), but the type itself is proven by those accesses.

**Translating the old document's expressions.** Every old `param_1[1].fieldN_0xNNN` was
`GUI + 0xa40 + 0xNNN`; the semantic addresses are unchanged. Two worked examples that this
study re-anchored: `param_1[1].field11_0x180` → `this + 0xbc0` (`SUBSYSTEM` tracked part),
and `param_1[1].field46_0x25a + 0xe` → `this + 0xca8` = `GUI::text` (`TITLE_COUNTER`
output). Expressions built on a `Body` field (`param_1->field159_0x949 + 0x13`) were already
correct and still mean `+0x95c`.

**Do not confuse the element's authored position with its cached screen position.**
`Body+0x128/+0x12c` are `positionX/positionY`; `Body+0x95c/+0x960` are the *cached projected*
screen pair written each frame by `Body_UpdateRenderTransform` `0x14004dd50`, and
`Body+0x98c` is the cached inherited opacity. Most branches read `+0x95c/+0x960`; renaming
them as an authored `Vec2` would be wrong.

### 2.2 Inlined `EscadraName` / `std::string` (SSO)

32 bytes: data/union at `+0x00`, length at `+0x10`, capacity at `+0x18`, inline capacity
15. The usual shapes, all verified here:

```text
CMP qword ptr [r+0x18], 0x10   ; 0x140153f7d, 0x1401541b4
JC  inline                     ; capacity < 16 -> data is the inline buffer
MOV rcx, [r]                   ; else the data pointer
MOV r8,  [r+0x10]              ; length
```

The destructor's `_Deallocate` path includes MSVC's big-allocation alignment check, which
looks like nonsense arithmetic:

```text
140153fc7  MOV  RAX, RCX
140153fc9  ADD  RDX, 0x27
140153fcd  MOV  RCX, [RCX-8]
140153fd1  SUB  RAX, RCX
140153fd4  ADD  RAX, -8
140153fd8  CMP  RAX, 0x1f
140153fdc  JBE  skip
140153fde  CALL qword ptr [0x1403517c0]   ; _invalid_parameter_noinfo_noreturn
140153fe4  INT3
```

`[0x1403517c0]` is the import pointer; the sequence repeats at `0x14015405f`, `0x1401541f7`,
`0x140154298`, `0x140154434`, `0x1401544d5` `[code]`. Collapse it to `// free`.

### 2.3 The temporary-string live-mask

New in this revision. The clock branches (`TITLE_COUNTER` `0x140153d92`, `BRIEFING_COUNTER`
`0x140154810`) build six temporary strings, and MSVC tracks which ones are still alive with
a **bitmask in `[RSP+0x70]`**:

```text
BTS EBX, 0x10         ; mark temp 4 live
MOV [RSP+0x70], EBX   ; spill the mask
...
BT  EBX, 0x10         ; was temp 4 created?
JNC next
BTR EBX, 0x10         ; clear the bit
LEA RCX, [RBP+0xb60]
CALL 0x140006d70      ; String_Tidy(temp)
```

Bits 6–0x17 are used in the blocks read. Reading this as "some flags" hides the only
ownership information in the branch; read it as "destroy these temporaries on this exit
path".

### 2.4 `char *******` and `CONCAT71`

Old decompiler artifacts on locals whose type never settled. They are ordinary 32-byte
strings, and `CONCAT71(var._1_7_, var[0])` is a 64-bit pointer rebuilt from the SSO union.
These names do not survive the retype; **do not** hunt for `local_938`/`local_918`/
`local_8d8` — re-derive the local list after the retype instead `[not read]`.

### 2.5 The highlighted-element idiom

Two different objects are tested together; the old document quoted only part of it. In
`LOOT_BUTTON`:

```text
140150906  MOV  RCX, [0x1439e9390]      ; vector end
14015090d  SUB  RCX, [0x1439e9388]      ; vector begin
140150914  MOV  RAX, -0x7777777777777777
14015091e  IMUL RCX                     ; /0xf0 by magic
140150924  SAR  RDX, 0x7
14015092f  ADD  RDX, RAX                ; signed fix
140150932  JZ   0x140150943             ; empty vector -> use element colour
140150934  CMP  qword ptr [0x1403c0d58], R15
14015093b  MOV  R12D, -1                ; white
140150941  JZ   0x14015094a
140150943  MOV  R12D, [R15+0xa8c]       ; the element's own colour
```

* `0x1439e9388`/`0x1439e9390` is a global vector of **240-byte (`0xf0`) entries** — the
  magic division proves the stride `[code]`.
* `0x1403c0d58` is `g_pHighlightedGuiElement` (53 readers; plate exists) `[code]`.
* Same idiom at `0x140150dcd` (`CMOVNZ`), `0x1401519ab` (`MAPMARK_RULER2`, where a
  non-match *returns*, so the callout draws only for the highlighted element) and
  `0x140151fc0` (`MAPMARK_DEVIDER2`) `[code]`.

### 2.6 `_Init_thread_header` / `_Init_thread_footer`

Only in `END_BRIEFING_TRAJ`. Fourteen C++11 thread-safe statics, each guarded by
`CMP guard, N / JLE done` on the TLS-stamped value from `[0x148076c60]` (`_tls_index`) and
`GS:[0x58]`. Four of them also register `atexit` destructors. This is why that branch looks
like 14 interleaved prologues. §5 lists the guards.

## 3. Branch table

Every branch body starts immediately after its compare's conditional jump; there is no
generic drawing after the chain, so an unknown identifier runs all 34 compares and returns.
The compare chain has **two primitives**:

* `memcmp` `0x14033659a` — 30 sites (`memcmp(literal, data, min(length,n))`);
* `stringCompLengthAndContent` `0x140004a70` — 4 sites, the last four identifiers.

`body` = first instruction of the branch. The **old row** column is the maintainer's row
number, which is what "rows 16–30" in this study refers to; old rows 16–30 are this table's
20–34. Those were verified by E3 (this study); old rows 1–15 were not re-read here and are
marked accordingly (E2 owns them).

| # | old row | identifier | len | literal / compare | body | verified purpose |
|---|---|---|---|---|---|---|
| 1 | 1 | `MAPMODE_CLOCK_HR` | 0x10 | `0x140365b70` / `0x14014f469` | `0x14014f476` | clock-face sector + `ALERT_HINT1..3`; gate `profile+0x2f8` and `TUTORIAL` trigger `+0x30 == 0`; shader float `(0x143a13a20)+0x1c0` 0→1 `[code: E2]` |
| 2 | 2 | `SHIPDESC_MODULE` | 0xf | `0x140366198` / `0x14014f97f` | `0x14014f98c` | module name, up to two lines; second label at `-36/+26` `[code: E2]` |
| 3 | 3 | `INV_SLOT` | 0x8 | `0x1403639f0` / `0x14014fc8a` | `0x14014fc97` | item name/price/repair/stack/contamination; the only `+0x98c` read `[code: E2]` |
| 4 | 4 | `LOOT_BOX` | 0x8 | `0x140363b18` / `0x1401503ad` | `0x1401503ba` | only at `ZOOM_LEVEL == 1`; lens distortion, coins, bar, axis arrow `[code: E2]` |
| 5 | 5 | `LOOT_BUTTON` | 0xb | `0x140364730` / `0x14015084d` | `0x14015085a` | background name at `+0xab8` + `GUI::Load` every frame; loot bar `[code: E2]` |
| 6 | 6 | `DESC_MAIN` | 0x9 | `0x1403541a0` / `0x140150eaa` | `0x140150eb7` | target-to-element axis arrow with temporary editor zoom fit/restore `[code: E2]` |
| 7 | 7 | `MAP_CHART` | 0x9 | `0x140364dd8` / `0x140150f65` | `0x140150f6e` | no drawing; `Game_TogglePauseForActiveProfile` mutates pause `[code: E2]` |
| 8 | 8 | `MAP_MAP` | 0x7 | `0x140364b98` / `0x140150f97` | `0x140150fa4` | time-of-day ramp; sprite `+0x118` write at `0x140151253`; `z +0x90c = 1.3` `[code: E2]` |
| 9 | 9 | `MAP_SKY` | 0x7 | `0x1403661f8` / `0x14015128e` | `0x1401512e7` | shared sky body: `Gfx_LerpColour4ByTimeOfDay`, brightness `[0.85,1.0]`, sprite `+0x118` write `0x14015141a`; no z `[code: E2]` |
| 10 | 9 | `MAP_SKY2` | 0x8 | `0x140366200` / `0x1401512b2` | `0x1401512e7` | same shared sky body as 9 `[code: E2]` |
| 11 | 9 | `MAP_SKY3` | 0x8 | `0x140366210` / `0x1401512da` | `0x1401512e7` | same shared sky body as 9 `[code: E2]` |
| 12 | 10 | `MAPMARK_MARK` | 0xe | `0x140363c40` / `0x14015144f` | `0x1401514aa` | shared marker body: elapsed-time label; subtrahend is a double at `+0xc70` `[code: E2]` |
| 13 | 10 | `MAPMARK_RULER1` | 0xe | `0x140363c60` / `0x140151474` | `0x1401514aa` | same shared marker body as 12 `[code: E2]` |
| 14 | 10 | `MAPMARK_DEVIDER1` | 0x10 | `0x140363c70` / `0x14015149d` | `0x1401514aa` | same shared marker body as 12 `[code: E2]` |
| 15 | 11 | `MAPMARK_RULER2` | 0xe | `0x1403638b0` / `0x1401515f6` | `0x140151603` | ruler line + `%i km` + degrees + `'*'`; callout when highlighted `[code: E2]` |
| 16 | 12 | `MAPMARK_DEVIDER2` | 0x10 | `0x1403638c0` / `0x140151b67` | `0x140151b74` | same + compass circle; radius `(int)sqrt`, `R9B=0` vs 1 in row 17 `[code: E2]` |
| 17 | 13 | `BRIEFING_CIRCLE` | 0xf | `0x140353c08` / `0x14015217c` | `0x140152189` | clipped circle + optional label `[code: E2]` |
| 18 | 14 | `MISSILE_MARK` | 0xb | `0x140364558` / `0x1401522b5` | `0x1401522c2` | missile range/trajectory; parts `profile+0x568`, font `VCR_12` `[code: E2]` |
| 19 | 15 | `MAPMODE_RADAR_DISPLAY` | 0x15 | `0x140366258` / `0x140152946` | `0x140152953` | master sprite 2 + element sprite 1; `player+0x444=0` `[code: E2]` |
| 20 | 16 | `MAPMODE_IRST_SCOPE` | 0x12 | `0x140366270` / `0x140152b4e` | `0x140152b57` | `sprite[1]->opacity = (teleIrst == 0)` + `adjustPitchForShip?` `[code]` |
| 21 | 17 | `MAPMODE_IRST_WATERFALL` | 0x16 | `0x140366288` / `0x140152bce` | `0x140152bdb` | waterfall quad + red degree ticks `[code]` |
| 22 | 18 | `MAPMODE_ELINT_PNL` | 0x11 | `0x1403662a0` / `0x140152ee5` | `0x140152eee` | two sprite opacities from `teleElint`/`teleJammer` `[code]` |
| 23 | 19 | `MAPMODE_ELINT_LIGHTS` | 0x14 | `0x1403662b8` / `0x140152f8c` | `0x140152f99` | ELINT lamps: list, merge sort, 12 sectors, SFX `[code]` |
| 24 | 20 | `RADIO_ENIGMA` | 0x9 | `0x140363fd8` / `0x14015354b` | `0x140153558` | eased sprite rotation toward a target from `guiI1` `[code]` |
| 25 | 21 | `EDC_TEST_DIF` | 0xb | `0x14035c9c8` / `0x140153667` | `0x140153674` | `"DIFFICULTY <value>"` `[code]` |
| 26 | 22 | `TARKHAN_HELP` | 0xd | `0x140363f48` / `0x14015374d` | `0x14015375a` | 3-vertex pointer triangle `[code]` |
| 27 | 23 | `SUBSYSTEM` | 0x9 | `0x1403662f0` / `0x14015397b` | `0x140153988` | subsystem tracker: move, callout, 5 strings, self-kill `[code]` |
| 28 | 24 | `TITLE_FRAME` | 0xb | `0x140366300` / `0x140153cb9` | `0x140153cc6` | `"CAMERA_FOLLOW"` in the 550×550 box `[code]` |
| 29 | 25 | `TITLE_COUNTER` | 0xd | `0x140366320` / `0x140153d85` | `0x140153d92` | mission clock into `GUI::text` `[code]` |
| 30 | 26 | `TITLE_MARK` | 0xa | `0x140366340` / `0x14015461e` | `0x14015462b` | line to nearest title mark, countdown `[code]` |
| 31 | 27 | `BRIEFING_COUNTER` | 0x10 | `0x14035a100` / `0x140154803` | `0x140154810` | same clock + random glitch kick `[code]` |
| 32 | 28 | `END_BRIEFING_TRAJ` | 0x11 | `0x14035a120` / `0x140154d61` | `0x140154d6e` | 2-stage ballistic sim + telemetry `[code: entry/statics/calls only]` |
| 33 | 29 | `TUTORIAL_CORE_ESC_ALARM` | 0x17 | `0x14035a350` / `0x140156bc2` | `0x140156bcf` | flash + detection circle `[code]` |
| 34 | 30 | `FUEL_BUY_MAP` | 0xd | `0x1403663c8` / `0x140156de5` | `0x140156df2` | city mini-map + fuel text `[code]` |

The "30 vs 34" discrepancy is entirely that mapping: old rows 9 and 10 each cover three
identifiers (`MAP_SKY`/`2`/`3`; `MAPMARK_MARK`/`RULER1`/`DEVIDER1`), so 30 rows = 34
identifiers = 30 distinct bodies. The compare fall-throughs `0x140151297`, `0x1401512bb`,
`0x140151458` and `0x14015147d` are **next-compare entries**, not bodies; the bodies are the
shared tails `0x1401512e7` and `0x1401514aa`.

**Bodies are not inverted.** At the assembly level each compare either falls through into a
body or jumps to the shared tail; the two grouped families (rows 9–11 and 12–14) jump to one
tail after their last compare. The old document's "body at bottom of the `else`" for
`MAPMODE_CLOCK_HR`, `EDC_TEST_DIF` and `END_BRIEFING_TRAJ` describes how Ghidra renders a
nested `else if` chain, not the binary layout `[code]`.

## 4. What the old rows do

Only the facts that matter for patching, with the addresses that prove them. Full evidence
(including rejected claims) is in the two semantics notes.

### 4.1 Old rows 1–15 (E2)

E2 verified all fifteen against the machine code; the concise purpose is in §3. The
corrections that change how the old table should be read are:

| # | input doc says | 1.163 shows | address |
|---|---|---|---|
| C1 | `MAP_SKY*` owns the only sprite-colour writes and `MAP_MAP` only sets z | the write at `0x140151253` is in `MAP_MAP`; `0x14015141a` is in the sky body | `0x140151253`, `0x14015141a` |
| C2 | `MAP_MAP` scales by `0.85–1.0` | only the low clamp `0.85`; the `1.0` ceiling is only in the sky branch | `0x1401511eb` vs `0x1401513a4` |
| C3 | row 10 subtracts `param_1[1].joints` | the subtrahend is a `double` at `element+0xc70` | `0x1401514aa`–`0x1401514c6` |
| C4 | `LOOT_BUTTON` mutates `m_id` | it rewrites the background name at `element+0xab8` then calls `GUI::Load` | `0x1401509b7`–`0x1401509e7` |
| C5 | clock draws an alert arc ring | clock-face sector: start `TIME_OF_DAY`, end `TIME_OF_DAY + alert`; full ring only when `alert >= 12.0` | `0x14014f5d6`–`0x14014f6ea` |
| C6 | clock gate is only `alert != 0` | also requires `CreateTriggerVal(...,"TUTORIAL")->+0x30 == 0` | `0x14014f47b`–`0x14014f55f` |
| C7 | bearing is `"<deg>*"` | integer degrees via `Text_RightPadInteger`, then literal `'*'` | `0x140151921`, `0x14015192a` |
| C8 | `+0x2c8` is the arrowhead | three line calls in RULER2, two in DEVIDER2 | `0x1401516d6`, `0x1401517b5`, `0x1401517f6` |
| C9 | DEVIDER2 is RULER2 + circle | radius is `(int)sqrt`; `R9B=0` here, `1` in BRIEFING_CIRCLE | `0x140151da6`, `0x140151e07` |
| C10 | radar toggles "sprite visibility" | master node's second sprite and the element's first sprite; reset `player+0x444 = 0` | `0x140152992`, `0x1401529ac`, `0x1401529d4` |
| C11 | missile parts list is `field100_0x530` | no `+0x530` access; parts are `profile+0x568` via `ALL_PARTS` | `0x14015232a`, `0x140152343` |
| C12 | missile text is `vcr_12` | it is uppercase `VCR_12`; rows 4/5 use lowercase `vcr_12` | `0x1401527e8` vs `0x140150578` |
| C13 | shipdesc second label is bottom-left | offsets are `-36` x and `+26` y | `0x14014fc0a`–`0x14014fc30` |
| C14 | `param_1[1].*` is the GUI extension | true; `field11_0x180` == `element+0xbc0` (Body size `0xa40`) | `0x14014f435`, `0x14014f9a6` |
| C15 | `ZOOM_LEVEL == 1` gate | correct; test is `[0x1403c11cc] == 1` after the target null-check | `0x1401503ca`–`0x1401503d1` |

Additional verified facts worth keeping: `MAP_CHART` performs no drawing at all; `MAP_MAP`
writes `sprite+0x118` as well as `z`; `INV_SLOT` is the only branch that reads `+0x98c`;
`MISSILE_MARK` uses `profile+0x568` and `VCR_12`; `MAPMODE_RADAR_DISPLAY` writes two
different sprites. Full argument-level evidence is in `element-pass-semantics-a.md` §2–§4.

### 4.2 Old rows 16–30 (E3)


**`MAPMODE_IRST_SCOPE`** (`0x140152b57`): gates on `PLAYER_ESCADRA?` (`0x143a13eb0`) and on
the master node (`this+0x88`); sets the element's **second sprite** `opacity` (`Sprite+0x128`)
to `1.0` when `Escadra::teleIrst` (`+0x4dc`) is `0.0`, else `0.0`; then always calls
`adjustPitchForShip?` `0x140247f90` `[code]`.

**`MAPMODE_IRST_WATERFALL`** (`0x140152bdb`): draws the waterfall quad from
`ShipCard_InitTextOverlays(0)` at `(x−90, y−50)` with scale `0.703125 × 0.625`
(`Gfx_QuadRenderEx` `0x140172aa0` at `0x140152c54`), then red (`0xffff0000`) degree ticks and
`"%i"` labels in `flash_large_shadow` over a 180° span, joined by `Gfx_DrawWorldLine`. The
heading comes from `Escadra+0x454` converted with `57.29578` `[code]`.

**`MAPMODE_ELINT_PNL`** (`0x140152eee`): writes `sprite[1]->opacity = (teleElint == 0)` and
`sprite[2]->opacity = (teleJammer == 0)` (`+0x4d8`/`+0x4e0`). The `1` is computed as
`identifier_length − 16`, an inlining artefact worth recognising `[code]`.

**`MAPMODE_ELINT_LIGHTS`** (`0x140152f99`): the heavy one. Gates: `escadra != 0`,
`[0x143a15a10] == 0`, `FindGuiElement("RADIO_PANEL") == 0`, `teleElint != 0`. Allocates a
24-byte-entry list (`AllocArrayStride24` `0x140055f50`), grades each fleet with
`Fleet_ElintGrade` `0x1402104a0`, sorts with `List_MergeSortByTargetF8` `0x1400a1000`, bins
bearings into **12 sectors** of π/6 (`0x1403527a8`) into a 13-int table at `[RBP+0xf90]`,
then draws the 12-entry light table `0x14800ec10`, up to **5** strength bars
(`0x14800ec08`), two danger quads (`0x14800ec78`, `0x14800ec70`) and plays
`alarm_small_07` (`0x1403662d0`) on a rising edge of `byte 0x1439e8068` when
`[0x147fc6fca] == 0` and the count is 5. Frees the list with `free` `0x1403340d0` `[code]`.

**`RADIO_ENIGMA`** (`0x140153558`): target angle `= (2π / entryCount) * (float)guiI1(+0xc00)`
where `entryCount` comes from `Localization_FindNoteMiniPanelEntry()` `0x1402164e0` (stride
24); each sprite's `+0x60` moves toward it by `0.2 * frac(delta/2π)` per frame `[code]`.

**`EDC_TEST_DIF`** (`0x140153674`): `"DIFFICULTY "` + the truncated element value, in
`dinpro_30_black`, colour `0xff656857`, centred at `(x, y−20)`. The value comes from the
element's **vtable `+0x2f8`** (`Gui_GetNormValue` `0x14015f8d0` = `GUI::value +0xa80`) `[code]`.

**`TARKHAN_HELP`** (`0x14015375a`): pointer triangle from the element's cached screen
position to `(logicF4 +0x3dc, +0x3e0)`, thickness `clamp(width/10, min 2.0)`, tail half-size
`50.0`; three vertices handed to `HGE->vtable+0x2d0` = `RenderQuadBlend110` `0x14016cd00`
→ `Gfx_SubmitTriangle` `0x140085f80` `[code]`.

**`SUBSYSTEM`** (`0x140153988`): tracks a part at `this+0xbc0`; if it is null or
`[part+0xb8] == 0` it calls `Thunk_BodyKill` (`vtable+0x48`, `0x140049ea0`) and returns; otherwise
it moves itself with `setXposYpos`, registers a map rect, draws a callout line and up to five
wrapped lines (`guiS1`, `guiS2`, `logicS1`, `+0x418`, `+0x438`) in `vcr_14`, colour
`0xffffde00` when the part is the selected one (`[0x1403eef78]+0xbc0`) `[code]`.

**`TITLE_FRAME`** (`0x140153cc6`): only when `byte 0x143a1193c != 0`, draws
`"CAMERA_FOLLOW"` in `vcr_14` at `(W/2−275, H/2−275−20)` — the top-left of a centred
550×550 box `[code]`.

**`TITLE_COUNTER`** (`0x140153d92`): `this->+0xc0c += 0.02`; decomposes into DD:HH:MM:SS
(`/86400`, `24*3600`, `/60`) with each field clamped to 0–99; writes `"RF# 84344 "` into
`GUI::text` (`+0xca8`) and joins the fields with `:`; ends
`safeSetBodyPosition(this, 0.0, 225.0)` `[code]`.

**`TITLE_MARK`** (`0x14015462b`): `Gui_FindElements("TITLE_MARK")`; while its `+0xc0c` timer
is positive, draws a line to the first other mark within 200.0 units and decrements by 0.02;
at 0 it goes to −1.0 (cooldown) and creeps back to 0, where it becomes 0.5 `[code]`.

**`BRIEFING_COUNTER`** (`0x140154810`): the same clock and format, writing into the same
`+0xc0c` timer and `+0xca8` text; then a ~2 %/frame chance
(`HGE_RandFloat(0,1) > 0.98`, HGE `+0x110` = `0x1401742d0`) to raise
`MAP_POST_GLITCH_POWER` `0x1403c0e60` to a new random value if it is not already higher —
a random CRT-glitch kick, never a decrease `[code]`.

**`END_BRIEFING_TRAJ`** (`0x140154d6e`–`0x140156bb8`, 0x1e4a bytes = 23.7 % of the
function): the 2-stage missile trajectory. It **resets when `guiI1 (+0xc00) != 0`**, not on
`meta`; the reset initialises the statics, registers the named rects `BRM_MAIN`
(`0x140366350`) and `BRM_RDR` (`0x140366360`) and clears `guiI1`. It separates the booster
when the stage-1 fuel `0x1439e8094 == 0` and byte `0x1439e812c == 0`, registering
`BRM_MAIN2`. Constants include radius `6370.0`, gravity `9.8`, fuels `10370.0` / `5250.0`
and burn `80.515465`. The integration loop itself is **not read**; entry, statics and call
set are in §5 `[code: partial]`.

**`TUTORIAL_CORE_ESC_ALARM`** (`0x140156bcf`): if `logicF1 (+0x3d0) != 0`, an oscillating
`renderGuiFlashes?` `0x140243cf0` flash in `0xffa8fc00`; when `escadra != 0`, a detection
circle of radius `Escadra+0x174` in `0xffffde00` at 50 % alpha, and at `ZOOM_LEVEL == 2`
(`0x1403c11cc`) the localised `DETECTION_RANGE` label in `vcr_21` `[code]`.

**`FUEL_BUY_MAP`** (`0x140156df2`): needs `escadra` and `CURRENT_LOCATION` (`0x143a11940`);
walks cities `[profile+0x210..+0x218]`, keeps those with `[city+0x2e8] != 0` within 2240.0
units of the player, draws route lines, `FUEL STORAGE` tags for `[city+0x25c] == 4`, the
player cross (`Gfx_DrawWorldCross`), the fuel-range circle and `"FUEL TANKS <N>%"` (value ×
100.0) in `dinpro_10_med`/`dinpro_16_med` `[code]`.

## 5. Globals, statics and helpers

| address | symbol / shape | used by | notes |
|---|---|---|---|
| `0x143a13eb0` | `PLAYER_ESCADRA?` | most telemetry rows | null-gates the branch |
| `0x143a11940` | `CURRENT_LOCATION` | `FUEL_BUY_MAP` | also the map centre |
| `0x143a1193c` | byte | `TITLE_FRAME` | `CAMERA_FOLLOW` gate |
| `0x143a15a10` | qword, must be 0 | `MAPMODE_ELINT_LIGHTS` | identity unresolved; also read by `Gui_DrawFlashOverlay` and `MapMode_DrawRadarSweep` `[guess: modal/overlay gate]` |
| `0x143a119e0` | `HGE` | `TARKHAN_HELP`, `BRIEFING_COUNTER` | `+0x2d0` `RenderQuadBlend110`; `+0x110` `HGE_RandFloat` |
| `0x1439e8050`/`58` | lazy `GfxQuad*` | `LOOT_BOX` | `coin_small_01`, `loot_bar` (`0x1401505a7/0c4/64c`) |
| `0x1439e8060` | lazy `GfxQuad*` | `LOOT_BUTTON` | `loot_bar` (`0x140150d7c/9e/dfe`) |
| `0x1439e8068` | byte | `MAPMODE_ELINT_LIGHTS` | alarm sound edge latch |
| `0x1439e9388`/`90` | vector of 0xf0-byte entries | `LOOT_BUTTON`, `MAPMARK_RULER2`, `MAPMARK_DEVIDER2` | callout-candidate list |
| `0x1403c0d58` | `g_pHighlightedGuiElement` | same rows | 53 readers |
| `0x1403c0e60` | `MAP_POST_GLITCH_POWER` | `BRIEFING_COUNTER` | read `0x140154d23`, written `0x140154d4a` |
| `0x1403c11cc` | `ZOOM_LEVEL` | `TUTORIAL` | `== 2` gates the label |
| `0x1403c11c4` | second `ZOOM_LEVEL` symbol | `TUTORIAL` | different address from `0x1403c11cc` |
| `0x1403eef78` | pointer | `SUBSYSTEM` | selection singleton (`+0xbc0`) |
| `0x147fc6f88` | `Level_m_world` | `MAPMODE_ELINT_LIGHTS` | SFX owner |
| `0x14800ec00`/`08`/`10`/`70`/`78` | quads | IRST + ELINT | tick quad, bars, 12-light table, danger lights |
| `0x1403bd694` | float | `END_BRIEFING_TRAJ` | set to 2000.0 at separation |
| `0x1403517c0` | import pointer | clock branches | `_invalid_parameter_noinfo_noreturn` |

### `END_BRIEFING_TRAJ` statics

14 thread-safe statics, guards in this order:
`0x1439e8078`, `0x8088`, `0x80b8`, `0x80f0`, `0x8100`, `0x8110`, `0x8138`, `0x8148`,
`0x8168`, `0x81a0`, `0x81b0`, `0x81e8`, `0x81f8`, `0x8208` `[code]`.

The guard spacing implies the layout: primary group `0x8070` (8 B), `0x8080`
(8 B), `0x80a0` (24 B), `0x80c0` (48 B `StringRecord30`), `0x80f8` (8 B), `0x8108` (8 B);
booster group `0x8130` (8 B), `0x8140` (8 B), `0x8150` (24 B), `0x8170` (48 B), `0x81a8`
(8 B), `0x81b8` (48 B), `0x81f0` (8 B), then the last block whose float fields are touched
at `0x8210`–`0x821c`. Sizes are inferred from guard spacing, not from a decompile. Region
`0x1439e8070`–`0x1439e821f`, ending before the grid-renderer global `0x1439e8228` `[code]`.

## 6. Ghidra cleanup checklist (updated)

1. **`param_1` type: done.** The maintainer retyped it to `GUI *` on 2026-12-09. Do not
   repeat the old "change `Body *` to `GUI *`" step; if you open an old decompile view, that
   view is stale. Re-check that the retype did not introduce impossible field names at
   `+0xa40`+ (the verified ones are in §2.1).
2. **String locals:** re-derive them after the retype. The old `char *******` names
   (`local_938`, `local_918`, `local_8d8`) and `CONCAT71` forms belong to the pre-retype
   view and should not be used as anchors `[not read]`.
3. **`Vec2` at `Body+0x95c`:** safe to add as a typedef, but name it `screenPos` (cached
   projected position) — not as the authored position, which is `+0x128/+0x12c`. `+0x98c`
   is the cached inherited opacity `[code]`.
4. **Skip `END_BRIEFING_TRAJ`:** exact range `0x140154d6e`–`0x140156bb6`; it is 23.7 % of
   the body and owns all 14 TLS statics. Do not skip past `0x140156bb8`, which is the next
   compare, and do not skip `0x140154d57` (the compare/`LEA` of the literal).
5. **Optional:** give `+0xc0c` a name (timer, shared by three branches) and `guiI1 +0xc00`
   a name (mode/launch id). Those two are the highest-value names left in this function.

## 7. What is not covered here

* **Dispatch internals** — order of compares, per-length grouping, the `CODE_GUI` gate,
  identifier layout, inverted branches, the exact 34-vs-30 accounting:
  `element-pass-dispatch.md` (agent E1) and `00-element-render-pass.md` §3.
* **Rows 1–15 semantics** (`MAPMODE_CLOCK_HR` … `MAPMARK_RULER2`): summarised in §4.1;
  full row table, helper/ABI census and field evidence in `element-pass-semantics-a.md` (E2).
* **The full render path** — two draw paths, draw gates, stage loops, shade/bloom order,
  text-grid pass: `00-element-render-pass.md`.
* **Lighting and post-process** — sprite colour, ambient, blend, `MapPostProcessing`
  (`MAP_POST_GLITCH_POWER` is one of its uniforms): `01-sprite-lighting.md`.
* **ABI of the callees** (`Gfx_QuadRenderEx`, `Gfx_DrawCircleClipped`, `playSFXSound` …):
  `03-signatures-and-call-sites.md`.
* **`END_BRIEFING_TRAJ` physics**: not read; the statics/constants/calls above are the
  verified surface.
* **The post-retype decompiler view**: not re-read (the body still cannot be decompiled).
* **Row-level detail for rows 16–30**: `element-pass-semantics-b.md` (E3); rows 1–15:
  `element-pass-semantics-a.md` (E2).

## 8. Confirmed / uncertain

Confirmed `[code]`: 34 identifier comparisons (30 `memcmp` + 4
`stringCompLengthAndContent`) in 30 distinct bodies (two grouped families share four bodies); 75 exits
(71 to `0x14015743d`, 3 to `0x140157438`, 1 `RET`); the body-entry addresses in
§3; the `GUI*` field offsets in §2.1; the SSO and big-allocation shapes; the
highlighted-element idiom at four sites with its two globals; 14 TLS statics and the
`END_BRIEFING_TRAJ` reset/separate triggers; the `BRIEFING_COUNTER` glitch kick; the old
rows 16–30 behaviours above (this table's 20–34).

Uncertain / not read: `DAT_143a15a10`; `Escadra+0x454` and `+0x174`; the `END_BRIEFING_TRAJ`
integration loop and telemetry layout; the `SUBSYSTEM` virtual `[part+0xe8]`; the exact
Ghidra names after the retype. Rows 1–15 are verified by E2; the remaining sub-questions in
that note are `element+0x964`, the `R9B` flag, `+0x9e0`, and the radar field identities.
