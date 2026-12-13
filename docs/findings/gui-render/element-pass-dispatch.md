# `Gui_RenderElementPass` dispatch and control flow (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date 2026-12-09.
Read-only.

Scope: the function entry/exit, the `CODE_GUI` gate, the identifier string layout, every
name compare and branch body, the branch count and order, and the MSVC/SSO artifacts. This is
the machine-readable dispatch map the rewritten reference will use.

Status: **dispatch map complete**. `Gui_RenderElementPass` was never decompiled (documented
timeouts); every address below comes from `disassemble_bytes` windows and bounded read-only
instruction scans of the 6 642-instruction body.

> **Current program state.** The maintainer has retyped `param_1` from `Body *` to `GUI *`
> (`undefined __fastcall Gui_RenderElementPass(GUI *param_1)`, verified with
> `get_function_signature` at 2026-12-09 13:39). Body, entry and instructions are unchanged.
> **This note is based on the retyped view**, but the dispatch map itself is read from machine
> code, so the table is independent of the parameter type. Anything here that came from an
> earlier decompiler excerpt using `param_1[1].*` is marked obsolete below.

## What was read

| address / item | method | result |
|---|---|---|
| `0x14014f370` `Gui_RenderElementPass` | `get_function_signature` | 6 642 instr, 922 basic blocks, 1 453 edges, cyclomatic 533, 1 param `GUI *` |
| `0x14014f370`–`0x1401574a4` | full instruction scan (Java, no transaction) | 6 643 decoded instructions incl. the trailing `INT3`; 725 `CALL` instructions, 116 distinct targets |
| 30 × `memcmp` compare sites | scan filtered on `CALL 0x14033659a`, ±6 instructions | literal, length compare, next hop, body entry |
| `0x1401547f9`, `0x140154d57`, `0x140156bb8`, `0x140156ddb` | window | the four `stringCompLengthAndContent` compares that continue the chain |
| every `JMP`/`Jcc` into `0x140157400`–`0x1401574a4` | scan | 75 exits: 71 → `0x14015743d`, 3 → `0x140157438`, 1 → `0x1401574a4` |
| `0x14014f370`–`0x14014f4af`, `0x1401546f0`, `0x1401571a0`, `0x140157390` | `disassemble_bytes` | prologue, chain head, `FUEL_*` labels, epilogue |
| `0x14014fc38`, `0x140153700` | `disassemble_bytes` | the "return through the tail destructor" bodies |
| `0x1401508f0`, `0x140151960` | `disassemble_bytes` | the highlighted-element division idiom |
| `0x140004a70`, `0x14033659a`, `0x1403345a0` | `disassemble_bytes` | name-compare helper, `memcmp` IAT thunk, `/GS` cookie check |
| `/_GUI/GUI`, `/_Body/Body`, `/auto_structs/EscadraName` | data-type dump | `sizeof(GUI)=0xe70`, `sizeof(Body)=0xa40`, identifier `guid` at `+0xa40` |
| 14 × `CALL 0x140334754` | scan with ±3 instructions | the TLS-guard statics of `END_BRIEFING_TRAJ` |

## Entry, gate and identifier layout

```text
14014f370  TEST RCX,RCX                    ; this == NULL?
14014f373  JZ   0x1401574a4                ; -> bare RET (prologue not yet run)
14014f379  MOV  [RSP+0x10],RBX / +0x18,RSI / +0x20,RDI
14014f388  PUSH RBP / R12 / R13 / R14 / R15
14014f391  LEA  RBP,[RSP - 0x1070]
14014f399  MOV  EAX,0x1170
14014f39e  CALL 0x140334880                ; _alloca_probe
14014f3a3  SUB  RSP,RAX                    ; frame = 0x1170, probed
14014f3a6  MOVAPS [RSP+0x1160..0x10d0],XMM6..XMM15
14014f3fe  MOV  RAX,[0x1403c2e38]          ; /GS cookie (Ghidra symbol: returnCode)
14014f405  XOR  RAX,RSP
14014f408  MOV  [RBP+0xfc0],RAX
14014f40f  MOV  R15,RCX                    ; this -> R15 (held for the whole body)
14014f412  XOR  R14D,R14D ; MOV ESI,R14D   ; r14 = 0, esi = 0 (loop index/zero)
14014f418  MOV  [RSP+0x70],R14D ; MOV [RBP-0x78],R14D
14014f421  MOV  EAX,[RCX+0x28]             ; node->code
14014f424  AND  EAX,0x4000f
14014f429  CMP  RAX,0x4000f
14014f42f  JNZ  0x14015743d               ; not a CODE_GUI node -> epilogue, draw nothing
```

* The `CODE_GUI` gate is **`(*(u32*)(node+0x28) & 0x4000f) == 0x4000f`** at
  `0x14014f421`–`0x14014f42f`, target `0x14015743d` [code]. `+0x28` is inside the embedded
  `Node base` (`Body+0x0` = `Node`, 0x128 bytes); `0x4000f` = `0x40000 | 0xf`.
