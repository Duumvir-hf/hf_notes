# Escape-pod damage popup: v1.0 reparented the ship Creature under the pod

Status: cause read from decompiled executables **2026-12-29 [code]**; old behaviour observed in play by the user **[game: user]**. Addresses: v1.0 = `Highfleet.exe.unpacked.exe` 1.0, v1.163 = `Highfleet.exe.unpacked.exe` 1.163, image base `0x140000000`.

Short answer: in v1.0 `RemoveLostAIShip` did not kill the lost ship's `Creature` when an active escape pod (logic 210) was present. It detached the ship `Creature` from its master and attached it under the pod, then skipped `killSelf`. The TADS damage popup is linked to that ship `Creature` and reads its per-frame bounds centre, so the popup travelled with the pod. By v1.13 and later the reparenting was removed and `killSelf(ship)` always runs, so the Creature stops updating and the popup stays frozen where the ship died.

## Popup anchor (unchanged in both versions)

- Creator: `TadsDamage_AddEntry`:
  - v1.0 `FUN_14024e3a0`; v1.163 `0x14028b560`.
- Drawer: `TadsDamage_DrawPopups`:
  - v1.0 `FUN_140261820`; v1.163 `0x1402a19c0`. See [battle-hud-callouts.md](../../../hf_graphics/battle-hud-callouts.md) sections 6-7.
- Each entry stores a Link to the ship `Creature` at `entry+0x08`. `AddEntry` resets the entry timer at `entry+0x1c` to `1.0f`.
- `DrawPopups` decrements the timer by the frame delta. When it is `<= 0`, it recomputes the stored world position `entry+0x38/+0x3c` from the ship `Creature`'s bounds centre plus the Body offset:
  - v1.0: `Creature+0x168c/+0x1690` + `Body+0x238/+0x23c`.
  - v1.163: `Creature+0x1840/+0x1844` (`m_bounds_center`) + `Body+0x240/+0x244`.
- The bounds centre is written by `Creature_CalculateStats`:
  - v1.0 `FUN_140078b40`; v1.163 `0x14007fcf0`.
- In v1.163 `Creature_RecalcStatsPass` `0x140287370` (called from `SomethingPreTask` `0x140286e40`) runs `Creature_CalculateStats` each frame for active creatures, so the popup normally follows a living ship.

## Old v1.0 `RemoveLostAIShip`: ship Creature attached under the pod

v1.0 `ShipStatusCheck` `FUN_140065c50` calls `RemoveLostAIShip` `FUN_140066c30`. It sets the ship's driver state (`+0xb44 = 6`) and loops the evac-pod list at ship `+0x1378` (same list as `1.163 +0x1450`; in 1.163 it is filled in `Creature_AccumulatePartStats` at `0x1400729b6` with links to parts whose logic id is `0xd2` = 210).

For the first pod in that list that is active and has `mdl_covered == 0.0` (old `part+0x804`):

1. starts the pod logic (`FUN_140043ab0`; 1.163 equivalent `Body_StartLogic` `0x14004a020` only sets logic-active and pivot fields);
2. sets the pod's side/alignment (old `part+0x394` = ship `+0xa6c`);
3. calls `ship->vtable+0x68(ship)` (old Creature vtable `0x140309978`, slot `+0x68` = `0x140244a00`: remove the ship Creature from its master);
4. calls `pod->vtable+0x50(pod, ship, 0, 0)` (old slot `+0x50` = `0x140016930`; `Body::Add` equivalent, 1.163 `0x140019ab0` -> `Node::add` `0x14027f970`, which sets `ship->master = pod`);
5. moves crew from the ship's crew quarters (old list `+0x13a8`; part crew count old `+0x7c4`) into the pod;
6. sets `bVar5 = true`.

After the loop, v1.0 has:

```c
if (bVar5) goto LAB_140066e12;   // pod found: skip killSelf(ship)
(**(code **)(*param_1 + 0x48))(param_1);  // no pod: killSelf(ship)
```

So with an escape pod the ship `Creature` stays alive, is reparented under the pod, and its per-frame `m_bounds_center` keeps being recomputed; the popup, which reads that bounds centre, follows the pod [game: user]. With no usable pod the ship Creature is killed as usual.

## Newer versions: reparenting removed, ship always killed

The pod loop and crew transfer remain, but the two hierarchy calls are gone and `killSelf(ship)` is unconditional:

