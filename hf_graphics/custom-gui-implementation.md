[Index](README.md) · [Native GUI cookbook](native-gui.md) · [Evidence legend](../docs/README.md)

Filed **2026-12-11** from the maintainer's `custom_gui_agent_guide.md`
(workspace root, 2026-12-09), written against the shared Ghidra program and the
live 1.163 executable. Struct layout and function identities were re-checked on
2026-12-11 against the same program; the field table here is the automation view,
while [the full datatype](../ref/ghidra_export/2026-12-11/gui_Highfleet.exe.unpacked.exe.h)
carries the per-field evidence comments.

**Corrections applied when filing** (they supersede the original text below):

- `0x14012a620` is `GUI_CopyConstructor` (Ghidra rename), not the default
  constructor. Allocate with `operator new 0x140334094` and run
  `GUI_DefaultConstructor 0x14012a910`.
- The `GUI_HandleClick` entry is `0x14012d050`; `0x14012d0fd` is the
  `GUI_ClickFunc` call area inside it, not an entry point.
- `+0xDB0` has no property binding and no reader in the `GUI` datatype (it is
  `unknown_0db0h`, only covered by the adjacent `m_fontblend` store). The
  "text glitch/jitter timer" reading is the guide's own `[code]`, not a named
  native field.
- `Body+0x218` (element size) is the guide's `[code]`; the Ghidra `Body`
  datatype leaves `0x210..0x220` undefined, so it is not registered or named.

# Custom `GUI` element implementation (1.163)

> **Audience:** Coding / modding agents creating or cloning custom `GUI` widgets.  
> **Status:** All offsets and behaviors below are verified directly against `Highfleet.exe` 1.163 (`struct Body` = `0xA40`, `struct GUI` = `0xE70`).

---

## 1. The Actual Draw & Click Pipeline

Do **not** hook or patch `Gui_RenderElementPass` (`0x14014f370`) for custom widgets. It is a hardcoded 30-branch `if/else if` dispatcher keyed on vanilla `GUI.guid` strings (`INV_SLOT`, `LOOT_BOX`, `MAP_SKY`, etc.). For any custom widget with a unique `m_guid`, `Gui_RenderElementPass` is a **no-op**.

### Render Chain (per frame)
1. **`Gui_Draw` (`0x140166420`; vtable `+0x238`, slot pointer `0x140361110`)** *(formerly misnamed `Gui_DrawAmmoPanel`)* or **`Panel_Draw` (`0x140167310`)**:
   - Applies proximity fade if `GUI.interactiveOpacity` (`+0xCA4`) != `0`.
   - Calls **`Body_Draw` (`0x14004bed0`)** *(formerly misnamed `handleAmmoInBattle?`)*:
     - If `Body.meshRender` (`+0x8EC`) != `0`, calls **`Body_DrawMeshPolygon` (vtable `+0x248`)** using `Body.meshColor` (`+0x8F0`).
     - Calls `Creature_DrawLinkSprites` (vtable `+0x268`).
   - Renders widget text (`text` + `note`, or `valueStr` when `textable != 0`, plus `str` via `Text_DrawRichLabel`).
   - Calls **`Gui_DrawFlashOverlay` (vtable `+0x2D0`)** — draws pulsing overlay if `GUI.alarm` (`+0xE08`) != `0.0f`.
   - Calls **`Gui_DrawElement` (`0x14012e7e0`, vtable `+0x350`)** → `Gui_RenderElementPass` (`0x14014f370`).

### Click Chain
1. **`GUI_HandleClick` (`0x14012d050`; `0x14012d0fd` is the `GUI_ClickFunc` call site)**:
   - Guards on `GUI.clickable` (`+0xCA0`) != `0`.
   - If `GUI.checkable` (`+0xCA1`) != `0`, toggles checked state via vtable `+0x318` / `+0x320`.
   - **CRITICAL:** If unchecked (`+0xC7D == 0`) and not text-editing (`+0xC98 == 0`) and `backnameFocus.length != 0`, it calls **`Gui_ResolveMediaName(this, backnameFocus.c_str())`**.
   - Calls **`GUI_ClickFunc` (`0x14012f120`)** and returns `1`.

---

## 2. Mandatory Rules to Prevent Known Bugs

### Bug A: Widget Disappears When Clicked
- **Cause 1 (`backnameFocus` resolution failure):** `GUI_HandleClick` passes `GUI.backnameFocus` (`+0xAD8`) to `Gui_ResolveMediaName` (`0x14016bc70`). If that string is non-empty and not found in `Media.res`, `Gui_ResolveMediaName` overwrites `GUI.mediaHandle` (`+0xB78`) with **`NULL`**, causing the background to vanish.
  - **Fix:** Set `backname` (`+0xAB8`), `backnameFocus` (`+0xAD8`), and `backnameUse` (`+0xAF8`) to valid `Media.res` names (e.g., `"gui_std"`, `"gui_std_focus"`, `"gui_std_click"`), **or** explicitly clear `backnameFocus` to `""` (`length = 0`) if you do not want hover/click background swapping.
