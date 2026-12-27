# Combat and weapons

[All findings](../README.md) · [Physics](../physics/README.md) · [Combat telemetry](../simulator/README.md)

Start with the [weapons index](weapons-index.md): it links routines, corrections and open questions.

CCU strategic shelling, native map shake, Combat level scaling and tactical HUD addresses: [CCU shelling and HUD](../strategy/ccu-strategic-shelling.md).

## Guns and ammunition

- [Firing and shells](firing-and-shells.md)
- [Gun aim, reload and fire](guns-aim-reload-fire.md)
- [Ammo: 1.151 versus 1.163](ammo-1151-vs-1163.md)
- [Gun-ammo funding and refund](gun-ammo-funding-and-refund.md)
- [Elevation rules: 1.151 versus 1.163](elevation-rules-1151-vs-1163.md)

## Projectiles and damage

- [Shell detonation paths](shell-detonation-paths.md)
- [Shell and sprite brightness/opacity](shell-sprite-brightness.md) — 180 mm light power, FX particle RGBA, and why `Body.opacity` is not the flash control
- [Tracer size and flak threat thresholds are lazily cached from named ammo rows](tracer-size-and-flak-threshold-caches.md) — editing `explosive_power` of `ITEM_AMMO_57/100/130/180/203MM` changes global tracer widths and the KAZ threat gate; explains the 37 mm and old 203 mm tracer-size bugs
- [Blast and penetration](blast-and-penetration.md)
- [Explosion damage: 1.151 versus 1.163](explosion-damage-1151-vs-1163.md)
- [Contact damage and fire](contact-damage-and-fire.md)
- [Combat missile launch](combat-missile-launch.md)
- [Flares and missiles](flares-and-missiles.md)
- [Zenith steering](zenith-steering.md)
- [Cluster bomblet lifetime](cluster-bomblet-ttl.md)
- [Cluster minelets: logic 190](cluster-minelets-logic-190.md)
- [Logic 120: delayed airbrake warhead](logic-120-delayed-airbrake-warhead.md)
- [Rocket ammo fields ignored by FireShell](rocket-ammo-fields.md) — cases 51/52/54/55 never copy `penetrative_power`/`incendiary_power`; AP stays 0, incendiary stays 100

## Battle results

- [Battle honor and XP](honor-and-xp.md) — `Creature+0x1a24`, the award site and the return-to-map conversion to `m_xp`

## Friendly-fire rules

- [Friendly-fire phasing: shells through allies, shells through enemies](friendly-fire-phasing.md) — assessment and patch plan: `ShouldCollide`, blast, proximity fuzes, KAZ/AI gate

Strategic missiles: [tactical target assignment](../strategy/strategic-missile-target-assignment.md).
