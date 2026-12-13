# Ghidra implementation: `Body`/`GUI` fields (1.163)

Program `Highfleet.exe.unpacked.exe` **v1.163**, project `HighfleetServer`, image base
`0x140000000`. Kata `0cdv`. Agent G2: structure fields only (no functions, no vtable slots).
Read-only verification plus the authorized field mutations listed below. Nothing was saved
(`save_program` is the parent's job).

Input guide: `/home/maksim/Development_Highfleet/custom_gui_agent_guide.md`.
Evidence tags: `[code]` = instruction read in 1.163 at the cited address; `[note]` = a
sibling RE note, not re-read in this pass; `[guess]` = inference.

Every offset below is the byte offset in the named structure. `Body` and `GUI` both live at
`/_Body/Body` and `/_GUI/GUI`. Size check before and after: `Body` 2624 B (`0xA40`), `GUI`
3696 B (`0xE70`), `Sprite` 424 B (`0x1A8`), `EscadraName` 32 B. Unchanged.

## 1. Initial layouts (before this pass)

### `Body` (2624 B) — full

```text
Offset | Size | Type                 | Name
-------+------+----------------------+-----
     0 |  296 | Node                 | base
   296 |    4 | float                | positionX
   300 |    4 | float                | positionY
   304 |    4 | float                | velocityX
   308 |    4 | float                | velocityY
   312 |    4 | float                | angle
   316 |    4 | float                | angleVelocity
   320 |   40 | undefined[40]        | (unnamed)
   360 |    8 | b2Fixture *          | b2f
   368 |    8 | undefined8           | (unnamed)
   376 |    8 | b2Body *             | b2b
   384 |    8 | undefined8           | (unnamed)
   392 |    4 | int                  | partIndex
   396 |    4 | undefined[4]         | (unnamed)
   400 |   32 | EscadraName          | oid
   432 |    4 | int                  | b2bstate
   436 |    4 | undefined[4]         | (unnamed)
   440 |    8 | ISerializable *      | mesh
   448 |    8 | ulonglong            | meta
   456 |    8 | ulonglong            | material
   464 |    4 | float                | density
   468 |    4 | float                | friction
   472 |    4 | float                | mass
   476 |    4 | float                | dragLinear
   480 |    4 | float                | dragAngle
   484 |    4 | float                | gravityScale
   488 |    8 | undefined[8]         | (unnamed)
   496 |    4 | int                  | layer
   500 |    8 | undefined[8]         | (unnamed)
   508 |    1 | byte                 | bullet
   509 |    7 | undefined[7]         | (unnamed)
   516 |    4 | int                  | side
   520 |    1 | byte                 | isPhysicUpdate
   521 |    3 | undefined[3]         | (unnamed)
   524 |    4 | float                | radius
   528 |    4 | float                | centerX
   532 |    4 | float                | centerY
   536 |   24 | undefined[24]        | (unnamed)      <-- holds size 0x218/0x21c
   560 |    8 | DLL<Joint> *         | joints
   568 |    8 | longlong             | jointCount
   576 |    8 | undefined[8]         | (unnamed)
   584 |    4 | float                | alignment
   588 |    4 | float                | refuelCounter
   592 |    8 | longlong             | aimerCreatureId
   600 |    1 | byte                 | survivorsPenalty
   601 |    1 | byte                 | isRightDirection
   602 |   22 | undefined[22]        | (unnamed)
   624 |   32 | EscadraName          | shipConvertionError
   656 |   40 | undefined[40]        | (unnamed)
   696 |    4 | int                  | collisions
   700 |    4 | undefined[4]         | (unnamed)
   704 |    4 | float                | ttl
   708 |    4 | float                | ttlDesolveTime
   712 |    4 | float                | health
   716 |    4 | float                | healthMax
   720 |    1 | byte                 | healthLock
   721 |    3 | undefined[3]         | (unnamed)
   724 |    4 | float                | contamination
   728 |    4 | undefined[4]         | (unnamed)
   732 |    4 | float                | explosivePower
   736 |    4 | float                | armorPiercing
   740 |    4 | int                  | explosiveType
   744 |    4 | float                | explosiveTemperature
   748 |   72 | undefined[72]        | (unnamed)
   820 |    4 | float                | burnHp
   824 |   24 | CVec<ISerializable>  | routs
   848 |   24 | CVec<ISerializable>  | slots
   872 |    8 | ulonglong            | slotType
   880 |   24 | CVec<int>            | spasmcode
   904 |    4 | undefined[4]         | (unnamed)
   908 |    4 | float                | collisionSensor
   912 |   48 | undefined[48]        | (unnamed)
   960 |    4 | float                | (unnamed)
   964 |    4 | int                  | logic
   968 |    1 | byte                 | logicActive
   969 |    3 | undefined[3]         | (unnamed)
   972 |    4 | uint                 | logicState
   976 |    4 | float                | logicF1
   980 |    4 | float                | logicF2
   984 |    4 | float                | logicF3
   988 |    4 | float                | logicF4
   992 |    4 | undefined[4]         | (unnamed)
   996 |    4 | int                  | logicI1
  1000 |    4 | int                  | logicI2
  1004 |    4 | int                  | logicI3
  1008 |    4 | int                  | logicI4
  1012 |    4 | undefined[4]         | (unnamed)
  1016 |   32 | EscadraName          | logicS1
  1048 |  192 | undefined[192]       | (unnamed)
  1240 |   24 | Link                 | logicL1Saved
  1264 |   24 | CVec<int>            | logicEditor
  1288 |   24 | CVec<float>          | sectors
  1312 |  648 | undefined[648]       | (unnamed)
  1960 |    4 | int                  | count
  1964 |    1 | byte                 | isLoot
  1965 |    1 | byte                 | isBlueprint
  1966 |    1 | undefined[1]         | (unnamed)
  1967 |    1 | byte                 | isWheel
  1968 |    1 | byte                 | isLeg
  1969 |   71 | undefined[71]        | (unnamed)
  2040 |    8 | double               | mdl_fuel
  2048 |    4 | float                | mdl_fss
  2052 |    4 | int                  | mdl_crew
  2056 |    4 | int                  | mdl_side
  2060 |   44 | undefined[44]        | (unnamed)
  2104 |    4 | float                | mdl_pump
  2108 |    4 | float                | mdl_turbine
  2112 |    8 | undefined[8]         | (unnamed)
  2120 |    4 | float                | mdl_covered
  2124 |    4 | int                  | weaponType
  2128 |    4 | int                  | weaponAmmo
  2132 |    4 | int                  | weaponAmmoExtra
  2136 |    4 | int                  | weaponAmmoAmount
  2140 |    4 | int                  | weaponAmmoExtraAmount
  2144 |   23 | undefined[23]        | (unnamed)
  2167 |    1 | byte                 | rescueExplosive
  2168 |    1 | byte                 | rescueFlameable
  2169 |    1 | byte                 | rescueRadioactive
  2170 |    1 | byte                 | rescueToxic
  2171 |    1 | byte                 | rescueScare
  2172 |    8 | undefined[8]         | (unnamed)
  2180 |    1 | byte                 | isCrtScreen
  2181 |    3 | undefined[3]         | (unnamed)
  2184 |    4 | int                  | repairType
  2188 |    4 | int                  | repairPos
  2192 |    1 | byte                 | craftActivated
  2193 |   39 | undefined[39]        | (unnamed)
  2232 |    8 | Sprite *             | mask
  2240 |   24 | CVec<ISerializable>  | sprites
  2264 |    4 | int                  | stage
  2268 |   16 | undefined[16]        | (unnamed)
  2284 |    1 | byte                 | meshRender
  2285 |    3 | undefined[3]         | (unnamed)
  2288 |    4 | uint                 | meshColor
  2292 |    1 | byte                 | maskMesh
  2293 |    3 | undefined[3]         | (unnamed)
  2296 |    4 | float                | opacity
  2300 |   16 | undefined[16]        | (unnamed)
  2316 |    4 | float                | z
  2320 |    4 | undefined[4]         | (unnamed)
  2324 |    4 | int                  | scalemodeMax
  2328 |    4 | int                  | scalemodeMin
  2332 |    1 | byte                 | gui
  2333 |    1 | byte                 | scalable
  2334 |    1 | byte                 | shakeEnabled
  2335 |    1 | byte                 | issuperlay
  2336 |    4 | float                | scaleX
  2340 |    4 | float                | scaleY
  2344 |    1 | byte                 | notaproximate
  2345 |    1 | byte                 | renderlines
  2346 |    2 | undefined[2]         | (unnamed)
  2348 |    4 | float                | lightPow
  2352 |    4 | float                | lightShiftX
  2356 |    4 | float                | lightShiftY
  2360 |    4 | float                | lightDirX
  2364 |    4 | float                | lightDirY
  2368 |    4 | float                | lightDirectional
  2372 |    4 | float                | shadow
  2376 |    1 | byte                 | (unnamed)
  2377 |  103 | undefined[103]       | (unnamed)      <-- holds 0x958..0x98c
  2480 |    8 | ulonglong            | floorType
  2488 |    4 | int                  | floor
  2492 |    4 | int                  | tileGroup
  2496 |    4 | int                  | tileScript
  2500 |   60 | undefined[60]        | (unnamed)
  2560 |    4 | float                | lightColorR
  2564 |    4 | float                | lightColorG
  2568 |    4 | float                | lightColorB
  2572 |    4 | float                | lightColorA
  2576 |    4 | float                | lightFade
  2580 |    4 | float                | ambient
  2584 |    4 | float                | tgPrice
  2588 |    4 | undefined[4]         | (unnamed)
  2592 |    8 | AircraftLogic *      | aircraftLogic
  2600 |    4 | float                | edRotate
  2604 |    8 | undefined[8]         | (unnamed)
  2612 |    4 | int                  | helpIndex
  2616 |    1 | byte                 | focusable
  2617 |    1 | byte                 | dragable
  2618 |    1 | byte                 | slideable
  2619 |    1 | byte                 | wheelable
  2620 |    1 | byte                 | selectable
  2621 |    1 | byte                 | deletable
  2622 |    2 | undefined[2]         | (unnamed)
```

### `GUI` (3696 B) — full

```text
Offset | Size | Type                 | Name
-------+------+----------------------+-----
     0 | 2624 | Body                 | base
  2624 |   32 | EscadraName          | guid                       (0xa40)
  2656 |   32 | EscadraName          | valueStr                   (0xa60)
  2688 |    4 | float                | value                      (0xa80)
  2692 |    4 | float                | min                        (0xa84)
  2696 |    4 | float                | max                        (0xa88)
  2700 |    4 | int                  | fontcolor                  (0xa8c)
  2704 |    4 | float                | borderWidth
  2708 |    4 | float                | borderWidthText
  2712 |   32 | EscadraName          | unknown_0a98h
  2744 |   32 | EscadraName          | backname                   (0xab8)
  2776 |   32 | EscadraName          | backnameFocus              (0xad8)
  2808 |   32 | EscadraName          | backnameUse                (0xaf8)
  2840 |   32 | EscadraName          | backnameChecked            (0xb18)
  2872 |   32 | EscadraName          | forename                   (0xb38)
  2904 |   32 | EscadraName          | bagetname                  (0xb58)
  2936 |    8 | void *               | mediaHandle                (0xb78)
  2944 |   48 | undefined[48]        | (unnamed)
  2992 |    4 | int                  | action                     (0xbb0)
  2996 |    4 | undefined[4]         | (unnamed)
  3000 |   24 | Link                 | guiL1
  3024 |   24 | Link                 | guiL2
  3048 |   24 | Link                 | guiL3
  3072 |    4 | int                  | guiI1                      (0xc00)
  3076 |    4 | int                  | guiI2
  3080 |    4 | int                  | guiI3
  3084 |    4 | undefined[4]         | (unnamed)
  3088 |   32 | EscadraName          | guiS1
  3120 |   32 | EscadraName          | guiS2
  3152 |   32 | EscadraName          | guiS3
  3184 |    8 | double               | guiTimestamp
  3192 |    8 | undefined[8]         | (unnamed)      <-- 0xc78..0xc80
  3200 |   24 | CVec<ISerializable>  | checklist
  3224 |    4 | undefined[4]         | (unnamed)      <-- 0xc98
  3228 |    4 | int                  | textedMax
  3232 |    1 | byte                 | clickable                  (0xca0)
  3233 |    1 | byte                 | checkable                  (0xca1)
  3234 |    1 | byte                 | textable                   (0xca2)
  3235 |    1 | byte                 | dropable
  3236 |    1 | byte                 | interactiveOpacity         (0xca4)
  3237 |    3 | undefined3           | (unnamed)
  3240 |   32 | EscadraName          | text                       (0xca8)
  3272 |   32 | EscadraName          | unknown_0cc8h
  3304 |   32 | EscadraName          | note                       (0xce8)
  3336 |   32 | EscadraName          | str                        (0xd08)
  3368 |   80 | undefined[80]        | (unnamed)
  3448 |    4 | int                  | textCounter
  3452 |   12 | undefined[12]        | (unnamed)
  3464 |   32 | EscadraName          | fontname                   (0xd88)
  3496 |    4 | float                | fontScale                  (0xda8)
  3500 |    4 | int                  | fontBlend                  (0xdac)
  3504 |    4 | undefined[4]         | (unnamed)      <-- 0xdb0 textGlitchTimer
  3508 |    4 | int                  | align                      (0xdb4)
  3512 |    4 | int                  | centered                   (0xdb8)
  3516 |    4 | float                | textShiftX                 (0xdbc)
  3520 |    4 | float                | textShiftY                 (0xdc0)
  3524 |   12 | undefined[12]        | (unnamed)
  3536 |   32 | EscadraName          | unknown_0dd0h
  3568 |   20 | undefined[20]        | (unnamed)
  3588 |    1 | byte                 | rotateText
  3589 |    3 | undefined[3]         | (unnamed)
  3592 |    4 | float                | alarm                      (0xe08)
  3596 |    4 | float                | alarmPosX
  3600 |    4 | float                | alarmPosY
  3604 |    4 | undefined[4]         | (unnamed)
  3608 |   32 | EscadraName          | unknown_0e18h
  3640 |    1 | byte                 | alarmBacksound
  3641 |    3 | undefined[3]         | (unnamed)
  3644 |    4 | float                | alarmVolume
  3648 |    4 | float                | alarmSpeed
  3652 |   12 | undefined[12]        | (unnamed)
  3664 |    4 | uint                 | alarmColor
  3668 |    4 | float                | alarmScale
  3672 |   16 | int[4]               | radiogramCodes
  3688 |    4 | int                  | radiogramLanguage
  3692 |    4 | undefined[4]         | (unnamed)
```

### `Sprite` (424 B) — full

```text
Offset | Size | Type            | Name
-------+------+-----------------+-----
     0 |   72 | ISerializable   | base
    72 |    8 | undefined[8]    | (unnamed)
    80 |    8 | longlong        | type
    88 |    8 | Vec2            | position
    96 |    4 | float           | angle
   100 |    4 | float           | z
   104 |    8 | Vec2            | scale
   112 |    1 | byte            | tile
   113 |    1 | byte            | adjust
   114 |    6 | undefined[6]    | (unnamed)
   120 |    8 | undefined8      | animation
   128 |    8 | undefined8      | secondaryMedia
   136 |    8 | undefined[8]    | (unnamed)
   144 |   32 | EscadraName     | animationName
   176 |   32 | EscadraName     | animationFileName
   208 |    1 | byte            | animationCreated
   209 |    3 | undefined[3]    | (unnamed)
   212 |    4 | int             | blendMode
   216 |    4 | int             | animationMode
   220 |    4 | float           | animationSpeed
   224 |    4 | float           | animationTime
   228 |    4 | undefined[4]    | (unnamed)
   232 |    1 | byte            | fixedAnimationSpeed
   233 |    3 | undefined[3]    | (unnamed)
   236 |    4 | int             | animationIndex
   240 |   24 | undefined[24]   | anistates
   264 |    4 | float           | speedMin
   268 |    4 | float           | speedMax
   272 |    4 | float           | speedCurve
   276 |    4 | int             | stage
   280 |    4 | float           | colorR                  (0x118)
   284 |    4 | float           | colorG                  (0x11c)
   288 |    4 | float           | colorB                  (0x120)
   292 |    4 | float           | colorA                  (0x124)
   296 |    4 | float           | opacity                 (0x128)
   300 |    4 | float           | ambient
   304 |    4 | int             | mask
   308 |    1 | byte            | focusable
   309 |    1 | byte            | (unnamed)
   310 |    2 | undefined[2]    | (unnamed)
   312 |    4 | int             | slotConstrain
   316 |    1 | byte            | debris
   317 |    3 | undefined[3]    | (unnamed)
   320 |    4 | float           | outlineBold
   324 |    4 | float           | paramF1
   328 |    4 | float           | paramF2
   332 |    4 | float           | paramF3
   336 |    8 | Vec2            | paramV1
   344 |    8 | Vec2            | paramV2
   352 |    8 | Vec2            | paramV3
   360 |    4 | undefined[4]    | (unnamed)
   364 |    8 | undefined[8]    | (unnamed)
   372 |    4 | undefined[4]    | (unnamed)
   376 |   24 | undefined[24]   | links
   400 |    8 | undefined[8]    | (unnamed)
   408 |    8 | undefined[8]    | (unnamed)
   416 |    8 | undefined[8]    | (unnamed)
```

### `EscadraName` (32 B) — full

```text
Offset | Size | Type            | Name
-------+------+-----------------+-----
     0 |   16 | Char16CharP     | buffer
    16 |    8 | ulonglong       | length
    24 |    8 | ulonglong       | maxLength
```

This matches the guide's SSO description (16 B inline buffer, length `+0x10`, capacity
`+0x18`, inline capacity 15). `[code: 05-gui-render-element-pass.md §2.2]`.

