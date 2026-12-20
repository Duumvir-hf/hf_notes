# Playing a sound from a mod

How a DLL mod makes the game play one of its own sounds (a radio line, an alarm, an effect). Confirmed in play with `hf_ally` v0.10.1 on Steam **1.163** (2026-10-17). All addresses are 1.163; the 1.151 addresses are **[not read]**. Tags: legend in [../README.md](README.md).

## Summary (all confirmed in play, 2026-10-17) [game]
* A mod plays a game sound by calling `playSFXSound` (`0x1402e30e0`) on the game thread; the volume pointer must hold 1.0.
* The sound `name` can be (1) a stock `sound.res` name, (2) a name we add with a `Sound` block to a `.res` the game loads, or (3) a **file path** below the game folder, loaded on first use without any `.res` edit. All three work; (3) is the one to ship because it touches no game file.
* A **`.res` file** is an HGE resource script: text blocks `Sound <name> { filename=...  resgroup=3 }` (also `Texture`, `Animation`, `Font`, `Particle`, ...) that give assets short names; `media.res` `Include`s the others and the game reads them at start-up and asks for assets by name (language in [formats.md](formats.md)). The path fallback was seen for sounds only; textures and sprites probably still need a `.res` entry [guess].
* Entry hooks need a stack pad (below); `hf_ally` plays join, F8, retreat and death lines this way, `hf_voice` plays key-bound lines. The shipped package: [mods/voice.md](mods/voice.md).

## The recipe [game]
Call the game's own sound player, `playSFXSound` at **`0x1402e30e0`** (Ghidra `playSFXSound`; older notes wrote `playSFXSound_` / `playSFXSound?`). Its entry is `48 8b c4 48 89 58 08 48 89 68 10 48 89 70 18` (15 bytes): use it as the byte precheck. The argument layout below is copied from the stock radio's own call at `0x1402d6d32` (end of `PlayRadioSounds?`), so it is a call the game itself makes [code].

| Arg | Where (Win64) | Radio value | Meaning |
|---|---|---|---|
| 1 `kind` | RCX (int) | `0xb` | sound category; indexes the per-kind tables below [code] |
| 2 `name` | RDX (`char*`) | `"mission_danger_01"` | resource name from `<game dir>/Media/Snd/sound.res`, NUL-terminated; the game copies it [code] |
| 3 `node` | R8 | `*(0x147fc6f88)` (`GlobalNode_`) | the node the sound is linked to; the stock radio passes the global node. Read the pointer, do not pass the address [code] |
| 4 | XMM3 (f32) | `60.0` | base volume [code] |
| 5 | `[rsp+0x20]` (f32) | `1.0` | pitch, multiplied by `coreTimeWrap_` [code] |
| 6 `volume*` | `[rsp+0x28]` | pointer to a float, **must be 1.0** | see the pitfall below [code][game] |
| 7 | `[rsp+0x30]` (u64) | `0` | second multiplier pointer (volume is not touched; `+0x90` of the sound object); the stock radio passes 0 [code] |
| 8 | `[rsp+0x38]` (u8) | `0` | reaches the last argument of the HGE play call (vtable `+0x150`), probably loop [guess] |
| 9 | `[rsp+0x40]` (i32) | `0` | picks one of three option-volume multipliers (`DAT_1403c1250..1264`); which slider each is: [guess] |
| 10 | `[rsp+0x48]` (u8) | `0` | no effect seen in `SFX_ComputeMixParams` besides the `param_3 == 0` test [code] |
| 11, 13 | `[rsp+0x50]`, `[rsp+0x60]` (u8) | `0`, `1` | [not read] |
| 12 | `[rsp+0x58]` (f32) | `0.0` | pan [code] |

Returns an f32 in XMM0: **1.0 = queued, -1.0 = dropped** [code]. Rust (`hf_ally`, `src/lib.rs`, `play_radio`):