- **Cause 2 (Vanilla `GUI_ClickFunc` side effects):** Falling through to vanilla `GUI_ClickFunc` (`0x14012f120`) can hide, close, or mutate cloned elements.
  - **Fix:** Intercept your custom `GUI.guid` (`+0xA40`) at the `GUI_ClickFunc` entry hook, run your mod handler, and **return early** to swallow the click.

### Bug B: Wrong Tint / Invisible Text or Sprites
- **Cause 1 (`Panel_Draw` alpha overflow):** `Panel_Draw` computes text color as:
  ```cpp
  uint32_t col = (int)(this->computedOpacity * 255.0f) * 0x1000000 + this->fontcolor;
  ```
  It **adds** (`+`) instead of masking `& 0x00FFFFFF`. Passing `0xFFRRGGBB` into `fontcolor` overflows the alpha byte.
  - **Fix:** Always store **`0x00RRGGBB`** (alpha byte = `0x00`) in `GUI.fontcolor` (`+0xA8C`). *(Base `Gui_Draw` masks with `& 0xFFFFFF`, so `0x00RRGGBB` works cleanly in both.)*
- **Cause 2 (Color format mismatch):**
  - `GUI.fontcolor` (`+0xA8C`): `0x00RRGGBB` (int32).
  - `Body.meshColor` (`+0x8F0`): `0xAARRGGBB` (uint32, ARGB). Only drawn if `Body.meshRender` (`+0x8EC`) != `0`.
  - `Sprite.colorR/G/B/A` (`+0x118..+0x124`): **four `float`s** in `[0.0f, 1.0f]`.
  - `Body` computed opacity (`+0x98C`): `float` in `[0.0f, 1.0f]`. If `0.0f`, text and mesh alpha become `0`.

### Bug C: Flickering / Jittering / Fading
Verify every one of these fields on custom or cloned `GUI` instances:
1. **Unique `GUI.guid` (`+0xA40`):** Never leave a cloned widget's `guid` set to a vanilla name (e.g., `LOOT_BUTTON`, `MAP_SKY`, `INV_SLOT`, `TITLE_MARK`), or `Gui_RenderElementPass` will overwrite its sprites, position, or alpha every frame.
2. **`GUI+0xDB0` (`float` glitch/jitter flag) = `0.0f`:** If non-zero, `Gui_Draw` runs a per-glyph jitter loop with `Math_OscillateSin` alpha oscillation and random XY offsets.
3. **`GUI.interactiveOpacity` (`+0xCA4`) = `0`:** If non-zero, `Gui_Draw` overwrites `Body.opacity` down to `0.01f` whenever a player ship is within 80–200px.
4. **`Body.shakeEnabled` (`+0x91E`) = `0`:** `Body` defaults this to `1`, applying camera-shake offsets during screen projection.
5. **`GUI.alarm` (`+0xE08`) = `0.0f`:** If non-zero, `Gui_DrawFlashOverlay` pulses an overlay sprite (and plays SFX) every frame.
6. **`GUI.checkable` (`+0xCA1`) = `0`:** Unless you explicitly want toggle state (`+0xC7D`).

---

## 3. Verified Struct Offset Quick-Reference

> All strings are MSVC 32-byte SSO `std::string` (`EscadraName`: `0x00` 16B buf/ptr, `0x10` `uint64_t length`, `0x18` `uint64_t maxLength`, default `maxLength = 0xF`).

### `Body` Base (`+0x000` – `+0xA3F`)
| Offset | Type | Field | Notes |
| :--- | :--- | :--- | :--- |
| `+0x128` | `Vec2` | `position` (`x`, `y`) | World/local position; updated via `setXposYpos` (`0x1400520b0`). |
| `+0x218` | `Vec2` | `size` (`w`, `h`) | Used by `Panel_Draw` & `Gui_Draw` to center text (`screenPos - size * 0.5`). |
| `+0x8C0` | `CVec<Sprite*>` | `sprites` | `begin` (`+0x8C0`), `end` (`+0x8C8`), `cap` (`+0x8D0`). |
| `+0x8EC` | `uint8_t` | `meshRender` | Set `0` unless you want `Body_DrawMeshPolygon` flat fill. |
| `+0x8F0` | `uint32_t` | `meshColor` | Packed ARGB (`0xAARRGGBB`). |
| `+0x8F8` | `float` | `opacity` | Base opacity (`0.0f`–`1.0f`). |
| `+0x90C` | `float` | `z` | Depth / draw ordering. |
| `+0x91C` | `uint8_t` | `gui` | `1` for GUI elements. |
| `+0x91E` | `uint8_t` | `shakeEnabled` | **Must be `0`** for stable HUD elements. |
| `+0x91F` | `uint8_t` | `issuperlay` | Superlay flag. |
| `+0x95C` | `Vec2` | `screenPos` (`x`, `y`) | Cached screen-space origin read by all draw passes. |
| `+0x98C` | `float` | `computedOpacity` | Effective opacity (`0.0f`–`1.0f`) used by text & mesh drawers. |