`Vec2` is `{ float x; float y; }`, 8 B, alignment 1 — so `Vec2` embeds are layout-exact.

## 2. Field-by-field verification (guide list)

### `Body`

| guide offset | guide type/name | live layout | evidence | verdict |
|---|---|---|---|---|
| `+0x128` | `Vec2 position` | `float positionX` `+0x128`, `float positionY` `+0x12c` | `Body_UpdateRenderTransform` copies the pair `MOVSD [RBX+0x128]` at `0x14004de0d` | correct pair, keep the existing split names; **no Vec2 merge** (guide/blackboard rule) |
| `+0x218` | `Vec2 size` | was `undefined[24]` at `+0x218` | `Panel_Draw` `0x14016745e` `MOVSS [RSI+0x218]` (w), `0x140167466` `MOVSS [RSI+0x21c]` (h), `MULSS` by `0.5` (`[0x1403527a4]=0x3f000000`), then `screenPos - size*0.5` at `0x140167472`–`0x140167496`; `Gui_Draw` also reads `+0x218` at `0x1401664ab` and `+0x21c` at `0x1401671fd` | **added** `Vec2 size` (0x218, 8 B). `w`/`h` proven contiguous floats. |
| `+0x8c0` | `CVec<Sprite*>` `sprites` | `CVec<ISerializable> sprites` 24 B | `Body_UpdateRenderTransform` `MOV [RCX+0x8c0]`/`[RBX+0x8c8]` (begin/end) at `0x14004dd8e`/`0x14004dd95` | name correct; **type kept** `CVec<ISerializable>` (no `CVec<Sprite*>` type exists; see §4) |
| `+0x8ec` | `uint8_t meshRender` | `byte meshRender` | `Body_Draw` `0x14004c440` `CMP byte [RSI+0x8ec],BL` (gates the polygon) | correct, byte confirmed |
| `+0x8f0` | `uint32 meshColor` ARGB | `uint meshColor` | `Body_DrawMeshPolygon` `0x14004da20` `MOV ECX,dword [R14+0x8f0]` | correct, 4-byte read |
| `+0x8f8` | `float opacity` | `float opacity` | `Body_UpdateRenderTransform` `0x14004df4b` `MOVSS [RBX+0x8f8]`, `Gui_Draw` `0x1401667c5`/`0x1401667d1` | correct |
| `+0x90c` | `float z` | `float z` | `Body_UpdateRenderTransform` `0x14004dedb` `MOVSS [RBX+0x90c]`; `Gui_Draw`/`Panel_Draw` divide by it at `0x140167213` | correct |
| `+0x91c` | `uint8_t gui` | `byte gui` | `Gui_Draw` `0x1401664bc` `CMP byte [RCX+0x91c],0`; `TextGrid_LayoutProjected` `0x1401684e6` | correct |
| `+0x91e` | `uint8_t shakeEnabled` | `byte shakeEnabled` | `TextGrid_LayoutProjected` `0x14016846e` `CMP byte [RCX+0x91e],0` (size adjustment) | correct |
| `+0x91f` | `uint8_t issuperlay` | `byte issuperlay` | not hit in `Body_Draw`/`Gui_Draw`/`Panel_Draw`/`TextGrid_LayoutProjected` | layout byte confirmed; name pre-existing (program symbol), **direct use not re-verified** |
| `+0x95c` | `Vec2 screenPos` | was inside `undefined[103]` at `+0x949` | `Body_UpdateRenderTransform` `LEA RDX,[RBX+0x95c]` + `MOVSD [RDX],XMM0` at `0x14004deb5` (pair write from `+0x964`, itself copied from `+0x128`); read as a pair in `Panel_Draw` `0x140167472`/`0x14016748e`, `Gui_Draw` `0x140166975`/`0x1401669cb`, `Gui_DrawFlashOverlay` `0x1401681cd`/`0x1401681d6` | **added** `Vec2 screenPos` (0x95c, 8 B). Cached projected position, not authored. |
| `+0x98c` | `float computedOpacity` | was inside `undefined[103]` at `+0x949` | `Body_UpdateRenderTransform` `0x14004df4b` reads `+0x8f8`, calls `Body_GetInheritedLightShift`, `0x14004df7f` writes `[RBX+0x98c]`; `Panel_Draw` `0x140167439` uses `(int)(+0x98c * 255)<<24 + fontcolor`; `Gui_Draw` `0x1401669fe`, `Gui_DrawFlashOverlay` `0x140168322` | **added** `float` — `flComputedOpacity` (Hungarian prefix, §3) |