```rust
type PlaySfxFn = unsafe extern "C" fn(i32, *const u8, usize, f32, f32, *mut f32, u64, u8, i32, u8, u8, f32, u8) -> f32;
let node: usize = read(0x1_47fc_6f88);               // GlobalNode_ (null early in start-up: skip)
let play: PlaySfxFn = std::mem::transmute(0x1_402e_30e0usize);
play(0xb, b"mission_danger_01\0".as_ptr(), node, 60.0, 1.0, vol_ptr, 0, 0, 0, 0, 0, 0.0, 1);
```
It ran from `hf_ally`'s battle-manager hook (`0x1402cc260`, the game thread) [game]. Other threads: untested, do not.

## The pitfall: the volume pointer (the reason v0.10.0 was silent) [game]
Argument 6 is stored in the sound object (`+0x88`). The per-frame updater (`0x1402e5000`, mislabeled `...sqrtf` in Ghidra) calls `FUN_1402e2da0` for every live sound, which ends with `volume *= *param_6` [code]. The stock radio stores the call's return value (1.0) in that float right after the call. v0.10.0 passed a float holding 0.0: the call returned 1.0 (`-> 1` in the log), `client.log` had no error, and nothing was audible. v0.10.1 initialises the float to 1.0: audible [game]. Rules:
* The pointer is **kept** for the life of the sound: never a stack local (use-after-return). `hf_ally` uses a ring of 8 statics, all `1.0f`.
* Both `playSFXSound` and `SFX_ComputeMixParams` null-check it (`if (p != 0)`), so **NULL should also work and is the simpler choice** [code]; untried in game.
* Debug rule: a logged `-> 1` with no audio points at volume (this pointer, argument 4, the game's volume sliders), not at the name lookup.

## The game's own GUI switch sounds [code, 2026-12-14]

The map-GUI buttons play `switch_on` / `switch_off` / `switch_press` from `Media/Snd/sound.res` on
channel `0xb`, and those three calls are a worked example of the table above:

| event | native site | name | volume (arg 4, XMM3) |
|---|---|---|---|
| cursor enters | `mainMap 0x140141076` | `switch_on` | `10.0` (`0x140352818`) |
| cursor leaves | `miscLabelsIntelBadges 0x140143a91` | `switch_off` | `10.0` (`0x140352818`) |
| press | `GUI_ClickFunc 0x140133cd8`, also `playGUISFX? 0x1402526e2` | `switch_press` | `80.0` (`0x140354854`) |

All three pass channel `0xb`, the owner `*(0x147fc6f88)` (`GlobalNode_`), pitch `1.0`
(`0x1403524d8`), **arg 6 = 0**, args 7-11 and 13 = 0, pan = `0.0`. So the game's own GUI sounds pass a
**NULL `fadeVolume` pointer**, which is the "NULL should also work" case above seen at real call sites
[code] (the radio passes a float instead).

Two things follow for a mod that wants its own control to sound like the stock ones:

* Replay these calls rather than inventing volumes; the press is deliberately much louder than
  on/off, and that ratio is what makes a stock button read as "responsive".
* Fire them from **state changes**, not from the draw and not from `Gui_OnHoverEnter` itself (that
  virtual runs for every element, so a direct hook plays sounds for vanilla controls too). The
  natural seam is whatever hook already sees the element's hover/press/leave: a
  `Gui_ResolveMediaName` detour ([rich-text-cells.md](../hf_graphics/rich-text-cells.md)) sees all
  three events, but it must de-duplicate - the engine resolves the *focus* art again on mouse release,
  so a naive "focus art resolved -> play `switch_on`" clicks twice. Keep a three-value state
  (`none`/`hover`/`pressed`) and map: `none -> hover` = `switch_on`, `hover -> pressed` =
  `switch_press`, `anything -> none` = `switch_off`, everything else silent (release is silent, and
  repeated resolves of one state are silent). Reset the state when the control is (re)built or
  re-shown, or a reused element fires a stray `switch_off` when the panel opens.

## Names and failures
* `sound.res` has 449 `Sound <name> { filename=Media\Snd\...wav  resgroup=3 }` blocks [file]. Radio lines live in `Media/Snd/RADIO/`; the `_eng` blocks (`mission_danger_01_eng` -> `RADIO_ENG/`) are the English set. The language is the `coreLanguage` global (`0x1403c0e1c`; 1 = Russian, 2 = English): the radio calls `String_AppendEngSuffix` (`0x1401b20f0`), which appends the literal `_eng` only when it is 2 [code, 1.163; decompiled 2026-11-07]. `hf_ally` v0.14.26 does the same for its lines; before that it passed only the plain (Russian) names.
* A name that is not in `sound.res`: returns -1.0 and writes `ERR: SX::play failed to get effect = <name>` to `client.log` (seen for `radio_landing_start_02`) [game: [runs/ui-events-and-screens.md](rendering/ui-events-and-screens.md)].
* Other -1.0 causes [code]: the `DEBUG_SOUND` flag is off, the kind's channel limit (`DAT_1403c2cc0[kind]`) is reached, HGE fails to start the channel. Per-kind tables: channel limit `DAT_1403c2cc0`, falloff radius `DAT_1403c2c88`, replace mode `DAT_147fc7668`; their values are **[not read]**.
* `hf_probe` (`hook_sounds`) detours this entry; a mod with a 15-byte precheck (`hf_ally`) then turns its sounds off. The hook list is in [hooks.md](hooks.md).

## Your own sounds: a file path is a valid name [code][game], `hf_voice` v0.1.2
`playSFXSound` resolves `name` with `CopyNameIntoMedia` (`0x1401702b0`): first the `Media_res` sound table; **if the name is not there it calls HGE `Effect_Load(name, 0)` (`AnotherHGE_` vtable `+0x138`), which loads it as a file path, and registers the handle under that name** (later calls hit the table). So a loose `.wav` plays with no `.res` edit and no vanilla file touched: pass `Media\Snd\custom\quite_sure.wav` (backslashes as in `sound.res`; the name is copied into a ~150-byte buffer). Put mod sounds in their own folder, `<game dir>/Media/Snd/custom/` (vanilla has `RADIO`, `RADIO_ENG`, `taunts`, `INTER`, `MUSIC`, `worm`). Format: the game's own are 16-bit stereo 44.1 kHz; BASS should take any PCM, an 8-bit mono 11.025 kHz file plays fine [game]. The other route, **recommended by another modder** and the one the game itself uses: add a `Sound <name> { filename=...  resgroup=3 }` block to a `.res` the game loads (here appended to `Media/Snd/sound.res`, CRLF file, backup `sound.res.orig_pre-hf_voice`), then pass the plain name. It costs an edit of a vanilla file (a Steam file verification or update restores it), but the sound becomes a normal named resource, loaded at start-up (a bad file shows in `hge.log`) and usable by any mod. `hf_voice` tests both side by side (F9 path, F11 name): **both work in play, as does the stock name (F10)** [game].

The call must run on the **game thread**. A per-frame, always-running site that works: `SomethingInputTask` `0x14018dbf0` (entry `48 8b c4 48 89 58 08 48 89 70 10`, 11 bytes), used by `hf_voice` (v0.1.2) through a `Trampoline` that pads the stack: **`sub rsp,8`, `preserved_call`, `add rsp,8`, then the stolen bytes** (`detour_trampoline`). Do **not** use plain `patch_call` on a function entry that has no `push` in its first bytes: patchy's register saver expects RSP 0 mod 16, an entry has 8 mod 16, and the Rust callback then faults in its first aligned SSE store (v0.1.0/v0.1.1 crashed this way: `ACCESS_VIOLATION address FA2514FB` on the first frame, before the callback could log anything). `patch_call` also runs the stolen bytes *before* the call, not after. `hf_ally`'s battle hook only works because its stolen prologue contains a `push rdi`. Poll keys with `GetAsyncKeyState` there and only while the game window is foreground, or the key fires while typing in another program. See [mods/voice.md](mods/voice.md).

## The stock radio, for reuse [code]
- `PlayRadioSounds?` (`0x1402d5910`, `(int* code, float* out)`): a 35-case table from a code to a radio line (`0` death, `1` evac, `3` stall, `0x10..0x14` lost energy/generator/leg/missile/engine, `0x15..0x19` craft launch/lost, `0x1b` kill, `0x1d..0x21` go0..go4 ...), then the call above with `*out = result`. Only its caller list is odd (one bogus Ghidra caller); it is reached through a function pointer or jump table.
- `String_BuildIndexedName` (`0x1401b1fb0`, `(char* base, int low, int high, char* infix)`, 78 instructions): a **generic name formatter**, not a sound function. It appends `infix` and a zero-padded number to `base`, writes the result into the global string at `0x1403c16b0` and returns its `c_str`. When `high` is non-zero the number is `Random_Int(low, high)` (HGE vtable `+0x108`, arguments `EDX`/`R8D`) and the draw is consumed even when `low == high`, so a caller that passes a fixed number still advances the game RNG; `high == 0` means `low` is used as-is. The sound system is only one of its callers: the same function names sprites and objects (`Gui_RenderDocks` builds `PIER_00`, `pier_00` and `landing_tower_01` with it), which is why hooking it as if it were a sound function is wrong. Mods that want a specific sound file just call `playSFXSound` with the exact name.
  Ghidra used to call it `Sound_BuildName` in the 1.163 program and `PlayRadioSound?` in the 1.151 one; both names are misnomers and were replaced on 2026-12-01, and both programs now carry the prototype above.
* Map code uses the same player: `mission_end`, `radio_kill_06` on `MAPMODE_RADIO_HANDSET` (listed in the next section).

## What `hf_ally` plays (v0.10.1/v0.10.2, config `ally_sounds`, default on)
| Event | Sound | Evidence |
|---|---|---|
| ally deployed into the battle | `mission_start_01..03`, random | log `ALLY sound (ally joins)`, all three variants, audible [game] |
| F8 retreat order given (at least one ally ordered) | `mission_danger_01` | log `ALLY sound (retreat key)`, audible [game] |
| ally retreated alive (left the roster after state 2, or extracted with the flagship) | `mission_end_01..03`, random | v0.10.3, **untested**; a ship shot down while flying out would also trigger it |
| ally destroyed | `radio_stall_01` or `radio_lost_energy_01`, one at random | v0.10.1 (trigger: state 6/7 in the roster) **did not fire** when an ally died [game]: a destroyed ship is not flagged 6/7, it leaves the roster with state still 1. v0.10.2 triggers on leaving the roster unless the last state was 2 (retreating) or 6/7, the ally was extracted, or no enemy was left; **untested** |

## Stopping a sound: the `Sound` record [code, 2026-11-15]

`playSFXSound` returns only `1.0`/`-1.0`, never a handle, so a mod cannot stop a sound through the
call itself. The game keeps a record per playing sound, which can be found to stop its channel.
The contributor reports a probe run (`hf_gun_mechanics` v0.15.0-probe) and three earlier crashes
(2026-11-15); those runs were not independently reproduced. The layout and native cleanup paths
below were checked against Ghidra's Steam 1.163 program on 2026-11-16 [code]. The corrected mod-side
stop recipes below have not been validated in game.

### The `Sound` struct (176 bytes, from Ghidra's type database)
| offset | size | field |
|---|---|---|
| `+0x00` | 8 | `vfTable` |
| `+0x08` | 32 | `name` (`EscadraName`) |
| `+0x28` | 4 | `channel` (int, the kind) |
| `+0x2c` | 4 | `handle` (int, the BASS handle) |
| `+0x58` | 4 | `volume` (float) |
| `+0x5c` | 4 | `pitch` (float) |
| `+0x60` | 4 | `pan` (float) |
| `+0x68` | 24 | `link` (`Link`) |
| `+0x80` | 1 | `noOwner` (byte) |
| `+0x88` | 8 | **`fadeVolume` (float\*)** — argument 6 |
| `+0x90` | 8 | `pitchScale` (float\*) — argument 7 |
| `+0x98` | 1 | `field0x98` |
| `+0x9c` | 4 | `falloffBand` (int) |
| `+0xa0` | 1 | `field0xa0` |
| `+0xa1` | 1 | `persistent` |
| `+0xa2` | 1 | `field0xa2` |
| `+0xa4` | 4 | `effVolume` (float) |
| `+0xa8` | 4 | `effPitch` (float) |
| `+0xac` | 4 | `effPan` (float) |

Note `+0xa4` is `effVolume`, **not** the volume you passed; that is `+0x58`. `+0x88` and `+0x90`
hold the two float pointers from arguments 6 and 7; a dedicated pointer can help identify a record.

### Finding your record
`somethingAudio` (`0x147fc7660`) is a **pointer variable** to an array of 13 pointers, one per kind
(`CreateSXSingleton` `0x1402e2480` does `somethingAudio = New(0x68)`). Each of those 13 points at the
kind's own array of `Sound*`, sized `New(count * 8)` where `count` is `DAT_1403c2cc0[kind]`.

```
kinds = *(u64*)0x147fc7660
array = *(u64*)(kinds + kind * 8)
record = *(u64*)(array + slot * 8)          // slot < DAT_1403c2cc0[kind]
```

**`DAT_1403c2cc0` is not a small channel count.** Read as 13 ints it is
`99, 5, 10, 4, 4, 3, 4, 4, 4, 10, 99, 999, 99` — kind 11 (the radio category, `0xb`) has **999**
slots. A sanity bound of 256 silently rejects it; use something generous.

After checking that the slot is non-null and points to a valid `Sound`, compare
`*(float**)(record + 0x88) == your fadeVolume pointer`. This identifies one record only if the pointer
is dedicated to that live instance. Reusing it for overlapping sounds can produce several matches;
the eight-slot status rings in `hf_voice` and `hf_ally` are not unique instance IDs.

`playSFXSound` keeps the requested kind in `record + 0x28` and inserts into that kind's array.
Scanning all 13 kinds is not a substitute for scanning the separate fizzled/dying list at
`DAT_147fc76a0`: displaced records leave the arrays and enter that list. In the examined paths,
they fade by reducing `volume` by `frame_time_ * 50.0` and are destroyed; no move-back path was found.
The list is circular: its global holds a sentinel pointer; each 24-byte node has `next` at `+0`,
`previous` at `+8`, and `Sound*` at `+0x10`. Any mod-side walk needs initialization/readability checks
and a bounded traversal. Do not cache a record or slot across game updates.

All lookup, stop and cleanup operations must run on the **game thread**, outside an in-progress
audio-container traversal. Keep both multiplier pointers valid until native cleanup finishes.

### Stopping the channel and letting the game clean up
Prefer leaving container removal to `Sound_UpdateActiveChannels` (`0x1402e4dc0`) [code]:

* For a validated live record, load the HGE object pointer from `0x143a119e0`, then its vtable,
  and call the function at vtable byte offset `+0x200` with `(hge, record->handle)`.
  This stops the channel, not the record. On the next maintenance pass `Sound_IsPlaying`
  (`0x1402e4910`) sees the stopped channel and the game destroys/removes the record.
* For a looping record (`field0x98 != 0`) with a live owner or `noOwner != 0`, writing **`-1.0`**
  to its non-null `fadeVolume` also makes `Sound_IsPlaying` return false on the next pass.
  `playStopFxSound` (`0x1402db4b0`) uses negative fade values for its ownerless loops.
  A shared pointer affects every qualifying record that uses it; do not reset/reuse it before
  cleanup if the intent is to stop those records.

These paths avoid manually freeing a record that the audio containers still reference. The HGE
stop path still requires a correctly identified live record and handle; it does not make arbitrary
memory safe to pass to the engine.

### Native destruction is only part of removal
The record's scalar-deleting destructor is vtable slot 0, called with `(record, 1)`. The dispatch
itself is shown below **only to explain the ABI; it is not a complete removal recipe**:

```rust
// SAFETY: requires a live, validated Sound on the game thread and native-compatible
// pointers. The owning audio container must also be cleaned up; see below.
let vtable: usize = *(record as *const usize);
let destructor_address: usize = *(vtable as *const usize);
let destroy: unsafe extern "C" fn(usize, u32) -> usize =
    std::mem::transmute(destructor_address);
destroy(record, 1);
```

`Sound_ScalarDeletingDestructor` (`0x1402e2c10`, vtable `0x140376598`) stops the handle through HGE `+0x200`
if HGE `+0x220` reports it playing. It writes `-1.0` to a non-null `fadeVolume` only when
`link.node != NULL || noOwner != 0`, unlinks the **owner Link**, frees the name, and frees the record
when `deleteFlag & 1` is set. **It does not remove audio-container membership or update counters.**

`Sound_UpdateActiveChannels` separately clears the array slot and decrements the live-sound counter
at `0x147fc769c`. For a dying-list entry it instead unlinks/frees the list node, decrements the list
count at `0x147fc76a8`, and decrements the live-sound counter. `Sound_CompactAudioChannelArrays`
(`0x1402e4c00`) likewise performs container cleanup outside the destructor and resets the live counter
at the end. Calling the destructor alone leaves a dangling audio-container pointer, risking
use-after-free or double-free on the next walk. Do not free the record yourself.

### Why muting is not enough
After checking a non-zero handle and HGE `Channel_IsPlaying` (`+0x220`),
`Sound_IsPlaying` (`0x1402e4910`) applies these lifetime conditions:

```c
if ((sound->link).node == NULL && sound->noOwner == 0) {
    return sound->field0x98 == 0; // detached/lost owner, not originally ownerless
}
if (sound->field0x98 == 0) return true;
if (sound->fadeVolume == NULL) return true;
return *sound->fadeVolume >= 0.0f;
```

`playSFXSound` sets `noOwner = (owner == NULL)`, so an originally ownerless sound takes the
second path, not the first. Non-looping records skip the fade lifetime test; looping records that
reach it accept **zero**. Thus `0.0` mutes but does not request removal. Records sharing a multiplier
can all be muted/unmuted together; repeatedly creating loops can accumulate simultaneous playback.
Use an explicit stop path rather than treating mute as destruction.

Also: `playSFXSound` resets `*fadeVolume` from `-1.0` to `0.0` on the next call, so `-1.0` is only a
momentary "dead" marker, not a reliable flag to poll.

### Reported probe failures and corrected interpretation
The contributor reported these failures on 2026-11-15; crash reproduction and the original probe
implementation have not been independently checked. The pointer interpretation is corrected here
from native assembly [code, 2026-11-16]:

1. **Confusing an object, its vtable, and a function pointer.** `0x143a119e0` holds the HGE object
   pointer: `hge = *(u64*)0x143a119e0`, `vtable = *(u64*)hge`,
   `stop = *(u64*)(vtable + 0x200)`. Pass `hge` as `this`, not the global's address or the vtable.
   `Init_HGE` (`0x1401ad080`) stores `CreateHGE(0x180)` there; the destructor loads the object,
   then its vtable, then calls `[vtable + 0x200]`. Calling a table address as code can explain an
   execution fault in the `0x14036xxxx` data region, but does not establish the reported crash's cause.
2. **Reading a handle from an unidentified record.** Validate the live `Sound` before using its
   `+0x2c` handle. Calling a destructor on an unidentified pointer is not safer: it also dereferences
   that pointer and may free unrelated memory.
3. **Comparing the leaked name pointer instead of the name.** A helper that allocates a `CString` per
   call returns a new pointer every time, so a pointer comparison always reports "changed" and the
   sound is re-created on every trigger. Compare the string.

## Open
* Kind falloff/timer tables; remaining flag semantics for arguments 8-11 and 13; other threads;
  NULL for argument 6 and the corrected stop recipes still need in-game validation.
* Roadmap item "audio cue when aircraft intercept" ([roadmap.md](roadmap.md)) now has its play recipe: `radio_kill_06` through this call.

## Sounds seen in the map code [code, 1.151 names]
Moved from the retired `systems.md` (2026-10-19).

Fleet update: `mission_end` (radio, at most once per 3 s), `turbine_01`, `pump`, `pump_on`, `pump_off`, `engine_rocket_03`, `engine_ignit_int`, `env_horn`, `env_ship_landing`. Intercept: `radio_kill_06`. Refuel: `refueling_start/loop/stop`. To play any of these from a mod: [sound.md](sound.md).
