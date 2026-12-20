# CCU strategic shelling, map shake, scaling and tactical HUD (1.163)

Status: game-RE facts gathered from the `highfleet-allies` CCU and ally source,
docs and changelogs (Steam 1.163, image base `0x140000000`). The mods are the
implementation; this note records the native functions, offsets and behaviour
they rely on. Local references:
[`highfleet-allies/docs/strategic-shelling.md`](../../../../highfleet-allies/docs/strategic-shelling.md),
[`shell-launch-speed.md`](../../../../highfleet-allies/docs/shell-launch-speed.md),
[`combat-level-scaling.md`](../../../../highfleet-allies/docs/combat-level-scaling.md),
[`tactical-hud.md`](../../../../highfleet-allies/docs/tactical-hud.md),
[`ship-switching.md`](../../../../highfleet-allies/docs/ship-switching.md),
[`support-carrier.md`](../../../../highfleet-allies/docs/support-carrier.md).

## Strategic shelling native integration

- Fleet and map entry points: `PLAYER_ESCADRA` `0x143a13eb0`;
  `Escadra_FindLandingShipNode` `0x1400f5b40`; `GetPropertyLinkedObject`
  `0x14021b070`; `GetStats` `0x140281e00`; `FireGun` `0x140032f4a` reads the
  mount's rounds per minute at `Stats+0x150`; `Part_Tick`
  `0x1400553b5..0x140055516` loads rounds from magazine and reload time. The
  stock Squall definition is `MDL_CANNON_305_2`, so gun eligibility is by
  calibre, not the OID.
- Map GUI: `Location_CreateMapGuiNode` `0x1400ea6e0` puts the `Location` in
  `MAP_LOCATION`'s `Gui::gui_l1`. The native fleet expansion routine
  `0x1400f9460` (called by `UpdateStrategicFleet` at `0x14011471e`) expands
  defenders with negative ship load time (`Creature+0xc80`); without it compact
  three-part campaign records can deploy as ships and disappear on native
  return.
- Raid staging: `SetLevelSeriaToLoad_` loads `Missile.seria`; the shelling-only
  branches at `0x1402d4ce9` and `0x1402d4f93` skip B[0] missile
  creation/count reset and restitution. `SCR_MISSILE_SpawnDefenders`
  `0x1402d45c0` checks only the first side-A fleet's altitude (`Mark+0x168`)
  for its airborne branch. CCU replaces the altitude-zero branch at
  `0x1402d4699` so a campaign garrison the native deployment predicate treats
  as airborne (including an alarmed garrison at altitude 0 with `m_unready`
  zero) takes the airborne branch; the ACES Shipworks override at
  `0x1402d46a1` remains downstream. Setup and teardown (`0x1402d4f20`)
  otherwise remain native.
- Airborne raid spawn/motion: the native gear-fold helper is
  `ShipLink_SnapAllBodies` `0x1401bccb0`.
  `AiShip_SteerController` `0x14006cb30` is detoured at entry and at its engine
  command build site `0x14006d7d9`; waypoint fields are
  `Creature+0xbf0/+0xbf4`, engine command angles `+0x64/+0x65` (swivel) and
  `+0x66/+0x67` (banks), with engine temperature/dose/lock
  `+0x2ec/+0x2f0/+0x810` cleared each tick. A native `Body_DieExplode`
  `0x140023ac0` confirms a hit.
- Real shells follow `FireShell` `0x1400300d0` case `0x19`: `New(0xa40)`
  (`0x140334094`), `Body_Constructor` `0x140015ed0`, `CreateShell` `0x14004edd0`,
  then `Body_InitializeCannonShell` `0x140052a80` with the 180 mm HE record from
  `FindAmmoIndex("ITEM_AMMO_180MM")` (`0x14021abb0`, ammo table `0x143a13be0`,
  stride `0x188`). An owner-less shell has `Node::owner.id == 0`, so
  `b2CFilter_ShouldCollide` `0x1402858c0` gives no own-ship immunity;
  `Body_Explode` `0x140029b60` applies the non-player `0.66` scale.
  Detonation is `Projectile_DetonateOnImpulse` `0x14001d1e0` →
  `Body_DieExplode` `0x140023ac0` → `Body_Explode` → `Body_AreaDamageFromBlast`
  `0x14002cdc0`. Box2D clamps a body to 2.0 m per 0.02 s step (`b2Island_Solve`
  `0x140323be0`), i.e. 2000 world units/s. `SomethingPreTask`'s out-of-bounds
  cleanup around `0x14028712f` is detoured to skip active shelling shells.