### `GUI`

| guide offset | guide type/name | live layout | evidence | verdict |
|---|---|---|---|---|
| `+0xa40` | `std::string guid` | `EscadraName guid` | dispatch key read in `Gui_RenderElementPass` `0x14014f435`–`0x14014f44c` `[code: 05 §2.1]` | correct |
| `+0xa60` | `std::string valueStr` | `EscadraName valueStr` | `Gui_Draw` `LEA RDX,[RDI+0xa60]` at `0x140166ef7`, branch selected by `textable` | correct |
| `+0xa8c` | `int32 fontcolor 0x00RRGGBB` | `int fontcolor` | `Gui_Draw` `MOV EAX,[RDI+0xa8c]` at `0x140166a2f`, `0x140166baa`, `0x140166dd7`; `Panel_Draw` `0x140167450` `ADD EDX,[RSI+0xa8c]` after `<<24` alpha | correct; 4-byte int confirmed, alpha formula confirmed |
| `+0xab8` | `std::string backname` | `EscadraName backname` | `GUI_Load` `0x14016313f` `LEA [RCX+0xab8]`; `Gui_DeactivateElement` `0x14012edaf` → refresh `+0xb78` | correct |
| `+0xad8` | `std::string backnameFocus` | `EscadraName backnameFocus` | `GUI_HandleClick` `0x14012d0df` `LEA RDX,[RBX+0xad8]`, length `+0x10` test, then `Gui_ResolveMediaName` `0x14016bc70` | correct |
| `+0xaf8` | `std::string backnameUse` | `EscadraName backnameUse` | not read in the checked click/load paths (activate uses `+0xb18 backnameChecked`) | name pre-existing; **direct use not re-verified** |
| `+0xb38` | `std::string forename` | `EscadraName forename` | `GUI_Load` `0x140163189` `LEA [RDI+0xb38]` → `MOV [RDI+0xb90]` | correct |
| `+0xb58` | `std::string bagetname` | `EscadraName bagetname` | `GUI_Load` `0x1401631df` `LEA [RDI+0xb58]` → `+0xb98` and `+0xba0` | correct |
| `+0xb78` | `void* mediaHandle` | `void * mediaHandle` | `Gui_ResolveMediaName` `0x14016bcfa` writes `[RDI+0xb78]`; `GUI_Load`/activate/deactivate also write it | correct |
| `+0xc7d` | `uint8_t isChecked` | was inside `undefined[8]` at `+0xc78` | `GUI_HandleClick` `0x14012d0b6` `CMP byte [RBX+0xc7d],R8B` picks vtable `+0x318`/`+0x320`; `0x14012d0cd` byte test | **added** `byte` — `bIsChecked` |
| `+0xc98` | `uint8_t isEditing` | was `undefined[4]` at `+0xc98` | `GUI_HandleClick` `0x14012d0d6` `CMP byte [RBX+0xc98],0` (skips the focus-name resolve); `Gui_Draw` `0x140166f08`, `0x140167064`, `0x1401670df` byte tests (cursor) | **added** `byte` — `bIsEditing` |
| `+0xca0` | `uint8_t clickable` | `byte clickable` | `GUI_HandleClick` `0x14012d075` `CMP byte [RBX+0xca0],0` | correct |
| `+0xca1` | `uint8_t checkable` | `byte checkable` | `GUI_HandleClick` `0x14012d0a1` | correct |
| `+0xca2` | `uint8_t textable` | `byte textable` | `Gui_Draw` `0x140166814` `CMP byte [RDI+0xca2],0` | correct |
| `+0xca4` | `uint8_t interactiveOpacity` | `byte interactiveOpacity` | `Gui_Draw` `0x1401664ed` `CMP byte [RCX+0xca4],0`; when set it writes `opacity=1.0f` (`0x140166507`) then recomputes per ship in the loop (`0x1401667c5`/`0x1401667d1`) | correct byte. The guide's "overwrites down to 0.01f" was **not** seen; the 1.0f init + per-ship recompute is what the code does. |
| `+0xca8` | `std::string text` | `EscadraName text` | `Panel_Draw` `0x140167347`; clock writers `[note]` | correct |
| `+0xce8` | `std::string note` | `EscadraName note` | `Gui_Draw` `0x140166839` `LEA [RDI+0xce8]`, length `+0xcf8` at `0x140166f29`; `Panel_Draw` `0x14016736a` | correct |
| `+0xd08` | `std::string str` | `EscadraName str` | `Gui_Draw` `0x1401671ef` `CMP qword [RDI+0xd18],0` = `str.length` gate before `Text_DrawRichLabel` | correct |
| `+0xd88` | `std::string fontname` | `EscadraName fontname` | `Panel_Draw` `0x1401673c3` `LEA [RSI+0xd88]`, then the font lookup `0x1401a8710` at `0x1401673e6` | correct |
| `+0xda8` | `float fontScale` | `float fontScale` | `Gui_Draw` `0x14016649d` `MOVSS`; `Panel_Draw` `0x1401673de` | correct |
| `+0xdac` | `int32 fontBlend` | `int fontBlend` | `Gui_Draw` `0x1401668a5` `MOV R8D,[RDI+0xdac]`; `Panel_Draw` `0x1401673d7` | correct |
| `+0xdb0` | `float textGlitchTimer` | was `undefined[4]` at `+0xdb0` | `Gui_Draw` `0x140166a54` `MOVSS XMM0,[RDI+0xdb0]`, `UCOMISS` vs 0, `JNZ 0x140166abe`; the non-zero path runs a per-character jitter loop over the string | **added** `float` — `flTextGlitchTimer`; float confirmed |
| `+0xdb4` | `int32 align` | `int align` | `Gui_Draw` `0x140166aa4` `MOV ECX,[RDI+0xdb4]` passed as align | correct |
| `+0xdbc` | `Vec2 textShift` | `float textShiftX` `+0xdbc`, `float textShiftY` `+0xdc0` | `Gui_Draw` `0x140166a81`/`0x140167243` `ADDSS ...[+0xdbc]`, `0x140166a71`/`0x14016725d` `ADDSS ...[+0xdc0]` | correct pair; keep the existing split names, **no Vec2 merge** |
| `+0xe08` | `float alarm` | `float alarm` | `Gui_DrawFlashOverlay` `0x1401680f9` `MOVSS XMM0,[RCX+0xe08]`, `UCOMISS` vs 0, early-out when 0; reused at `0x14016818b` | correct |