* The null test at `0x14014f373` jumps to `0x1401574a4`, i.e. **past** the cookie check, which
  is correct because the prologue has not run yet — that path is the bare `RET`.
* `R15` holds `this` for the whole function; `RDI` holds the identifier capacity; `RBX` holds
  `this+0xa40`; `R12` holds the identifier length; `R13` is a reused length constant
  (`0x10` at `0x14014f450`, `0xc` at `0x14015143a`).

### Identifier storage

```text
14014f435  LEA  RBX,[RCX + 0xa40]          ; &this->guid
14014f43c  MOV  RCX,RBX
14014f43f  MOV  RDI,[RBX + 0x18]           ; capacity (maxLength), hoisted for the whole chain
14014f443  CMP  RDI,0x10
14014f447  JC   0x14014f44c                ; capacity < 16 -> inline buffer already in RCX
14014f449  MOV  RCX,[RBX]                  ; else heap pointer
14014f44c  MOV  R12,[RBX + 0x10]           ; length
14014f450  MOV  R13D,0x10
14014f456  CMP  R12,R13
14014f459  JNZ  0x14014f960                ; length != 16 -> next identifier
14014f45f  MOV  R8D,R13D                   ; n = length
14014f462  LEA  RDX,[0x140365b70]          ; "MAPMODE_CLOCK_HR"
14014f469  CALL 0x14033659a                ; memcmp(data, literal, n)
14014f46e  TEST EAX,EAX
14014f470  JNZ  0x14014f960                ; mismatch -> next identifier
14014f476  ...                             ; body
```

The field at `+0xa40` is `GUI.guid`, typed `EscadraName` (32 bytes) in the maintained struct,
with `EscadraName` laid out exactly like MSVC `std::string`:
`buffer` (16 bytes, `Char16CharP`) at `+0x0`, `length` at `+0x10`, `maxLength` at `+0x18`
[code: struct dump]. So identifier data `+0xa40`, length `+0xa50`, capacity `+0xa58`; capacity
> 15 means the buffer holds a heap pointer. `sizeof(Body) = 0xa40` is confirmed by the struct,
so the field really does start immediately past `Body`.

Each of the 30 memcmp hops repeats the same 9-instruction shape:
`MOV RCX,RBX / CMP RDI,0x10|R13 / JC / MOV RCX,[RBX] / CMP R12,imm|R13 / JNZ next /
MOV R8,R12|R13 / LEA RDX,literal / CALL memcmp / TEST / JNZ next`. The capacity test is
re-emitted per hop but always against the hoisted `RDI`.

## Branch table

Machine-readable, in dispatch order. `compare` is the instruction that loads the literal; the
length compare is the `CMP R12,...` immediately before it. `next` is the shared target of the
length-fail and content-fail jumps (= start of the next hop). All values [code].