- Cosmetic FX: `FX_SpawnExplosionDebris` `0x1401c7270` uses the global FX list
  `0x1439e5fd8`/count `0x1439e5fe0` and stage-`0x29` flash body; its RGBA
  fields are `+0x1dc..+0x1e8`/`+0x1ec..+0x1f8`. Hull footprint comes from
  `Creature+0x1848` (width) and `Creature+0x184c` (height), written by
  `CalculateStats`.
- Airborne deployment predicate: `Battle_DeployFromReserve` `0x1402d24af` and
  `BattleSpawner_SpawnShips` `0x1402d1be1` treat a fleet as airborne when
  `Mark+0x168` (altitude) is non-zero or `Mark+0x188` (`m_unready`) is zero;
  `Mark+0x190` is `alert`. `Escadra+0x52c` is the serialized `canBeUnloaded`
  flag (`Escadra_RegisterProperties` `0x14010085b`); the resolved fleet pointer
  is `Creature+0xa70` (read by native extraction at `0x14020f3d3`).
  `UpdateStrategicFleet`'s unload helper is `0x1401126ec` (replacement at
  `0x140111f3e`).
- Map positions: `Escadra` and `Location` share the `Mark` position at
  `+0x150/+0x154`. `Escadra_ApplyMapModeFields` `0x1400f92b0` sets the current
  altitude `+0x168` to 9000; `+0x368` is the requested altitude, not current.
  `displayLables` `0x14010a980` centres the player radar/FCR and range circles
  on the logical fleet anchor (`fleet+0x150`) projected with `ZOOM_LEVEL`
  (`0x1403c11c4` scale flag, `0x1403c11cc` mode); `Player_GetAimPoint`
  `0x1400f4fd0` uses the lead `MapShipBody`, `MapShip_FollowRoute` `0x1401186a0`
  steers it, and `MapShipBody_GetAdjustedDepth` `0x1400f5200` is vtable
  `+0x1d0`.
- HGBB (`ITEM_HGBB`, calibre 250) is a custom Ammo Extended record, not a stock
  ammo; CCU buys/sells it through the profile item list and the supplies-room
  offer, and it never appears in tactical ammo selectors. The stock city stock
  is 12,500 shells at 10 gold each.

## Native map cockpit shake and map render seam

- Shake globals: `FAST_SHAKE_X/Y` `0x148075cf0/cf4`, `SLOW_SHAKE_X/Y`
  `0x148075cf8/cfc`, slow source `0x148075d00/d04`. Each `UpdateZoom`
  (`0x14026af80`) step does `FAST_SHAKE -= FAST_SHAKE * 1.2` (i.e. `-0.2`),
  decays the slow source by `0.95`, updates
  `SLOW_SHAKE = (SLOW_SHAKE + source) * 0.99`, clamps its length to 100.
- `Gui_ApplyMapModePanelShake` `0x1402641f0` builds
  `target = ZOOM_LEVEL * TARGET_SCREEN + 10 * FAST_SHAKE`, takes
  `delta = target - cached`, advances `cached += 0.1 * delta`, and moves the
  nine cockpit panels by `delta / sqrt(|delta|) * factor` (`0.5` for
  `MAPMODE_FLEET` and `MAPMODE_INSTRUMENTS`).
- Native writers of `FAST_SHAKE`: `UpdateStrategicFleet` `0x140111ff0` adds a
  random-direction rumble up to `clamp((1000 - altitude) / 1000) * 30` while a
  fleet is near the ground; `playGUISFX_` `0x140252660` (craft takeoff) adds a
  random-angle 200 impulse; `Fleet_LaunchQueuedMissile` `0x1400eced0` adds
  random-angle `rand(0..100)` or `rand(500..800)`; `Body_Explode` `0x140029b60`
  adds a distance/radius-scaled fast shake plus a radial slow source.
  `Nuke_Detonate` (kind 4) returns from `Body_Explode` before that block and
  writes no direct `FAST_SHAKE`.
