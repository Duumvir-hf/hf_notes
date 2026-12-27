# Tracer size and flak threat thresholds are lazily cached from named ammo rows

Status: both versions read in the bytes on 2026-12-27 [code]; the 37 mm tracer symptom was
reported in play the same day with Ammo Extended [game]. Base `0x140000000`.
Related: [shell-sprite-brightness.md](shell-sprite-brightness.md),
[shell-detonation-paths.md](shell-detonation-paths.md),
[ammo-1151-vs-1163.md](ammo-1151-vs-1163.md).

## Answer in one paragraph

The engine does **not** store tracer sizes or the flak threat threshold as constants.
`Body_Draw` lazily reads `explosive_power` (`Ammo+0x160` on 1.163, `Ammo+0x140` on 1.151) from
five named vanilla ammo entries (`ITEM_AMMO_57MM`, `100MM`, `130MM`, `180MM`, `203MM`) and
writes them into five global floats; those globals are the **global tracer width thresholds**
for every shell. `Weapon_FlakInterceptScan` does the same for its threat threshold from
`ITEM_AMMO_100MM` (plus an init-guard read of `ITEM_AMMO_180MM` on 1.163). Because
`FindAmmoIndex` matches by `item_name`, replacing the ammo table (Ammo Extended) and editing
any of those `explosive_power` values silently changes the shared thresholds for all shells.
A threshold of `0.0` makes every shell pass that tier. The old "editing 203/230 mm changes every
tracer" bug and the 2026-12-27 "37 mm tracer is as big as 100 mm" bug are the same mechanism.

## Tracer size selection in `Body_Draw` [code]

### 1.163

- `Body_Draw` `0x14004bed0`.
- Lazy init at `0x14004bf51..0x14004c076`:
  - Checks global `[0x1403eefa0]` against `0.0`; if nonzero, skips the lookups
    (`0x14004bf51..0x14004bf7f`; `UCOMISS`/`JP`/`JNE`).
  - Otherwise calls `FindAmmoIndex` `0x140021abb0` on the five strings at
    `0x1403535a8`, `0x1403535b8`, `0x1403535c8`, `0x1403535d8`, `0x1403535e8`
    (`ITEM_AMMO_57MM`, `ITEM_AMMO_100MM`, `ITEM_AMMO_130MM`, `ITEM_AMMO_180MM`, `ITEM_AMMO_203MM`),
    reads `Ammo+0x160` (`explosive_power`) from `AMMO_LIST_BEGIN` (`0x143a13be0`, stride `0x188`),
    and stores it into:

| Global | Ammo | Vanilla value |
|---|---|---:|
| `0x1403eefa0` | `ITEM_AMMO_57MM` | `2.0` |
| `0x1403eefa4` | `ITEM_AMMO_100MM` | `14.0` |
| `0x1403eefa8` | `ITEM_AMMO_130MM` | `20.0` |
| `0x1403eefac` | `ITEM_AMMO_180MM` | `82.0` |
| `0x1403eefb0` | `ITEM_AMMO_203MM` | `118.0` |

  - `FindAmmoIndex` returns `0` (row 0 `ITEM_UNDEF`, `explosive_power == 0.0`) for a missing
    name, not `-1`. The init code does not reject 0, so a missing/renamed entry caches `0.0`.
- Per-shell selection at `0x14004c1c1..0x14004c262`:
  - `xmm2 = Body+0x2e0` (armour piercing / `penetrative_power`), `xmm1 = xmm2 + Body+0x2dc`
    (`explosive_power`). So the class is chosen from **per-shell `E + AP`**, compared against
    the five cached vanilla-row values.
  - Branch order and values:

| Test (first match wins) | Width written to `xmm8` | Length multiplier on `xmm6` |
|---|---:|---:|
| `E+AP >= xmm14` (`[0x1403eefb0]`, 203 mm cache, 118) | `xmm11` = `1.0` (`0x1403524d8`) | `0.125` (`0x140354694`) |
| `>= [0x1403eefac]` (180 mm, 82) | `0.7` (`0x140354700`) | `0.125` |
| `>= [0x1403eefa8]` (130 mm, 20) | `0.4` (`0x1403546cc`) | `0.125` |
| `>= [0x1403eefa4]` (100 mm, 14) | `0.2` (`0x140352798`) | `0.25` (`0x14035279c`) |
| `>= [0x1403eefa0]` (57 mm, 2; in `xmm8` before the branch) | `0.1` (`0x14035278c`) | `0.25` |
| otherwise (37 mm, 0.3) | `0.05` (`0x14035467c`) | `0.25` |

  - The `0.25` length multiply happens before the 100 mm compare (`0x14004c233`), so the
    100/57/37 branches share the same length factor and differ only in width.
  - After the size class, if `armor_piercing != 0`, the code adds it to the tracer length
    (`0x14004c28a..0x14004c291`).
- Note the exact branch ordering is why a zeroed threshold hijacks everything below it:
  with `[0x1403eefa4] == 0.0`, a 37 mm shell (`E+AP = 0.3`) fails 203/180/130, then
  `0.3 >= 0.0` passes the 100 mm test and gets width `0.2`, the 100 mm tracer width.

### 1.151

Same code, shifted addresses and field offsets:

- `Body_Draw` `0x140049b10`.
- Lazy init `0x140049b91..0x140049cb6`; trigger global `[0x1403ac5b0] == 0.0`.
- Strings at `0x140327490`, `0x1403274a0`, `0x1403274b0`, `0x1403274c0`, `0x1403274d0`;
  `FindAmmoIndex` `0x1401fd860`; `AMMO_LIST_BEGIN` `0x1439426e0`, stride `0x168`;
  `explosive_power` at `Ammo+0x140` (1.151 `Ammo` layout).