```tsv
#	literal	literal_addr	len	length_cmp	memcmp_call	next_hop	body_entry
1	MAPMODE_CLOCK_HR	0x140365b70	16	0x14014f456	0x14014f469	0x14014f960	0x14014f476
2	SHIPDESC_MODULE	0x140366198	15	0x14014f96b	0x14014f97f	0x14014fc6b	0x14014f98c
3	INV_SLOT	0x1403639f0	8	0x14014fc76	0x14014fc8a	0x14015038e	0x14014fc97
4	LOOT_BOX	0x140363b18	8	0x140150399	0x1401503ad	0x14015082e	0x1401503ba
5	LOOT_BUTTON	0x140364730	11	0x140150839	0x14015084d	0x140150e8b	0x14015085a
6	DESC_MAIN	0x1403541a0	9	0x140150e96	0x140150eaa	0x140150f4a	0x140150eb7
7	MAP_CHART	0x140364dd8	9	0x140150f55	0x140150f65	0x140150f78	0x140150f6e
8	MAP_MAP	0x140364b98	7	0x140150f83	0x140150f97	0x140151273	0x140150fa4
9	MAP_SKY	0x1403661f8	7	0x14015127e	0x14015128e	0x140151297	0x1401512e7
10	MAP_SKY2	0x140366200	8	0x1401512a2	0x1401512b2	0x1401512bb	0x1401512e7
11	MAP_SKY3	0x140366210	8	0x1401512c6	0x1401512da	0x14015142f	0x1401512e7
12	MAPMARK_MARK	0x140363c40	12	0x140151440	0x14015144f	0x140151458	0x1401514aa
13	MAPMARK_RULER1	0x140363c60	14	0x140151464	0x140151474	0x14015147d	0x1401514aa
14	MAPMARK_DEVIDER1	0x140363c70	16	0x140151489	0x14015149d	0x1401515d6	0x1401514aa
15	MAPMARK_RULER2	0x1403638b0	14	0x1401515e2	0x1401515f6	0x140151b47	0x140151603
16	MAPMARK_DEVIDER2	0x1403638c0	16	0x140151b53	0x140151b67	0x14015215c	0x140151b74
17	BRIEFING_CIRCLE	0x140353c08	15	0x140152168	0x14015217c	0x140152296	0x140152189
18	MISSILE_MARK	0x140364558	12	0x1401522a2	0x1401522b5	0x140152926	0x1401522c2
19	MAPMODE_RADAR_DISPLAY	0x140366258	21	0x140152932	0x140152946	0x140152b32	0x140152953
20	MAPMODE_IRST_SCOPE	0x140366270	18	0x140152b3e	0x140152b4e	0x140152bae	0x140152b57
21	MAPMODE_IRST_WATERFALL	0x140366288	22	0x140152bba	0x140152bce	0x140152ec5	0x140152bdb
22	MAPMODE_ELINT_PNL	0x1403662a0	17	0x140152ed1	0x140152ee5	0x140152f6c	0x140152eee
23	MAPMODE_ELINT_LIGHTS	0x1403662b8	20	0x140152f78	0x140152f8c	0x14015352c	0x140152f99
24	RADIO_ENIGMA	0x140363fd8	12	0x140153538	0x14015354b	0x140153648	0x140153558
25	EDC_TEST_DIF	0x14035c9c8	12	0x140153654	0x140153667	0x14015372e	0x140153674
26	TARKHAN_HELP	0x140363f48	12	0x14015373a	0x14015374d	0x14015395b	0x14015375a
27	SUBSYSTEM	0x1403662f0	9	0x140153967	0x14015397b	0x140153c99	0x140153988
28	TITLE_FRAME	0x140366300	11	0x140153ca5	0x140153cb9	0x140153d65	0x140153cc6
29	TITLE_COUNTER	0x140366320	13	0x140153d71	0x140153d85	0x1401545fa	0x140153d92
30	TITLE_MARK	0x140366340	10	0x14015460b	0x14015461e	0x1401547f9	0x14015462b
31	BRIEFING_COUNTER	0x14035a100	-	helper	0x140154803	0x140154d57	0x140154810
32	END_BRIEFING_TRAJ	0x14035a120	-	helper	0x140154d61	0x140156bb8	0x140154d6e
33	TUTORIAL_CORE_ESC_ALARM	0x14035a350	-	helper	0x140156bc2	0x140156ddb	0x140156bcf
34	FUEL_BUY_MAP	0x1403663c8	-	helper	0x140156de5	0x14015743d	0x140156df2
```

Identifiers 1–30 are compared inline with the length test + `memcmp` `0x14033659a` (a
`JMP qword ptr [0x140351628]` IAT thunk). Identifiers 31–34 call
`stringCompLengthAndContent` `0x140004a70`, which performs the same three steps itself
(`strlen(literal)` → `capacity<0x10 ? &guid : *guid` → `length == n` → `memcmp`) and returns
`bool`; the caller only does `TEST AL,AL / JZ next`. There is no length compare instruction at
those four sites. The chain is linear; hop *n*'s `next` is hop *n+1*'s entry, and hop 34's
`JZ` target is the epilogue itself (`0x140156dec` → `0x14015743d`).

### Grouped view

| group | identifiers | bodies | notes |
|---|---|---|---|
| clock/alerts | `MAPMODE_CLOCK_HR` | 1 (`0x14014f476`) | body builds the inline `"TUTORIAL"` temp at `RBP+0x7a0` and tests `Get_Profile_()->+0x2f8` against `0.0` (field meaning: E2) |
| ship description | `SHIPDESC_MODULE` | 1 (`0x14014f98c`) | `" "` split at `0x140352a18`, `flash_large_shadow` |
| inventory / loot | `INV_SLOT`, `LOOT_BOX`, `LOOT_BUTTON`, `DESC_MAIN` | 4 (`0x14014fc97`, `0x1401503ba`, `0x14015085a`, `0x140150eb7`) | `LOOT_BUTTON` holds the highlighted-element colour select at `0x140150934` |
| map layers | `MAP_CHART`, `MAP_MAP`, `MAP_SKY`, `MAP_SKY2`, `MAP_SKY3` | 3 (`0x140150f6e`, `0x140150fa4`, `0x1401512e7`) | the three sky names share one body; colour writes `0x140151253` / `0x14015141a` |
| map marks | `MAPMARK_MARK`, `MAPMARK_RULER1`, `MAPMARK_DEVIDER1`, `MAPMARK_RULER2`, `MAPMARK_DEVIDER2`, `BRIEFING_CIRCLE` | 4 (`0x1401514aa`, `0x140151603`, `0x140151b74`, `0x140152189`) | first three share one body |
| missile | `MISSILE_MARK` | 1 (`0x1401522c2`) | looks `MAPMODE_MISSILE_SW` up with `Gui_FindElements` at `0x140152450` (a lookup, not a dispatch key) |
| instruments | `MAPMODE_RADAR_DISPLAY`, `MAPMODE_IRST_SCOPE`, `MAPMODE_IRST_WATERFALL`, `MAPMODE_ELINT_PNL`, `MAPMODE_ELINT_LIGHTS`, `RADIO_ENIGMA` | 6 | `ELINT_LIGHTS` looks `RADIO_PANEL` up with `FindGuiElement` at `0x140152fb3` |
| misc widgets | `EDC_TEST_DIF`, `TARKHAN_HELP`, `SUBSYSTEM` | 3 | `EDC_TEST_DIF` label text is `"DIFFICULTY "` at `0x1403662e0` |
| titles/counters | `TITLE_FRAME`, `TITLE_COUNTER`, `TITLE_MARK`, `BRIEFING_COUNTER` | 4 | `TITLE_FRAME` draws the `"CAMERA_FOLLOW"` string at `0x140153d49` |
| large blocks | `END_BRIEFING_TRAJ`, `TUTORIAL_CORE_ESC_ALARM`, `FUEL_BUY_MAP` | 3 | `END_BRIEFING_TRAJ` = 1 476 instructions |