## 3. Fields applied

The MCP `add_struct_field`/`modify_struct_field` tools rename primitive fields with a
type-prefix (Hungarian) validator (`float`→`fl`, `byte`→`b`, `undefined4`→`dw`); struct-typed
fields pass through unchanged. `modify_struct_field(new_name=...)` re-applies the same
prefix (an attempt to set `computedOpacity`/`isChecked` came back prefixed), and forcing the
exact name would need a script transaction, which the blackboard forbids. This is the same
validator the repo already documents as "do not fight … with a script"
(`hf_notes/docs/ghidra/2026-12-07/ghidra-changes-2026-12-07.md:237`). So the live names are
the prefixed forms; the semantic name (guide) is preserved after the prefix.

| # | struct | offset | old | new | type | evidence |
|---|---|---|---|---|---|---|
| 1 | `Body` | `+0x218` | `undefined[24]` (unnamed gap) | `size` | `Vec2` (8 B, x/y) | `Panel_Draw` `0x14016745e`/`0x140167466` read w/h and compute `screenPos - size*0.5` `[code]` |
| 2 | `Body` | `+0x95c` | `undefined[103]` (unnamed gap) | `screenPos` | `Vec2` (8 B, x/y) | `Body_UpdateRenderTransform` `0x14004deb5` pair write; pair reads in `Panel_Draw`/`Gui_Draw`/`Gui_DrawFlashOverlay` `[code]` |
| 3 | `Body` | `+0x98c` | `undefined[103]` (unnamed gap) | `flComputedOpacity` | `float` | inherited-opacity write at `0x14004df7f`; `(int)(x*255)<<24+fontcolor` at `0x140167439` `[code]` |
| 4 | `GUI` | `+0xc7c` | `undefined[8]` (unnamed gap) | `bOpacityHalved` | `byte` | `GUI_HandleClick` `0x14012d094` byte gate that rejects the click `[code]`; semantics as the opacity-halve latch `[note: 02-map-gui-lifecycle.md]`. **Extra field, not in the guide.** |
| 5 | `GUI` | `+0xc7d` | `undefined[8]` (unnamed gap) | `bIsChecked` | `byte` | `GUI_HandleClick` `0x14012d0b6` / `0x14012d0cd` `[code]` |
| 6 | `GUI` | `+0xc98` | `undefined[4]` (unnamed gap) | `bIsEditing` | `byte` | `GUI_HandleClick` `0x14012d0d6`, `Gui_Draw` `0x140166f08`/`0x140167064`/`0x1401670df` `[code]` |
| 7 | `GUI` | `+0xdb0` | `undefined[4]` (unnamed gap) | `flTextGlitchTimer` | `float` | `Gui_Draw` `0x140166a54` float compare + jitter branch `[code]` |