- Map render seam: `Gfx_DrawWorldLine` `0x140248ba0`,
  `Gfx_DrawCircleClipped` `0x140244b00`,
  `Hud_DrawMissileRangeIndicator` `0x14027c170` (range circle call at
  `0x14027c69e`), `Gfx_WorldToScreenShaken` `0x140216bb0`. The map renderer's
  stage-`0x3d` flush (`0x14030d620` → `0x140083b50`) runs before the fisheye
  pass (`0x14030d68d`) and `ps_main` (`0x14030d9b0`); the pre-fisheye target is
  `0x14800ee78`. The post-`ps_main` overlay seam is `0x14030da75`.
  `Input_PushEvent` `0x140173910` can swallow the lanyard press/release; the
  `UpdateZoom` call-site trampoline at `0x14026c89f` runs
  `Gui_ApplyMapModePanelShake` and applies the CCU panel offset.
- Watch overlay: `Gui_RenderElementPass` enters its `MAPMODE_CLOCK_HR` body at
  `0x14014f476`; `Gui_DrawFlashOverlay` `0x1401680f0` draws the additive
  `radar_dot` alarm lamp (also used by the contact LED). Map-mode knob/wheel
  handler `GUI_WheelFunc` `0x140159440`; `Sound_UpdateMapInstruments` is called
  at `0x14013f64b`. `Escadra_UpdateRadarContacts` is at `0x1401ba7ab`.

## Combat level scaling (Combat.seria)

- `Combat.seria` binds `LVL_HIGH.x/y` and `LVL_LOW.x/y` to
  `0x1403c2bc0..0x1403c2bcc` (`lvlHighXHighY`, `g_levelHighY`,
  `lvlLowXLowY`, `g_levelLowY`) and copies them to `0x143a1c368..0x143a1c374`
  and `0x143a1c388..0x143a1c394`. `g_levelLandscapeSize` is `0x1403c2b6c`
  (10000 in Combat). Y points down; the default arena is 3000 × 4000 units.
- `generateCityLandscape` `0x1402eeb90` is called from `SCR_COMBAT` at
  `0x1402c3958`; CCU's 8-byte detour starts at `0x1402c3955`
  (`movzx ecx, dl` + the call). `UpdateZoom` clamps the camera target to the
  auxiliary Y range. `UpdateShipsAndMapFrame` `0x1402a9940` uses the cursor
  ship-target capture cone `300 / (distance + 20)`; the 300 is loaded from the
  shared float pool at `0x140352830` at `0x1402a9ec5`. CCU detours that loader
  to read a private scalar `300 * max(x_scale, 1.0)`.
- Metric: `Creature::m_bounding_radius` `+0x1850`, fallback half the hull
  bounding-box diagonal `+0x1848/+0x184c`. Combat pre-combat side vectors:
  `0x143a158e0` (player) and `0x143a159c0` (enemy). `g_levelLandscapeSize`
  must not shrink (fixed screen-space parallax tile spacing would expose seams).

## Tactical HUD and FCR guide

- CCU draws from the existing battle `combatEvents` call wrapper at
  `0x1403093fa` (the battle render seam), using the native HGE font renderer
  and `Gfx_DrawSolidRect`. Altitude is
  `Landscape_GroundHeightAt(x) - bounds_center_y` (`Landscape_GroundHeightAt`
  `0x1402ee0c0`); world Y points down and 1 unit ≈ 1 m.
- FCR guide: a live, enabled, powered part with `Stats+0x110`
  (`m_mdl_tracking`) positive enables the off-screen guide for hostile ships
  (`side+0xad4 < 0`). Reads ship name `Creature+0xa90`, current ship target
  `Creature+0xb00`, gun groups `+0x13c0` (main) and `+0x13a8` (secondary),
  anti-ship cooldown `+0xd60`, anti-air counter `+0xc98` and cooldown `+0xd64`.
  Gates: `IN_COMBAT` `0x147fc6fb7`, HUD enabled `0x143a11961`, right panel
  hidden `0x147fc6fca`, plus city/shop screens.
- The ported ally aim solver (`ccu/src/aim_math.rs`) uses `BulletImpact`
  `0x140052a80`, `FireShell` `0x1400300d0` and the same ballistics constants;
  it projects the barrel-ray endpoint so the marker stays aligned with the
  target at every zoom.

## Ship switching and Support Carrier (ally)