### Exit sites per branch

All exits jump to the epilogue `0x14015743d` unless marked `→438` (`0x140157438`, tail
`String_Tidy`). Machine-checked [code]; 73 body exits + the gate jump `0x14014f42f` + the entry
`RET` `0x14014f373` = 75.

| branch | exit sites |
|---|---|
| `MAPMODE_CLOCK_HR` | `0x14014f55f`, `0x14014f95b` |
| `SHIPDESC_MODULE` | `0x14014fc66` →438 |
| `INV_SLOT` | `0x14014fcd3`, `0x14014fcdc`, `0x14014fce5`, `0x14015034f`, `0x140150389` |
| `LOOT_BOX` | `0x1401503c4`, `0x1401503d1`, `0x140150829` |
| `LOOT_BUTTON` | `0x140150864`, `0x1401509ed` |
| `DESC_MAIN` | `0x140150ec1`, `0x140150f45` |
| `MAP_CHART` | `0x140150f73` |
| `MAP_MAP` | `0x14015126e` |
| `MAP_SKY*` | `0x140151401`, `0x14015142a` |
| `MAPMARK_*1` | `0x1401514c6`, `0x1401515d1` →438 |
| `MAPMARK_RULER2` | `0x14015160d`, `0x1401519a5`, `0x1401519b2`, `0x140151b42` |
| `MAPMARK_DEVIDER2` | `0x140151b7e`, `0x140151fba`, `0x140151fc7`, `0x140152157` |
| `BRIEFING_CIRCLE` | `0x140152207`, `0x140152233`, `0x140152291` |
| `MISSILE_MARK` | `0x1401522cc`, `0x1401527fa`, `0x140152921` |
| `MAPMODE_RADAR_DISPLAY` | `0x14015295d`, `0x140152a43`, `0x140152b2d` |
| `MAPMODE_IRST_SCOPE` | `0x140152b61`, `0x140152ba9` |
| `MAPMODE_IRST_WATERFALL` | `0x140152be5`, `0x140152ec0` |
| `MAPMODE_ELINT_PNL` | `0x140152ef8`, `0x140152f67` |
| `MAPMODE_ELINT_LIGHTS` | `0x140152fa0`, `0x140152fad`, `0x140152fc2`, `0x140152fdf`, `0x140153527` |
| `RADIO_ENIGMA` | `0x1401535d5`, `0x140153643` |
| `EDC_TEST_DIF` | `0x140153729` →438 |
| `TARKHAN_HELP` | `0x140153956` |
| `SUBSYSTEM` | `0x140153c38`, `0x140153c86`, `0x140153c94` |
| `TITLE_FRAME` | `0x140153cec`, `0x140153d60` |
| `TITLE_COUNTER` | `0x1401545f5` |
| `TITLE_MARK` | `0x140154716` |
| `BRIEFING_COUNTER` | `0x140154d07`, `0x140154d2e`, `0x140154d52` |
| `END_BRIEFING_TRAJ` | `0x1401562b5`, `0x14015668c`, `0x140156692`, `0x140156ab9`, `0x140156bb3` |
| `TUTORIAL_CORE_ESC_ALARM` | `0x140156ca1`, `0x140156dd6` |
| `FUEL_BUY_MAP` | `0x140156dec`, `0x140156dfc`, `0x140156e09` (falls into `0x14015743d`) |
| gate (not a branch) | `0x14014f42f` |

## Counts and discrepancies

Measured on the live program [code]:

| quantity | count |
|---|---|
| dispatch identifiers | **34** (30 + 4) |
| inline `memcmp` compares (`0x14033659a`) | **30** |
| `stringCompLengthAndContent` compares (`0x140004a70`) | **4** |
| distinct branch bodies | **30** (sky ×3 and mark ×3 each share one) |
| `CALL` instructions in the body | 725 (116 distinct targets) |
| exits: `-> 0x14015743d` / `-> 0x140157438` / `-> 0x1401574a4` | **71 / 3 / 1** |
| instructions | 6 642 (6 643 decoded incl. trailing `INT3`) |