No existing field was renamed or retyped. No `resize_struct`/`recreate_struct`. Struct sizes
unchanged: `Body` 2624 B, `GUI` 3696 B. Offsets of all neighbours verified unchanged
(`joints +0x230`, `floorType +0x9b0`, `checklist +0xc80`, `textedMax +0xc9c`, `align +0xdb4`,
`textShiftX +0xdbc`, `alarm +0xe08`).

### Side effect of `add_struct_field` (worth knowing before saving)

Inserting into the middle of an `undefined[N]` filler component splits that filler into
single `undefined` (1-byte) components. `Body` component count is now **292**; the filler
runs `+0x949..+0x95c` (0x13 bytes), `+0x964..+0x98c` (0x24 bytes) and `+0x990..+0x9b0`
(0x20 bytes) are byte-wise `undefined` instead of a few `undefined[N]` arrays. Offsets and
total size are unaffected; only the struct editor/listing is noisier. I did not re-collapse
them because that needs `recreate_struct`/`remove_struct_field` churn, both outside this
pass. `GUI` component count is 86 and its splits are small (2–4 bytes each).

## 4. Skipped / conflicts

| item | decision | reason |
|---|---|---|
| `Body +0x128 position` as `Vec2` | kept `positionX`/`positionY` floats | existing verified names; blackboard forbids merging into `Vec2` without proof |
| `GUI +0xdbc textShift` as `Vec2` | kept `textShiftX`/`textShiftY` floats | same rule; the pair is proven contiguous but the split names are already verified |
| `Body +0x8c0 sprites` type `CVec<Sprite*>` | kept `CVec<ISerializable>` | no `CVec<Sprite*>` / `CVec<Sprite>` type exists in the program; `CVec<ISerializable>` is the project's convention (`routs`, `slots`, `checklist` use it too); element loads are 8-byte pointers so the size is right. Retyping would need a new container type, not a field edit. |
| `Body +0x91f issuperlay` | name kept, no edit | layout byte confirmed; no direct reader found in the checked draw functions; the name is pre-existing (program symbol), so it was not churned |
| `GUI +0xaf8 backnameUse` | name kept, no edit | pre-existing verified-looking name; `GUI_Load` reads `backname (0xab8)` and `Gui_ActivateElement` reads `backnameChecked (0xb18)`; `backnameUse` itself was not hit in the checked paths |
| `GUI +0xca4` "0.01f floor" | name kept; claim corrected | the code sets `opacity = 1.0f` (`0x140166507`) and then recomputes per ship in a loop (`0x1401667c5`/`0x1401667d1`); the guide's exact `0.01f` constant was not observed |
| `Body +0x218` as `Vec2` vs guide "size" | applied as `Vec2 size` | matches the guide exactly; `Panel_Draw` proves it is a width/height pair |
| Hungarian prefixes (`fl*`, `b*`) | accepted, documented | MCP naming validator; see §3 |
| `GUI +0xc7c` `bOpacityHalved` | added (extra) | it is a genuine byte in the same gap as `isChecked`, gates the click path, and was free to name; semantics are `[note]` not `[code]` |