### `GUI` Extension (`+0xA40` – `+0xE6F`)
| Offset | Type | Field | Notes |
| :--- | :--- | :--- | :--- |
| `+0xA40` | `std::string` | `guid` (`m_guid`) | **Must be unique** to avoid `Gui_RenderElementPass` collisions. |
| `+0xA60` | `std::string` | `valueStr` | Text drawn when `textable != 0`. |
| `+0xA8C` | `int32_t` | `fontcolor` | **Use `0x00RRGGBB`** (alpha byte `00`). |
| `+0xAB8` | `std::string` | `backname` | Default background media name (`"gui_std"`). |
| `+0xAD8` | `std::string` | `backnameFocus` | Loaded on click by `GUI_HandleClick`. Must be valid or `""`. |
| `+0xAF8` | `std::string` | `backnameUse` | Click/use background media name (`"gui_std_click"`). |
| `+0xB38` | `std::string` | `forename` | Foreground sprite name (loaded to `+0xB90` by `GUI_Load`). |
| `+0xB58` | `std::string` | `bagetname` | Frame sprite prefix (`_corner` → `+0xB98`, `_side` → `+0xBA0`). |
| `+0xB78` | `void*` | `mediaHandle` | Cached handle written by `Gui_ResolveMediaName`. |
| `+0xC7D` | `uint8_t` | `isChecked` | Checked state flag. |
| `+0xC98` | `uint8_t` | `isEditing` | Text-edit active flag (draws blinking `|` cursor). |
| `+0xCA0` | `uint8_t` | `clickable` | `1` to receive clicks in `GUI_HandleClick`. |
| `+0xCA1` | `uint8_t` | `checkable` | `0` for normal buttons. |
| `+0xCA2` | `uint8_t` | `textable` | `0` = normal (`text`+`note`), `1` = input (`valueStr`). |
| `+0xCA4` | `uint8_t` | `interactiveOpacity` | **Must be `0`** to disable ship-proximity fade. |
| `+0xCA8` | `std::string` | `text` (`m_text`) | Primary label text. |
| `+0xCE8` | `std::string` | `note` (`m_note`) | Appended directly after `text`. |
| `+0xD08` | `std::string` | `str` (`m_str`) | Rich-text label drawn via `Text_DrawRichLabel`. |
| `+0xD88` | `std::string` | `fontname` | Default `"flash_large_shadow"`. |
| `+0xDA8` | `float` | `fontScale` | Default `1.0f`. |
| `+0xDAC` | `int32_t` | `fontBlend` | Default `2`. |
| `+0xDB0` | `float` | `textGlitchTimer` | **Must be `0.0f`** to prevent glyph jitter/flicker. |
| `+0xDB4` | `int32_t` | `align` | `0` = left, `1` = right, `2` = center. |
| `+0xDBC` | `Vec2` | `textShift` (`x`, `y`) | Text pixel offset. |
| `+0xE08` | `float` | `alarm` | **Must be `0.0f`** to disable flash overlay. |

---

## 4. Safe Spawning Checklist for Agents
1. Allocate/construct via the engine's `GUI` constructor (`0x14012a910`, after `operator new 0x140334094`) or clone a clean template, then **immediately overwrite `guid` (`+0xA40`)** with a unique mod prefix (e.g., `"MOD_MY_BTN"`).
2. Set `backname`, `backnameFocus`, `backnameUse` to valid `Media.res` names (or `""` for `backnameFocus`), then call **`GUI_Load` (`0x140163110`)**.
3. Set `fontcolor` as **`0x00RRGGBB`**.
4. Explicitly zero: `shakeEnabled` (`+0x91E`), `interactiveOpacity` (`+0xCA4`), `textGlitchTimer` (`+0xDB0`), `alarm` (`+0xE08`), `meshRender` (`+0x8EC`).
5. Handle clicks by matching `guid` in the **`GUI_ClickFunc` (`0x14012f120`)** entry hook and returning early.