# Fleet pump sounds: `pump_on` / `pump_off` became unstopped loops in 1.163

1.163 `UpdateStrategicFleet` `0x140111ff0` / 1.151 `UpdateStrategicFleet` `0x14010c3a0`. [code]

A **vanilla 1.163 cosmetic bug**: the two landing/takeoff transition sounds are created as infinite
`loop=true` records that no code ever stops, and their fade/pitch multipliers live in the fleet's
strategic-map body, which the sound record does not own. Player-observed once (2026-12-13) and
reported as "had it long ago too". **Deliberately not fixed**: the trigger is rare, the symptom is
harmless, and the failure mode (below) is understood well enough to avoid. Nothing reads the
leaked record, the game does not break, and the only cure in play is restarting the game.

`pump` (`0x14035fa5c`, the third and *correct* loop) and `m_mdl_pump` (Body `+0x838`) are different
things and are not involved.

## Symptom

`pump_off` plays continuously on the strategic map and never stops. Not debilitating, not a crash,
not a performance issue: one leaked looping `Sound` record at whatever volume its slot happens to
hold.

## The block is identical in both versions except for the call

Both versions run `UpdateStrategicFleet` per fleet per tick. Trigger conditions and the ramp are
unchanged [code]:

```c
ramp = this->pumpAudioRamp;                       // 1.163 Escadra+0x570 (per fleet)
if (isnan(ramp))            { if (!enginesOn) play("pump_off"); }
else if (ramp == 0.0 &&  enginesOn) play("pump_on");
else if (ramp != 0.0 && !enginesOn) play("pump_off");
// then: ramp = enginesOn ? clamp(enginesOn*dt + ramp, 0, 1) : 0
```

`enginesOn` is `Escadra+0x461`, set to 1 by `Escadra_ApplyMapModeFields 0x1400f92b0` and to 0 by
`Escadra_ClearMapModeFields 0x1400f9170` (altitude 9000/0, `velocityCoef` 1/0). The ramp is
advanced only by this function, so each branch above is true for exactly one tick per transition.

One version difference to note: in 1.151 the ramp was the **global** `DAT_1403acb70`
(`0x1403acb70`); 1.163 moved it per fleet (`Escadra+0x570`). The block was mid-rework, and the
call below is what the rework left half-done.

## The only difference: the `playSFXSound_` arguments

Both names jump to a single shared argument-setup block (`pump_on` `0x140114dbf`, `pump_off`
`0x140114de4`) [code]:

| stack slot (arg) | 1.151 `0x14010f102` | 1.163 `0x140114deb` |
|---|---|---|
| `[rsp+0x28]` fadeVolume | `MOV [rsp+0x28],RBX` -> **NULL** | `MOV [rsp+0x28],RCX` -> `&body+0x680` / `&body+0x6c0` |
| `[rsp+0x30]` pitchScale | `MOV [rsp+0x30],RBX` -> **NULL** | `MOV [rsp+0x30],RAX` -> `&body+0x684` / `&body+0x6c4` |
| `[rsp+0x38]` loop | `C6 44 24 38 00` -> **false** | `C6 44 24 38 01` -> **true** |
| `[rsp+0x48]` ignoreSpatial | 0 | 1 |

Identical in both: `ECX=0xc`, volume `80.0` (XMM6 = `[0x140354854]`), pitch `1.0`
(`[0x1403524d8]`), pan `0.0` (XMM9), falloff band `0` (EBX), `persistent`/`freeOnLevelLoad` false,
owner the world node (`Level_m_world`).

So 1.151 played a **one-shot** that ended by itself (and passed no pointers at all, so no dangling
reference was possible). 1.163 plays an **infinite loop** tied to two floats inside the fleet's map
body, `Escadra+0x2c0` (the body node loaded into R12 at `0x140114b16`).