## 5. Remaining gaps / recommendations for the parent

1. **Re-audit the `Body` filler runs** (`+0x949..+0x9b0`). If the byte-wise `undefined`
   split is undesirable, recreate `Body` from the initial dump in §1 with the three new
   fields merged in; I did not, per the no-recreate rule. Functionally the layout is already
   correct.
2. **`Body +0x91f issuperlay`** still has no verified reader. A bounded instruction scan for
   the `0x91f` displacement (render sorting / super-layer pass) would settle whether the
   name and semantics agree; not done here to stay in the time budget.
3. **`GUI +0xaf8 backnameUse`** — find its writer/reader (likely the click "use" state
   alongside `backnameChecked` at `+0xb18`).
4. **`Body +0x958`** (int frame stamp, `Body_UpdateRenderTransform` `0x14004dd5f`/`0x14004df87`)
   and **`Body +0x964/+0x96c/+0x970/+0x980/+0x984/+0x988`** are still unnamed inside the same
   filler run. They are real and bounded (`+0x958` stamp, `+0x964` local pair, `+0x96c` angle,
   `+0x970` 4×4 matrix, `+0x980/0x984` scale pair, `+0x988` scale). Naming them would need
   more add operations in the same filler; left for a follow-up because it increases the
   component split further.
5. **`Sprite`** matches the guide (`colorR/G/B/A` floats `+0x118..+0x124`, `opacity` float
   `+0x128`); no `Sprite` edit was needed.