Reconciliation:

* **The maintainer's "30-branch `if / else if` chain" is right about the inline compares and
  wrong about the total.** Exactly 30 hops use `memcmp`; the chain then continues for four more
  identifiers on a different helper. A reader who stops at the 30th `memcmp` would believe
  `BRIEFING_COUNTER`, `END_BRIEFING_TRAJ`, `TUTORIAL_CORE_ESC_ALARM` and `FUEL_BUY_MAP` are
  absent from the switch. They are present at `0x1401547f9`, `0x140154d57`, `0x140156bb8`,
  `0x140156ddb`.
* **The prior note's "~70 branches / 71 epilogue jumps" counted exit jumps, not branches.**
  71 jumps reach `0x14015743d`, but they come from 30 bodies' early-outs and ends (some bodies
  return from 4–5 places: `INV_SLOT` and `MAPMODE_ELINT_LIGHTS` have 5 each, `MAPMARK_RULER2`
  and `MAPMARK_DEVIDER2` 4 each). Three more return through `0x140157438` (a `String_Tidy` call
  followed by the epilogue) and one through the bare `RET` at `0x1401574a4`. So 75 exits,
  30 bodies.
* **The prior note's ~55 "identifiers with a branch" mixes dispatch keys with strings used
  inside bodies.** Only the 34 literals above are compared against `guid` at function scope.
  `ALERT_HINT1/2/3`, `PARTS`, `$`, `coin_small_01`, `loot_bar`, `gui_red_opaq`, `gui_hud_opaq`,
  `vcr_*`, `HR`, `%2.1f `, `%i km`, `%2.1f hr`, `%2.1f hr ago`, `alarm_small_07`,
  `dinpro_*`, `flash_large*`, `%i`, `"DIFFICULTY "`, `"RF# 84344 "`, `":"`, `"0"`,
  `" FUEL STORAGE"`, `"FUEL TANKS "`, `"%"`, `RADIO_PANEL`, `MAPMODE_MISSILE_SW`,
  `CAMERA_FOLLOW`, `DETECTION_RANGE`, `BRM_MAIN/RDR/MAIN2`, `AEW`, `V01`, `STG2`, `STG01`,
  `TRACKED`, `SPD %i`, `MSS %i`, `RNG %i`, `ALT %i` are arguments of drawing, lookup,
  formatting or concat calls *inside* a body. `TITLE_MARK`'s own body even re-looks-up
  `"TITLE_MARK"` through `Gui_FindElements` at `0x140154647`.
* `0x1401573bd` and `0x1401571c9` are **not** compares. `0x1401571c9` is
  `LEA RDX,["FUEL STORAGE"]` as the source argument of `EscadraName_AssignFromCStr`
  `0x140015390` (guarded by `CMP dword ptr [RBX+0x25c],4`), and `0x1401573bd` is
  `LEA RDX,["FUEL TANKS "]` as the appended literal of `String_ConcatCStrIntoResult`
  `0x1400115e0`. Both are inside the `FUEL_BUY_MAP` body, which begins at `0x140156df2`.
* Counts from the API differ slightly from the direct scan: `get_function_signature` reports
  `call_count 690` while the instruction scan sees 725 `CALL` instructions. The 35-call gap was
  not investigated; the scan number is the one used here.

## Artifacts: SSO, stack frame, inverted branches

### Stack frame and prologue

The function has **no plain `SUB RSP,imm`.** It does `MOV EAX,0x1170 / CALL _alloca_probe
(0x140334880) / SUB RSP,RAX`, then `LEA RBP,[RSP-0x1070]`, i.e. a 0x1170-byte probed frame with
the frame pointer 0x1070 bytes below the post-prologue stack. `RSP` after the probe is
`RBP-0x100`, ten XMM saves sit at `RSP+0x10d0..0x1160`, the `/GS` cookie at `RBP+0xfc0`, and
the epilogue at `0x14015743d` does `MOV RCX,[RBP+0xfc0] / XOR RCX,RSP / CALL 0x1403345a0`,
then `LEA R11,[RSP+0x1170] / MOVAPS XMM6..XMM15 / MOV RSP,R11 / POP R15..RBP / RET`.

`0x1403345a0` is **`__security_check_cookie`**, not `FastFail`: it compares against
`[0x1403c2e38]`, does the `ROL RCX,0x10` / `TEST CX,0xffff` fast path, and jumps to
`0x140334908` on failure. Its Ghidra name `FastFail?` is a misnomer.