Strings: 1.163 `pump_on` `0x14035fa48`, `pump_off` `0x14035fa50`; 1.151 `0x140333868` /
`0x140333870`. `playSFXSound_` is `0x1402e30e0` (1.163) / `0x1402b7950` (1.151).

## The volume slots the 1.163 call relies on are never driven

Five 8-float slot groups live on the map body. `dst[7]` is the fade pointer passed as argument 6,
`dst[8]` the pitch multiplier passed as argument 7 (`array8_setAllToValue 0x1400187d0` writes
`dst[0]` unconditionally and `dst[1..7]` only when they are not already `-1.0`) [code]:

| sound | group / fade / pitch | written by `UpdateStrategicFleet` |
|---|---|---|
| `turbine_01` | `0x624 / 0x640 / 0x644` | `array8_setAllToValue(0x624,..)` + `[0x644]=1.0` |
| `engine_rocket_03` | `0x5a4 / 0x5c0 / 0x5c4` | `array8_setAllToValue(0x5a4,..)` + `[0x5c4]=0.8/1.0/1.2` |
| `pump` | `0x5e4 / 0x600 / 0x604` | `array8_setAllToValue(0x5e4,..)` + `[0x604]=1.0` |
| **`pump_on`** | `0x664 / 0x680 / 0x684` | **nothing** |
| **`pump_off`** | `0x6a4 / 0x6c0 / 0x6c4` | **nothing** |

Whole-program operand searches in the 1.163 program (763 k instructions):

* `0x664` -> 1 hit, `0x6a4` -> 1 hit: both the `array8_setAllToValue(...,0.0)` mute block in the
  *not selected* branch of `UpdateStrategicFleet` (`LAB_140114f39`, `0x140114f8f` / `0x140114fa9`);
* `0x684` -> 3 hits, `0x6c4` -> 3 hits: `Body_Constructor` + `Body_CopyConstructor` (both store
  `-1.0`) and the one `LEA` that passes it as `pitchScale`.

`Body_Constructor` (`0x1400163d6..0x140016492`) initialises `0x668..0x684` and `0x6a8..0x6c4` to
`-1.0`; nothing else in the executable ever writes those two groups with any other value.

Compare the three working loops, each of which sets its pitch slot (and its volume group) *before*
testing the fade slot. The two pump calls do neither: they test `*fade < 0` on a slot that is `-1.0`
only because of the constructor, and they pass a pitch multiplier that is permanently **-1.0**.

## Why nothing ever stops them

1. `playSFXSound` treats `-1.0` as the "not playing yet" marker: on success it stores **0.0** into
   `*fadeVolume` (`0x1402e355d`, `MOV dword ptr [R14],0x0`) and returns `1.0`. The instance itself
   is built with the volume/pitch computed *before* that store, i.e. `80 * -1.0` and `-1.0`.
2. `Sound_IsPlaying 0x1402e4910` for `loop != 0` with a live `+0x88` pointer returns
   `*fade >= 0`, so a `0.0` fade keeps the record **alive** (it is muted, not removable). Only a
   negative fade or a stopped channel removes it.
3. The owner is the **world node**, not the fleet, so `Sound_Destructor 0x1402e2c10` never runs
   when the fleet or its map body dies, and `freeOnLevelLoad=false` means a level load does not
   free it either.
4. No code writes `-1.0` into `body+0x680` / `+0x6c0`, so nothing can reach the removal path.

Net effect: one permanent, muted, dangling `Sound` record per fleet transition, pointing at a
float it does not own.

## Why it is normally inaudible, and the two ways it can still be heard [guess]

Per frame `Sound_CommitChannelPosition 0x1402e5000` recomputes the mix through
`SFX_ComputeMixParams 0x1402e2da0`, whose last step is `*outVolume *= *fadeVolume`, and pushes it
to HGE `+0x1e0`. A steady `0.0` therefore means silence, which is why this is normally unnoticed.
Two paths remain, both consistent with a rare, session-permanent sound:

1. **Creation with a negative volume.** The channel is started at the volume computed with
   `*fade = -1.0` (negative). If HGE/BASS rejects the negative set and keeps the channel at its
   default, the loop is audible until a commit lands.
2. **Recycled heap.** The record outlives its body; when that body's address is reused, the "volume"
   reads whatever now lives at `+0x6c0`. A positive float makes the loop audible at that value, and
   it cannot be killed because no code can write `-1.0` there.

A third theoretical path (a positive value written into the slot by another system) is ruled out by
the operand searches above. Which of 1 and 2 actually happens was **not** established.

## What fires the trigger (more often than "landing")

`Escadra_ClearMapModeFields` (`enginesOn = 0`) is called from
`Fleet_CreateEscadraFromShips 0x1401c7060`, `Escadra_DetachShips 0x1402017a0`,
`Escadra_SplitDetachmentByFuelRange 0x14020e180`, `SCR_COMBAT_ReturnToMap 0x1402ce060`,
`SomethingWithLevelSerias` (two sites) and the endgame spawner. So a `pump_off` loop is created on
every fleet creation, split/detach, level load and **return from combat to the map**, not only on a
visual landing. That is why the bug can surprise a player who never lands the fleet by hand.

## Fix, recorded but deliberately not applied

Restore the 1.151 call shape (no pointers, one-shot). Registers are written unconditionally, so the
"keep the caller's value" trap does not apply. 5 sites, 33 bytes, all inside 1.163
`UpdateStrategicFleet`:

```text
0x140114daf  49 8D 84 24 84 06 00 00 -> 48 31 C0 90 90 90 90 90   ; xor rax,rax (&body+0x684)
0x140114db7  49 8D 8C 24 80 06 00 00 -> 48 31 C9 90 90 90 90 90   ; xor rcx,rcx (&body+0x680)
0x140114dd4  49 8D 84 24 C4 06 00 00 -> 48 31 C0 90 90 90 90 90   ; xor rax,rax (&body+0x6c4)
0x140114ddc  49 8D 8C 24 C0 06 00 00 -> 48 31 C9 90 90 90 90 90   ; xor rcx,rcx (&body+0x6c0)
0x140114e05  C6 44 24 38 01          -> C6 44 24 38 00            ; loop = false
```

`0x140114e05` is shared by both branches. The alternative - implementing the missing
`array8_setAllToValue(body+0x664, ramp)` / `(body+0x6a4, 1-ramp)` crossfade that the 1.163 pointers
imply - is a sound redesign, not a bugfix, and should not be done for a cosmetic defect.

## Testing

To settle the open point in game (cheap, no code): return from combat to the map with the flagship
fleet selected and listen. If the normal transition sound is **absent**, path 1/2 holds and the
audit above is right; if it is **always** audible, the fade model is wrong and any future fix must
write `-1.0` into the slot instead of restoring a one-shot. A/B against "all mods off" is worth
doing once: `hf_cargo`'s hooks (`0x140270cd0`, `0x140271195`, `0x14027da16`) play no sound and are
not implicated.

## Traps

* Never reuse these addresses in the 1.151 program: 1.163 `0x140111ff0` is *inside* 1.151
  `UpdateMapAircraftGroup 0x140111980`. The 1.151 fleet update is `0x14010c3a0`.
* `array8_setAllToValue` skips slots that already hold `-1.0`; that is the whole reason a loop's
  fade slot stays negative (and the play test keeps passing) until something writes it.
* `Sound_IsPlaying` accepts `0.0` as alive. Muting a loop never removes it.

## Unknowns

* Which of the two audibility paths is real, and whether HGE `+0x1e0` (set volume) or `+0x1e8`
  (set frequency, fed `-1.0` here) rejects a negative value.
* Whether the same unfinished pattern exists in 1.16b (no binary available).
* Whether the fleet map body is actually freed and recycled during normal campaign play (the
  `Escadra+0x2c0` lifetime was not traced).
