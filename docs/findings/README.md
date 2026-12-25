# Findings by topic

[Home](../../README.md) · [Detailed catalog](../README.md) · [Open questions](../open-questions.md)

Durable answers and their evidence, grouped by the game system they explain. Evidence tags are defined in the [catalog](../README.md). A dated note is not necessarily a current status report; consult [STATUS.md](../../STATUS.md) for open work.

| Topic | Start here | Scope |
|---|---|---|
| [AI](ai/README.md) | [Behaviour states](ai/ai-behaviour-states.md) | Tactical decisions, steering, flares, launch groups, telemetry and hf_ai design |
| [Aircraft](aircraft/README.md) | [Carrier loadouts](aircraft/carrier-plane-loadouts.md) | Plane loadouts, combat modes, flight and custom aircraft |
| [Combat](combat/README.md) | [Weapons index](combat/weapons-index.md) | Guns, ammo, shells, missiles, flares and damage |
| [Crashes](crashes/README.md) | [Aircraft out-of-bounds crash](crashes/aircraft-logic-oob-crash.md) | Crash investigations and upstream bug reports |
| [Engine](engine/README.md) | [Source-file names](engine/source-file-names.md) | Executable internals, [GUI shell frames and Patchy stack caveats](engine/gui-shell-initializer-frame.md), [supplies-room hover, tooltips and depth](engine/supplies-room-hover-tooltip.md), logic dispatch, input and hot reload |
| [GUI render](gui-render/README.md) | [Strategic-map GUI render path](gui-render/README.md) | Render gates, map post-process lighting and glitch, element lifecycle, hidden native arguments, [part tiles and CP1251 captions](gui-render/06-part-tiles-captions-tooltips.md) |
| [Performance](performance/README.md) | [Battle GPU/multicore feasibility](performance/battle-performance-gpu-multicore.md) | Per-frame battle hot paths, GPU candidates, multicore rejection and measurement plan |
| [Physics](physics/README.md) | [Hull rotation overview](physics/hull-rotation-behaviour.md) | Box2D, ship bodies, engines, stabilisers, heat and landing legs |
| [Ships](ships/README.md) | [Ship profiles](ships/ship-profiles.md) | Ship properties, serialization, allies, battle results and the [editor snap/attach stale-pair bug](ships/editor-snap-attach-stale-pair.md) |
| [Simulator](simulator/README.md) | [Research overview](simulator/simulator-research.md) | Simulation settings, reconstruction, telemetry formats and validation methods |
| [Strategy and terrain](strategy/README.md) | [Scenario dispatcher](strategy/level-seria-dispatcher.md) | Campaign systems, reinforcements, end game, strategic missiles and battle terrain |

Related: [rendering and HUD](../rendering/README.md), [dated validation runs](../runs/README.md), [Ghidra change history](../ghidra/README.md), [datasets](../data/README.md).