The "~250 stack variables" figure is not verifiable from disassembly and should be dropped or
marked `[guess]`. What is verifiable is the frame size and the temp-string slots: about two
dozen distinct 0x20-byte objects at `RBP+0x4e8, 0x540, 0x6a0, 0x6c0, 0x6e0, 0x7a0, 0x8a0,
0x8c0, 0x900, 0x920, 0x960, 0x9a0, 0xa00, 0xa20, 0xa60, 0xac0, 0xb20, 0xb80, 0xc00, 0xca0,
0xd40, 0xdc0, 0xe20, 0xea0, 0xec0`.

### Inlined `std::string` (SSO)

`EscadraName` is MSVC `std::string`-shaped: buffer `+0x0`, `length +0x10`,
`maxLength +0x18`, and the SSO threshold is 15 (`CMP ...,0x10`). Both compare mechanisms and
`stringCompLengthAndContent` use exactly that layout, which is why the same three-instruction
"is it heap?" test opens all 30 inline hops and every string read inside the bodies.

The clearest single exhibit is the `"TUTORIAL"` literal inside the `MAPMODE_CLOCK_HR` body:

```text
14014f48f  MOV [RBP+0x7b8],0xf          ; maxLength = 15 (SSO)
14014f49a  MOV [RBP+0x7b0],0x8          ; length = 8
14014f4a5  MOV RAX,0x4c4149524f545554   ; "TUTORIAL" in one 64-bit immediate
14014f4af  MOV [RBP+0x7a0],RAX          ; straight into the SSO buffer
```

That 8-byte immediate written into the 16-byte union is where a decompiler's `CONCAT71(...)`
comes from: the reconstructed 64-bit value is the SSO characters, not a pointer. Likewise the
`char *******` locals in the maintainer's excerpt are these 32-byte temp objects mis-typed by
type propagation; the machine code shows ordinary `EscadraName` temporaries whose destructor is
`String_Tidy` `0x140006d70` (45 calls). **Which decompiler local name maps to which frame slot
was not read** — that needs a decompile, which is still off-limits.

Three bodies (`SHIPDESC_MODULE` at `0x14014fc66`, the `MAPMARK_MARK` group at `0x1401515d1`,
`EDC_TEST_DIF` at `0x140153729`) `JMP 0x140157438`, i.e. into the tail
`CALL String_Tidy` at `0x140157438` immediately before the cookie check. That is the temporary
`EscadraName` destructor, and it is why the function has a second epilogue entry point.

### Inverted compares and "bodies at the bottom"

Two identifier groups invert the test so the body sits **below** the group's compares:

* `MAP_SKY` `0x14015128e`, `MAP_SKY2` `0x1401512b2` end with `TEST EAX,EAX / JZ 0x1401512e7`,
  and `MAP_SKY3` `0x1401512da` ends with `JNZ 0x14015142f` then falls **backwards** into
  `0x1401512e7`.
* `MAPMARK_MARK` `0x14015144f` and `MAPMARK_RULER1` `0x140151474` end with
  `TEST EAX,EAX / JZ 0x1401514aa`; `MAPMARK_DEVIDER1` `0x14015149d` ends with
  `JNZ 0x1401515d6` and falls through into `0x1401514aa`.

Those five compares are the only inverted ones. The input document's claim that
`MAPMODE_CLOCK_HR`, `EDC_TEST_DIF` and `END_BRIEFING_TRAJ` are "inverted, body at bottom" is
wrong at the machine level: `0x14014f476`, `0x140153674` and `0x140154d6e` each directly follow
their own compare. Their "bottom of the else" appearance is a decompiler rendering of the
early-return chain, not a second code path.

### Highlighted-element division idiom

The pattern the maintainer quotes is real and appears at 6 sites in 3 branches: four in
`LOOT_BUTTON` (`0x14015090d`, `0x140150b40`, `0x140150d11`, `0x140150dac`), one in
`MAPMARK_RULER2` (`0x140151980`, magic `0x140151987`) and one in `MAPMARK_DEVIDER2`
(`0x140151f95`, magic `0x140151f9c`):

```text
140151979  MOV RCX,[0x1439e9390]        ; vector end
140151980  SUB RCX,[0x1439e9388]        ; vector begin
140151987  MOV RAX,-0x7777777777777777  ; signed div by 240 (0xf0)
140151991  IMUL RCX
140151994  ADD RDX,RCX
140151997  SAR RDX,0x7
14015199e  ... sign fixup ...
1401519a5  JZ  0x14015743d              ; count == 0 -> return
1401519ab  CMP [0x1403c0d58],R15        ; g_pHighlightedGuiElement == this?
1401519b2  JNZ 0x14015743d              ; not highlighted -> return; else tooltip block
```

`0x1439e9388`/`0x1439e9390` are a vector of 0xf0-byte records; the 2026-12-07 note identifies
0x1439e9388 as the begin pointer of the **input-device** vector (mouse first, then joysticks at
0xf0 bytes each), which matches the stride the magic divides by. `0x1403c0d58` does carry the
symbol `g_pHighlightedGuiElement` [code: symbol lookup]. In `LOOT_BUTTON` the same result picks
a colour: `R12D = -1` (white) when highlighted, else `[R15+0xa8c]` (`GUI.fontcolor`). The
maintainer's description is right in substance; the vector is *not* a GUI-element list.