- v1.13: removal body reached at the tail of `ShipStatusCheck` `0x140066ff0`.
- v1.14: `RemoveLostAIShip` `0x1400681e0`.
- v1.163: `RemoveLostAIShip` `0x14006bc10`.

`killSelf(ship)` (`vtable+0x48`, v1.163 `0x140073520` -> `Body_Kill` `0x140049ea0` -> `Node_KillSelf` `0x1402805d0` -> `KillAndQueueDead` `0x1402805e0`) removes the ship Creature from its master, clears its links (including the pods' `owner` links), sets state 0 and queues it on `DeadNodeList`. It is no longer in the active stats pass, so its bounds centre stays at the death position and the popup stays there.

## Pod retreat and Creature lifetime (no leak)

Old v1.0 logic 210 is at `0x140030753` inside `creatureLogic` `0x14002fb10` (old dispatch table byte index at `0x14003f2a0`, target offsets at `0x14003f26c`; logic id read from old `part+0x384`, logic-active at old `part+0x388`). At the bounds check it calls `FUN_1401ede50` (old `Body_IsInsideLevelBounds`). When outside:

1. it calls old `Creature_OnDestroyed` `FUN_1401e3460(pod)`;
2. `FUN_1401e3460` returns the pod's crew (`pod+0x7c4`) to the pools;
3. it sees `pod.owner` (`Body+0xb8`) non-null -- still the ship Creature -- and calls old `Ship_ExtractFromBattle` `FUN_1401e2280(ship, 0)`;
4. `Ship_ExtractFromBattle` checks `Node_GetRootPart` `FUN_140042ba0` -> master == `Level_m_world` (`DAT_147eca7e0`) and takes the dead branch because driver state is 6 (`+0xb44`). It detaches the ship, detaches non-frame parts (transferring them to the trade node or `Shop_TransferItemForLocation`), calls `Creature_CalculateStats` `FUN_140078b40`, then calls `killSelf(ship)`;
5. `FUN_1401e3460` then calls `killSelf(pod)`.

Both objects go through `KillAndQueueDead` to `DeadNodeList` and are freed by the dead-node collector. The ship Creature therefore lives through the pod flight and is deleted on pod retreat (or earlier if the pod is destroyed or battle teardown runs); it is not leaked.

Current v1.163: the ship is already killed at `RemoveLostAIShip`, so the pod's owner link is cleared. On pod retreat logic 210 (`0x1400357d6`) calls `Creature_OnDestroyed` `0x140210620`; `pod.owner` is null so `Ship_ExtractFromBattle` `0x14020ef30` is skipped, crew is returned and the pod is killed. `Battle_CleanupBodiesType210` `0x1402106a0` also sweeps active logic-210 bodies during cleanup.

## Why it existed and why it changed

**[inference]** The v1.0 reparent looks deliberate: pod exit cleanup calls `Ship_ExtractFromBattle(pod.owner)`, so keeping the ship Creature alive as the pod's owner lets the pod's retreat path perform the ship's extraction/parts cleanup. The popup following the pod was an accidental side effect of keeping that Creature active.

**[inference]** The later change removed the reparenting and kills the ship immediately, in favour of explicit pod logic/cleanup (pod side flags, crew return, type-210 sweep). Likely reasons are lifecycle robustness: a live Creature parented under a part breaks the normal world hierarchy, keeps the ship in per-frame stats/roster logic, and makes ship cleanup depend on the pod leaving the level. There is no evidence the popup behaviour was intentionally removed.

## Versions checked and open items

- Old behaviour: v1.0 `just-installed 1.0\HighFleet\Highfleet.exe.unpacked.exe`.
- New behaviour: v1.13 (`pirated 1.13\HighFleet.v1.13\Highfleet.exe`), v1.14 (`pirated 1.14\HighFleet.v1.14\Highfleet.exe`), v1.163.
- `pirated 1.12\Game\Highfleet.exe` is packed/encrypted (`.text` entropy ~7.999), so the exact change version is only narrowed to between v1.0 and v1.13. Any unpacked 1.01-1.12 build would settle it.
- Restoring the look in v1.163: simplest is a small hook that makes the popup use the pod's position once the ship is dead; faithfully restoring the reparent (`ship->vtable+0x68`, `pod->vtable+0x50`, skip `killSelf`) is mechanically small but needs in-game testing against 1.163 roster/battle-end/skirmish logic.