- Globals: `0x1403ac5b0` (57 = `2.0`), `0x1403ac5b4` (100 = `14.0`), `0x1403ac5b8`
  (130 = `20.0`), `0x1403ac5bc` (180 = `82.0`), `0x1403ac5c0` (203 = `118.0`).
- Selection block `0x140049e15..0x140049ea2`: `xmm1 = Body+0x2d0 + Body+0x2cc`
  (penetration + explosive), same six-tier order. Same width and length constants
  (`0.125` at `0x140328514`, `0.25` at `0x14032668c`, widths at `0x140328580`,
  `0x14032854c`, `0x140326688`, `0x14032667c`, `0x1403284fc`).

## Flak threat threshold uses the same pattern [code]

`Weapon_FlakInterceptScan` `1.163 0x14002f480` / `1.151 0x14002fca0` (KAZ close-in burst):

- 1.163 lazy init `0x14002f5c9..0x14002f63f`:
  - `[0x1403ef040] == 0.0` triggers lookup of `ITEM_AMMO_100MM` -> `Ammo+0x160`
    -> `0x1403ef040` (vanilla `14.0`).
  - `[0x1403ef044] == 0.0` triggers lookup of `ITEM_AMMO_180MM` -> `0x1403ef044`
    (vanilla `82.0`; only used as the lazy-init guard, no other read found).
  - Scan 1 uses `[0x1403ef040]` at `0x14002f6d3`: threat requires
    `Ammo+0x2e0 + Body+0x2dc` (body penetration + explosive) `>= cached 100 mm value`.
    With `ITEM_AMMO_100MM` `explosive_power: 0.0`, every shell (even 37 mm) passes the
    threat gate.
- 1.151 lazy init `0x14002fde6..0x14002fe1f`: `[0x1403ac650] == 0.0` triggers
  `FindAmmoIndex("ITEM_AMMO_100MM")` -> `Ammo+0x140` -> `0x1403ac650` (vanilla `14.0`).
  Used in scan 1 at `0x14002feb3` with `Body+0x2d0 + Body+0x2cc`.
- This is the real explanation of the old shorthand in
  [shell-detonation-paths.md](shell-detonation-paths.md) s2 that says the KAZ compares
  against `Stats(AMMO_100MM)+0x160`: it means the cached `explosive_power` of the
  `ITEM_AMMO_100MM` row (14.0 in vanilla), not a Stats field.

## Why the bugs happened [code + game]

- **2026-12-27 37 mm tracers became as wide as 100 mm tracers** in Ammo Extended after
  `ITEM_AMMO_100MM.explosive_power` was set to `0.0` for impact-shell testing:
  the 100 mm cache became `0.0`; a 37 mm shell (`E+AP = 0.3`) passed
  `0.3 >= 0.0` at the 100 mm branch and took width `0.2`. The 100 mm shell itself
  (`E+AP = 0.0`) also passed `0.0 >= 0.0`, so both drew at width `0.2` ("37 mm as big as 100 mm").
- **Old 203/230 mm entry bug**: the same cache. Any edit that leaves one of those five
  `explosive_power` values at `0.0`, or changes/removes one of those `item_name`s so
  `FindAmmoIndex` returns row 0 (`ITEM_UNDEF`, explosive `0.0`), makes that tier's
  threshold zero and every shell falls into it. A zero 180 mm threshold gives every
  tracer the 180 mm width `0.7`; a zero 203 mm threshold gives every tracer width `1.0`
  (both use length factor `0.125`). Nonzero edits also shift the global boundaries:
  changing any of the five cached values changes which shells get which tracer width,
  for friend and foe alike.
- Only the five named rows feed these caches. Editing 37 mm, 305 mm, custom rows, or
  `penetrative_power` does not change the cached thresholds (the shell's own `E+AP`
  still decides which tier it falls in). A shell with `explosive_power == 0` and
  `penetrative_power == 0` still naturally lands in the 37 mm width tier unless a
  mod overrides the per-shell class.

## Fix / workaround

- Without a mod: keep `explosive_power > 0` on `ITEM_AMMO_57MM`, `100MM`, `130MM`,
  `180MM` and `203MM` (use one of the other rows for zero-explosive tests).
- In a mod that replaces the ammo table: write the vanilla values into the cache globals
  before the first draw/flak scan. The lazy init is skipped when the first cache
  (`0x1403eefa0` on 1.163 / `0x1403ac5b0` on 1.151; same for the flak trigger globals
  `0x1403ef040` / `0x1403ac650`) is nonzero.
  Ammo Extended does this in `ammo_extended/src/engine_caches.rs`:
  - 1.163: `0x1403eefa0..0x1403eefb0` = `2.0, 14.0, 20.0, 82.0, 118.0`;
    `0x1403ef040 = 14.0`, `0x1403ef044 = 82.0`.
  - 1.151: `0x1403ac5b0..0x1403ac5c0` = `2.0, 14.0, 20.0, 82.0, 118.0`;
    `0x1403ac650 = 14.0`.

## Other name lookups in the engine (for completeness)

- `0x14007b47c` etc. (1.163 AI weapon controller `0x14007a8d0`) and the corresponding 1.151 controller only call `FindAmmoIndex` for the `ITEM_AMMO_100MM`/130MM/180MM/203MM variants and store the resulting ammo index in gun `+0x850`; they do not read `explosive_power` for thresholds.
- The many other xrefs to the five item-name strings in `DefineAmmos`
  (`0x140256f10` 1.163 / `0x1402356d0` 1.151) are table construction only, before
  Ammo Extended replaces the table.