### TLS-guarded statics

`END_BRIEFING_TRAJ` holds **14** `_Init_thread_header` guards (14 `CALL 0x140334754`, 14
`CALL 0x1403346f4`, 5 `atexit`), interleaved with the stage setup rather than consecutive:

```text
0x140154d9c 0x1439e8078   0x140154f0e 0x1439e8138   0x140155012 0x1439e81b0
0x140154dd3 0x1439e8088   0x140154f45 0x1439e8148   0x140155049 0x1439e81e8
0x140154e0a 0x1439e80b8   0x140154f7c 0x1439e8168   0x140155091 0x1439e81f8
0x140154e58 0x1439e80f0   0x140154fca 0x1439e81a0   0x1401550c8 0x1439e8208
0x140154ea0 0x1439e8100
0x140154ed7 0x1439e8110
```

Each guard is the standard MSVC `static`-local prologue: `CMP dword ptr [guard],EAX / JLE
already-initialised / LEA RCX,[guard] / CALL _Init_thread_header`, with `_Init_thread_footer`
at the end of the initialiser and `atexit(guard)` where the object needs destruction. So "14
TLS-guarded statics" is confirmed; "14 consecutive TLS guard blocks" is not — only five of the
14 register an `atexit` destructor.

### Other MSVC artifacts visible at 1.163

| artifact | where | note |
|---|---|---|
| `_alloca_probe` frame | `0x14014f39e` | probed 0x1170 frame, no `SUB RSP,imm` |
| `/GS` cookie + `__security_check_cookie` | `0x14014f3fe`, `0x140157447` | `0x1403c2e38`, failure path `0x140334908` |
| `char *******` locals | frame slots listed above | 32-byte `EscadraName` temps; exact decompiler names **not read** |
| `CONCAT71` | `0x14014f4a5` and siblings | 8-byte SSO immediate, e.g. `"TUTORIAL"` |
| `_invalid_parameter_noinfo_noreturn` | 13 sites | `std::string` `_Deallocate` alignment check (`>= 0x1000`) |
| `free` | 22 sites | heap `EscadraName` buffers |
| `String_Tidy` | 45 sites | `EscadraName` destructor/clear |
| `0x140006f20` | `0x140154711` | `vector<CHN*>` destructor for `TITLE_MARK`'s temp list at `RBP+0x1e8` |

## Corrections to the input document

1. **"30-branch chain"** — 30 is the number of `memcmp` hops, not the number of branches.
   1.163 has **34** dispatch identifiers and **30** distinct bodies; `memcmp` count at
   `0x14033659a` = 30, helper count at `0x140004a70` = 4. The four extra hops are at
   `0x140154803`, `0x140154d61`, `0x140156bc2`, `0x140156de5`.
2. **"71 jumps to the epilogue, ~70 branches"** — 71 jumps do reach `0x14015743d`, but they are
   75 exit jumps from 30 bodies. Branches ≠ exits; `INV_SLOT` alone returns from five places
   (`0x14014fcd3`, `0x14014fcdc`, `0x14014fce5`, `0x14015034f`, `0x140150389`).
3. **`param_1` type mismatch (§2.A)** — obsolete. The parameter is `GUI *` as of the
   maintainer's retype; `GUI.base : Body` is at `+0x0` and `sizeof(Body) = 0xa40`, so the
   identifier field at `+0xa40` is `GUI.guid`, not "`param_1 + 1`". The offsets in the
   document are nonetheless correct.
4. **`+0x95c` "Vec2 at `Body + 0x95c`"** — the offset is right but the field is still
   `undefined[103]` at `Body+0x949` in the current struct, so the decompiler artifact
   `field159_0x949 + 0x13` survives the retype. Defining a `Vec2` there is still a valid
   cleanup proposal.
5. **"Inverted branches: `MAPMODE_CLOCK_HR`, `EDC_TEST_DIF`, `END_BRIEFING_TRAJ`"** — wrong.
   The only inverted compares are in the `MAP_SKY*` and `MAPMARK_*1` groups (`0x14015128e`,
   `0x1401512b2`, `0x1401512da`, `0x14015144f`, `0x140151474`, `0x14015149d`). The three named
   bodies directly follow their compares.
6. **"`DIFFICULTY` is an identifier"** (`00-element-render-pass.md` §3.2) — the identifier is
   **`EDC_TEST_DIF`** (`0x14035c9c8`, len 12). `"DIFFICULTY "` at `0x1403662e0` is the label
   text formatted inside that body at `0x1401536b4`.
7. **"`FUEL STORAGE` / `FUEL TANKS` have a branch (compare at `0x1401573bd`)"** — no compare.
   `0x1401571c9` and `0x1401573bd` are string *arguments* inside `FUEL_BUY_MAP`
   (`0x140156df2`).
