# Ghidra change history and audits

[Home](../../README.md) · [Reference data](../data/README.md) · [Post-sweep plan](../plans/2026-10-29-post-sweep-plan.md)

Dated evidence of analysis work, not current program status. Start with the change log for a date; per-agent sweep reports retain their original caveats and are not independently verified merely by being filed here. Current state and pending check-ins belong in [STATUS.md](../../STATUS.md).

Raw TSV/JSON datasets are preserved byte-for-byte. Paths quoted inside historical table cells may use the older tree; for example, `docs/findings/source-file-names.md` is now [engine/source-file-names.md](../findings/engine/source-file-names.md). Markdown navigation links use the current tree.

| Date | Entry point | Supporting evidence |
|---|---|---|
| 2026-12-17 | [Change log](2026-12-17/ghidra-changes-2026-12-17.md) | GIGAGHIDRAFIX: 188 mod-used functions + globals audited/verified/applied in 5 stages; new types (`ThreatCandidate`, `CVec<ThreatCandidate>`, `SentinelList<int>`, `BlastPart`, `StrategicBlastContext`, `HudRenderItem`, `b2Profile`), struct/prototype/plate/global fixes, and `Scene_UpdateLevelScript` body repair (29,456 → 109,658 contiguous bytes, `missingCaller=0`) |
| 2026-12-16 | [Change log](2026-12-16/ghidra-changes-2026-12-16.md) | `Creature` hull-size fields renamed: `+0x1840 m_bounds_center`, `+0x1848 m_bounds_size` (was `m_tele_b`), `+0x1850 m_bounding_radius` (was `m_tele_r`); plate notes preserve the old names |
| 2026-12-15 | [Change log](2026-12-15/ghidra-changes-2026-12-15.md) | Strategic-map marker projection notes plus renames/plates: `Escadra_BuildMapShips`, `Escadra_ClearMapShips`, `MapShip_FollowRoute`, `MapShipBody_GetAdjustedDepth`, `D3DEngine_FlushAndRestoreDefaultShader`; `MapShipBody.marker_screen_pos` field |
| 2026-12-13 | [Change log](2026-12-13/ghidra-changes-2026-12-13.md) | Read-only pass, nothing written to the program: current strategic-map GUI names (`GUI_HandleWheel`, `GUI_WheelFunc`, `GUI_initializeFleetMapGui`, `Map_RenderSky`, `Screen_UpdateLevelSeria`, ...), the force-decompiled wheel dispatcher, and three stale plates left to fix. [Seria decompile](2026-12-13/seria/README.md) |
| 2026-12-07 | [Change log](2026-12-07/ghidra-changes-2026-12-07.md) | Read-only pass, nothing written to the program: strategic-map panel shake (`Gui_ApplyMapModePanelShake`), the `radio_switch_01_sh` + `radio_switch_01` stack, and the `Mapmode2` lightness question |
| 2026-12-03 | [Change log](2026-12-03/ghidra-changes-2026-12-03.md) | Supplies-room depth: `Sprite_InitDefaultFields` and `Gui_BuildAmmoPurchasePanel` renames, depth plates and pick/sprite comments |
| 2026-11-27 | [Change log](2026-11-27/ghidra-changes-2026-11-27.md) | Full unnamed-function sweep (10 agents, 2 text waves) + 197 vtables from RTTI + 139 `.data` globals + 504 plates; 4,671 → 5,412 named, `FUN_*` 55 → 10, `rep_*` 706 → 10 |
| 2026-11-05 | [Change log](2026-11-05/ghidra-changes-2026-11-05.md) | Friendly-fire phasing: `Node_UpdateDesowning` rename, collision/blast/KAZ/side-test comments |
| 2026-10-30 | [Change log](2026-10-30/ghidra-changes-2026-10-30.md) | [Classification report](2026-10-30/unnamed-classification-2026-10-30.md), [table](2026-10-30/unnamed-classification-2026-10-30.tsv), [sweep reports](2026-10-30/README.md) |
| 2026-10-29 | [Change log](2026-10-29/ghidra-changes-2026-10-29.md) | [Sweep and audit index](2026-10-29/README.md), including raw inputs and archived snapshots |
| 2026-10-28 | [Change log](2026-10-28/ghidra-changes-2026-10-28.md) | Ammo funding/refund and plane combat paths |
| 2026-10-27 | [Change log](2026-10-27/ghidra-changes-2026-10-27.md) | Hot-reload study naming |
| 2026-10-26 | [Change log](2026-10-26/ghidra-changes-2026-10-26.md) | Panels, bomblets, crashes, end game, clicks and targeting |
| 2026-10-21 | [Change log](2026-10-21/ghidra-changes-2026-10-21.md) | Box2D and Creature naming |
| 2026-10-20 | [Miner worklist](2026-10-20/ghidra-miner-worklist-2026-10-20.md) | Archived worklist with 2026-10-21 annotations |