6. `Body`/`GUI` are the program's real symbol-backed layouts (names such as `positionX`,
   `meshRender`, `shade`/`shakeEnabled` pre-date this pass); the guide's names agree with
   them everywhere except the type/Hungarian differences recorded above.

## 6. Final live state (verified after the edits, read-only)

`get_current_program_info` still reports `/Highfleet.exe.unpacked.exe v1.163`; no
`switch_program`, no `save_program`, no script transaction, no function/vtable edit.

```text
Body       size=2624 comps=292   +0x218 size(Vec2)  +0x95c screenPos(Vec2)  +0x98c flComputedOpacity(float)
GUI        size=3696 comps=86    +0xc7c bOpacityHalved(byte)  +0xc7d bIsChecked(byte)
                                 +0xc98 bIsEditing(byte)      +0xdb0 flTextGlitchTimer(float)
Sprite     size=424  comps=57    (unchanged)
EscadraName size=32  comps=3     (unchanged)
```


## Parent reconciliation (2026-12-09)

- The MCP validator had forced Hungarian prefixes; the parent applied the guide's exact names
  in one transaction script: `Body+0x98c computedOpacity`, `GUI+0xc7c opacityHalved`,
  `GUI+0xc7d isChecked`, `GUI+0xc98 isEditing`, `GUI+0xdb0 textGlitchTimer`.
- The `Body` filler-component split is accepted: size 2624 and every offset are intact, only
  the editor component list is noisier.
- Saved once (`save_program`, `changed=false`).