8. **`ALERT_HINT1/2/3`, `MAPMODE_MISSILE_SW`, `RADIO_PANEL`, `CAMERA_FOLLOW`,
   `DETECTION_RANGE`, `BRM_*`, `AEW`, `V01`, `STG2`, `STG01`, `TRACKED`, `SPD/MSS/RNG/ALT %i`**
   are not dispatch keys. They are looked up, drawn, or concatenated inside bodies:
   `0x14014f734/0x14014f7e3/0x14014f88e` (hints), `0x140152450` (`Gui_FindElements`),
   `0x140152fb3` (`FindGuiElement`), `0x140153d49` (text), `0x140156cde` (label),
   `0x1401551da/0x140155241/0x14015536a` (4th-argument names), `0x14015561f` etc. (formats).
9. **"14 consecutive TLS guard blocks"** — 14 guards, interleaved from `0x140154d9c` to
   `0x1401550c8`; only 5 also call `atexit`.
10. **"`FastFail?`"** — `0x1403345a0` is `__security_check_cookie`; the fail path is
    `0x140334908`.
11. **"the highlighted-element check divides a GUI element vector"** — the divided vector is
    the 0xf0-stride input-device vector at `0x1439e9388`; the compared global is
    `g_pHighlightedGuiElement` `0x1403c0d58`. Six sites, three branches, as the document says.
12. **"~250 stack variables"** — unverifiable from disassembly; frame is 0x1170 with ~24
    visible 0x20-byte temp slots. Mark `[guess]` or drop.

## Confirmed / uncertain

Confirmed [code]:

1. Entry `0x14014f370`; null `this` returns through the bare `RET` at `0x1401574a4` before the
   prologue; non-GUI nodes leave through `0x14015743d` from the gate at `0x14014f42f`.
2. The gate is `(*(u32*)(node+0x28) & 0x4000f) == 0x4000f`.
3. Identifier = `GUI.guid` at `+0xa40` (`EscadraName`, 32 bytes, `buffer/length/maxLength` at
   `+0x0/+0x10/+0x18`), read once into `RDI` (capacity), `R12` (length), `RBX` (`&guid`).
4. 34 dispatch identifiers in the order of the table; 30 use inline length+`memcmp`
   `0x14033659a`, 4 use `stringCompLengthAndContent` `0x140004a70`.
5. 30 distinct bodies; `MAP_SKY`/`MAP_SKY2`/`MAP_SKY3` share `0x1401512e7`;
   `MAPMARK_MARK`/`RULER1`/`DEVIDER1` share `0x1401514aa`.
6. 75 exits: 71 → `0x14015743d`, 3 → `0x140157438` (tail `String_Tidy`), 1 → `0x1401574a4`.
7. Epilogue `0x14015743d`: cookie check at `0x140157447` (`__security_check_cookie`
   `0x1403345a0`, cookie `0x1403c2e38`), XMM restore, `MOV RSP,R11`, `POP` ×5, `RET`.
8. Frame is a probed 0x1170-byte `_alloca_probe` frame; `RBP = RSP-0x1070` after the probe.
9. 14 TLS-guarded statics inside `END_BRIEFING_TRAJ` at the guard addresses listed.
10. `g_pHighlightedGuiElement` is `0x1403c0d58`; the 0xf0 division appears at 6 sites in
    `LOOT_BUTTON`, `MAPMARK_RULER2`, `MAPMARK_DEVIDER2`.

Uncertain / not read:

* Which decompiler local (`local_938`, `local_918`, `local_8d8`) maps to which frame slot —
  requires a decompile, still not attempted.
* The 35-call difference between `call_count 690` (API) and 725 `CALL` instructions (scan).
* Whether `GUI.guid` is written by the element constructor's name argument — the writer is
  outside this function and was not chased.
* The exact semantics of each of the 30 bodies (E2/E3's assignment). The table records only
  the body's first instruction and the literals it touches.
* `0x1439e9388` being the *input-device* vector is inherited from the 2026-12-07 note, not
  re-derived here.
* Whether the 4 helper-compared identifiers behave identically to the 30 inline ones (same
  helper body, so yes by construction, but no caller-level test was run).

## Remaining questions

1. Who assigns `GUI.guid`, and is it ever mutated after construction? (Affects whether a mod can
   re-key an element into a vanilla branch.)
2. Do the two shared bodies (`MAP_SKY*`, `MAPMARK_*1`) distinguish the matched name afterwards
   through `+0xa40`, and how? Not read.
3. `TITLE_MARK`'s temp `vector<CHN*>` at `RBP+0x1e8`: `Gui_FindElements` is the presumed
   producer (the destructor `0x140006f20` is confirmed at `0x140154711`), but the build order
   inside the body was not followed.
4. The `CMP [RBX+0x25c],4` guard before the `"FUEL STORAGE"` assignment at `0x1401571c0` — field
   `+0x25c` was not identified.