- `Profile_SetControlledShip` `0x1402a7e30` sets the old ship's `+0xbd4` AI flag,
  clears the new ship's flag, updates the profile link and refreshes battle
  backgrounds. Control slot 0 is the Link at `0x143a1c260`; `SetLink`
  `0x140194de0` writes it; the ORDER role `+0xd70` changes 1 → 0 and 0 → 1.
- Native AI list: `SomethingAITask` `0x140011180` walks the vector
  `0x143faa608..0x143faa610` (bounded `Link` entries, target at `+8`). The
  player ship is **not** registered there at battle spawn; the vanilla
  registration path is `Creature_RegisterInWorldLists` `0x14006bf60`, using
  `Link_ConstructFromBody` `0x140194bd0`, `Link_CopyConstructor` `0x140194b80`,
  `LinkVec_EmplaceReallocate` `0x140004b00`, `Link_UnlinkFromNode` `0x140194d20`.
- Input fields: `Input_KeyDown` `0x1401896a0`, `Input_KeyUp` `0x14018a530`;
  boost `+0xba8`, gun groups `+0xbbc/+0xbbd`, bomb release `+0xbbe`, flares
  `+0xbbf..+0xbc1`, bomb-held byte `+0xce8`. Combat input guards
  `0x147fc6fb7`, frame dt `0x1403c126c`, active dialogs `0x143a13e08`.
  `SetDefaultKeyBindings` `0x14018d3d0` has no 1/2/TAB combat binding;
  `Input_HandleKeyDown` `0x140187100` toggles `0x1439e92c8` for TAB with no
  other xref.
- Support Carrier: a carrier stays in reserve; its planes are created as
  standalone bodies and launched from the arena edge without a carrier in the
  level. The returned-plane list therefore needs mod bookkeeping (see
  [ownerless-plane-launch](../aircraft/ownerless-plane-launch.md) and
  [plane-permanent-loss](../aircraft/plane-permanent-loss.md)). The role icon is
  `sign_ammo_craft` from `Midground2`; Support Carrier planes never take the
  extra 37 mm gunpod and a plane lost in battle is removed from the carrier.

## Cannon launch-speed randomization (exact 1.163 sites)

`Body::BulletImpact__` `0x140052a80` initializes cannon shells from `FireShell`
`0x1400300d0`. The muzzle-speed roll is independent of angular spread:
`Random_Float(0.98, 1.2)` (constants `0x140354740` = 0.98f,
`0x140354758` = 1.2f; HGE vtable `+0x110`) multiplied by `Ammo::speed`
`+0x158`, `speedFactor` (1.0 for ordinary cannon cases) and projectile mass
`+0x1d8`; the launch speed applies to the muzzle-speed contribution, not to
final world speed including inherited source-body velocity (`+0x130/+0x134`).
The 0.98–1.2 roll covers the cannon dispatch calibres (5, 10, 15, 20, 25, 30,
40 and special 90); rockets and canister use other `FireShell` branches. Exact
instruction windows: `0x140052bc7..0x140052c59`; see
[`highfleet-allies/docs/shell-launch-speed.md`](../../../../highfleet-allies/docs/shell-launch-speed.md)
and [firing-and-shells](../combat/firing-and-shells.md).

## 37 mm C-RAM anti-shell defense (CCU)

- Mount detection uses live ship parts, not `Creature.gun_group_0/1` (which can
  be empty at the `Missile.seria` setup callback): working upward 37 mm mounts
  have `PartStats.caliber == 5` / stock OID `MDL_CANNON_30_6`, with a clear
  vertical corridor rejecting belly turrets under the hull.
- Interception is a deterministic second-stage roll after a ballistic hit:
  `P = 0.40 * (1 - exp(-N_eff / (3.0 + 0.5 * barrels)))`, capped at 40%;
  `N_eff = N_i + 0.4 * sum(other ships)` (0.50 / 50% in earlier builds).
  Visual interceptions are capped at 48; no live 37 mm projectiles are spawned.
- Native fire: assigned mounts turn with command 200 (`Part_HandleCommand`) and
  fire through `FireGuns` `0x1400559e0`; non-player AI guns can spawn latched in
  the 3 s fire / 1.5 s pause cycle (`+0x870` block timer, `+0x874/+0x875`
  latch); clearing those while keeping `+0x86c` rate timer lets `FireGun`
  limit cadence. Defenders need the 37 mm ammo slot set and loaded/reserve
  magazines initialized (`weapon_ammo_loaded`, `weapon_ammo_amount`).
