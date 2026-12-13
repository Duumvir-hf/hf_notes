# hf_agent: GUI observation and input bridge

[Mods index](README.md) · [Agent bridge for the library](../../../hf_agent/README.md) ·
[GUI layout and click path](../findings/gui-render/gui-layout.md)

`hf_agent` is not a gameplay mod. It exposes the live native `GUI` element tree
as JSON and executes a small command set from a file mailbox, so an external
program can read the interface and click/press keys without pixels or OCR.

| | |
|---|---|
| Repo | local only: `hf_agent/` (workspace root), `Cargo.lock` committed |
| DLL | `hf_agent_v<version>.dll`, one version at a time |
| Config | `Modloader/config/agent.json` |
| Mailbox | `Modloader/agent/` (`state.json`, `command.json`, `result.json`) |
| Client | `hf_agent/client/hf_agent.py` (stdlib only, optional OpenAI-compatible planner) |
| Game | Steam 1.163 only, refused otherwise |

## What it observes

One element per visible native widget: `m_guid` identifier, `m_text`,
`m_value_str`, `m_value`, `m_note`, `Body.screenPos`, `m_clickable`, toggle state
(`+0xC7D`) and `Body.computedOpacity`, plus the campaign/menu/battle/editor gates,
frame size and cursor. Written on the game thread every `observe_interval_ms`
(default 200 ms) with a temp-file rename.

## What it does

| Command | Native path |
|---|---|
| `click` by id or text | resolve in the registry, then `element->vtable[+0x108](element, button, inputRecord)` — the same call `Map_HandleMouseInput` makes on mouse release |
| `key` tap/down/up | `Input_PushEvent(hge, 1 or 2, vk, 0, 0, 0, 0)` — the engine's own event record |
| `move` | `Input_PushEvent(hge, 5, 0, 0, 0, x, y)` |
| `wheel` | `Input_PushEvent(hge, 6, delta, 0, 0, 0, 0)` |

The tick runs from an entry detour of `Player_SendThrustCommands`
(`0x1402A9300`, the last call of the `SomethingInputTask` frame), not from the
shared `hf_mod_support::gui_hooks` table: the installed ally/CCU/ACES DLLs were
built with three participant slots, so a fourth role cannot register without
rebuilding them. The site is unowned by any released mod.

## Limits

- Reproduces the **release** half of a click; the mouse-down phase (active
  element, drag arming) is not replayed, so drag-and-drop is out of scope.
- Elements are re-resolved and registry-checked on every click, so a stale id
  fails instead of clicking the wrong widget.
- Writing `state.json` happens on the game thread; keep the interval at 200 ms or
  slower unless faster feedback is worth the hitch.

## Status

v0.1.1 installed 2026-12-11 (`Modloader/mods/hf_agent_v0.1.1.dll`), cross-built
with `cargo xwin`, hash verified after install. **Not run in game yet** — no
in-game validation of the observation payload, the click dispatch or the input
injection.
