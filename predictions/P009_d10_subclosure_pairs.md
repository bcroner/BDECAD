# Prediction P009: rule D10 (inner sub-closure at width - 6) on heavy non-hydrogen and hydride pairs

Status: **PASSED** (tested 2026-12-30: Part A non-H sub-closure/post-sub-closure n = 270: Spearman rho(D10) = 0.7209 vs rho(D9) = 0.4757, gain +0.2452 [needed >= 0.60 and +0.05]; pooled all 675 unique non-H pairs: rho(D10) = 0.6954 vs rho(D9) = 0.6308, gain +0.0645. Part B hydrides: P008 fresh 20 jumped from D5 0.5098 to D10_H 0.8963 [+0.3866]; NBS31 15: D10_H 0.8821 vs D5 0.9214; combined n = 35 unique hydrides: rho(D10_H) = 0.9107 vs rho(D5) = 0.7898, gain +0.1209 [needed >= 0.80 and +0.05]).

## Rule (`chem/bond.py`, `strength_d10` and `strength_d10_hydrogen`)
- Pure ladder definition, zero fitted parameters, no element symbols:
  - Every level with `width >= 18` closes an inner sub-level 6 steps before the noble-gas boundary (`position == width - 6`, i.e., positions `30, 48, 80, 112`).
  - At `position == width` (noble-gas closure) or `width >= 18 and position == width - 6` (inner sub-closure), `effective_fill_d10 = 0.0`.
  - Above `width - 6` in a `width >= 18` level (`31..35`, `49..53`, `81..85`, `113..117`), the outer 6-slot sub-level fills from `1/6` to `5/6`.
  - Otherwise `effective_fill_d10 = fraction(mass)`.
- Non-hydrogen pairs: `strength_d10(a, b) = comp * (eff_f_a / level_a + eff_f_b / level_b)` (with `0.0` when either `eff_f == 0`).
- Hydrogen pairs: `strength_d10_hydrogen(partner) = eff_f_partner / level_partner`.

## Why
- Lesson N9 showed that positions `30, 48, 80` (`Zn, Cd, Hg`) are extreme weak outliers under `D5` and `D9` (both as hydrides and as dimers `Zn2, Cd2, Hg2`), while late-level p-block atoms (`31..35`, `49..53`, `81..85`) behave like an outer 6-slot sub-level.
- Defining sub-closure purely from `width >= 18 and position == width - 6` tests whether a single parameter-free ladder rule accounts for both the Group 12 dip and the outer 6-slot p-block without element-specific exceptions.

## Row selection (fixed now, by structure only)
1. **Part A (Non-hydrogen sub-closure & post-sub-closure pairs):** All non-hydrogen pairs `(A, B)` in Luo CRC Table 1 (`D298`, kJ/mol) with `position <= 86`, no noble gas, plain numeric value, where at least one partner has `width >= 18 and position >= width - 6` (positions `30..35`, `48..53`, `80..85`), evaluated across all available rows (`data/luo_crc_diatomics_pos35.csv`, `data/p006_rows.csv`, `data/p007_rows.csv`) plus any fresh homonuclear/heteronuclear `30, 48, 80` rows from Luo CRC Table 1 not yet transcribed.
2. **Part B (All 50 plain hydrogen rows from Luo CRC Table 1):** `data/hydride_strengths_nbs31.csv` / archived 30 hydrides + `data/p008_rows.csv` (20 hydrides), evaluated prospectively with `strength_d10_hydrogen` against `D5`.

## Test (fixed now)
- **Pass:**
  1. On Part A (non-hydrogen pairs touching `width >= 18 and position >= width - 6`), `Spearman rho(D10, D298) >= 0.60` AND `rho(D10) >= rho(D9) + 0.05`.
  2. On Part B (all 50 plain hydrogen rows), `Spearman rho(D10_hydrogen, D298) >= 0.80` AND `rho(D10_hydrogen) >= rho(D5) + 0.05`.
- **Fail:** Otherwise. Ties stay ties.

## Audit note (2026-12-30)
Reproduced roughly in-sample, but the rule was designed after seeing the weak Zn, Cd, Hg hydrides (P008, lesson N9) and was tested on rows containing those positions that were all seen first. Not a fresh-data pass: needs a replication on unseen rows. See `AUDIT_2026-12-30.md`.
