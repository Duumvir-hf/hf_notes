# Native causes of the CCU overlay mismatches (1.163)

Program `Highfleet.exe.unpacked.exe v1.163`, image base `0x140000000`. Study date 2026-12-09,
round 2. Read-only Ghidra.

The four in-game cases persist in CCU v0.3.60, after the failed M11-only attempt was reverted:
wrong brightness when landed; overlay vanishes on missile target selection; overlay stays on
the landing ship-selection screen; button vanishes under the ESC shade. These notes look for
the **native** owner of each state and the native way to attach the overlay art.

| Note | Topic |
|---|---|
| [n1-missile-targeting.md](n1-missile-targeting.md) | What missile target selection actually changes, and the predicate that should gate the overlay |
| [n2-landing-esc.md](n2-landing-esc.md) | Landing ship-selection and ESC: native visibility state |
| [n3-native-attachment.md](n3-native-attachment.md) | How the panels and their knob sprites are drawn; attaching overlay art natively |
| [n4-panel-composite.md](n4-panel-composite.md) | Why the native knob child is under `MAPMODE_FLEET`, the panel composite, and shading |
| [n5-cursor-landing.md](n5-cursor-landing.md) | Cursor vs the M11 button, and the post-landing button state |
| [n6-native-mapmode-children.md](n6-native-mapmode-children.md) | Native `MAPMODE_FLEET` knobs, counter and button: return hook, shell order, layers and input |
| [n7-map-marker-projection.md](n7-map-marker-projection.md) | Strategic-map marker parallax (`Gfx_WorldToScreenShaken`), `MapShipBody.marker_screen_pos`, `Player_GetAimPoint`, `displayLables` range circles and `MISSILE_MARK` arrow |
| [annotation-functions.md](annotation-functions.md) | Implemented function names, plates and vtable-slot labels from `custom_gui_agent_guide.md` |
| [annotation-structs.md](annotation-structs.md) | Implemented `Body`/`GUI` field names/types from the guide, with conflicts/skips |

Parent index: [../README.md](../README.md). Draw order: [../04-draw-order-and-symptoms.md](../04-draw-order-and-symptoms.md).
