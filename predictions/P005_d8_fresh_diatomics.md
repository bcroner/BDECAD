# Prediction P005: rule D8 on fresh non-hydrogen diatomics (second source, third sample)

Status: **PASSED** (tested 2026-12-30 on n = 135 fresh rows: Spearman rho(D8) = 0.634, needed 0.5; D7 on the same rows 0.454, so D8 beat D7 by 0.180, needed 0.05). Same rows: level product alone 0.347, complement alone 0.325, fill sum alone 0.378. Data and test flag: `data/luo_crc_diatomics_pos35.csv` (column in_P005_test).
Rule D8 (`chem/bond.py`, `strength_d8`): comp x (f_A + f_B) / sqrt(level_A x level_B), with comp = 1 - |f_A + f_B - 1|. No fitted parameters.
Baseline: D7 (P004), reported on the same rows.

## Where D8 came from (disclosure)
- Screened in-sample on the 138 NBS rows and on the 45 P004 molecules, after seeing the 45 values and their D7 residuals. On those: D8 0.521 (NBS) and 0.412 (the 45); D7 0.525 and 0.332.
- The residual pattern behind it: D7 over-predicts low-fill-sum pairs (LiO, MgO, BeO, NaF, MgS, BeS) and under-predicts higher-fill pairs (GeO, SiSe, SbF). Residual vs fill sum: rho 0.388 (NBS), 0.465 (the 45).
- The rule form is a small tweak chosen from 7 forms; the gain on seen data is small. A pass here would be modest evidence.

## Fresh set (selection rule fixed now, by structure only)
Rows of Table 1 of Luo's CRC diatomic table (D298, kJ/mol; read through a web fetch of the Imperial College copy) where: both partners have ladder position <= 35 (H through Br); no hydrogen; no noble-gas partner; a plain value (an inequality or approximation sign drops the row; a plus-or-minus is fine); and the pair is neither in the 138 NBS rows nor in the 45 P004 molecules.
Disclosure: the whole table was printed to me in the tool result before this was written. No rule was compared with any value. The fetch is a model-assisted copy, so values are checked against the archived Luo-derived CSV and NBS wherever a pair overlaps; any mismatch is reported.

## Test (fixed now)
- Pass: Spearman rho(D8, D298) >= 0.5 AND rho(D8) exceeds rho(D7) by at least 0.05 on the fresh rows.
- Otherwise fail. Ties stay ties. n is whatever the rule gives; if n < 20 the test is void and said so.

## Checks done and caveats
- Transcription check: the 70 typed pairs that also appear in the archived Luo-derived CSV matched it exactly (max difference 0.0).
- 239 rows typed, 104 removed as already used (NBS or the 45), 135 tested; no noble-gas rows were typed.
- Largest misses (rank gap): D8 under-predicts AsCl, CSc, CTi, NSc, AsF (C or N with early d-block atoms, and As with Cl or F); it over-predicts GaLi, AlAs, CuSi, NaO, ZnZn, SiSi.
- A pass of a rule chosen from seen data on one small tweak is modest evidence. The correlation is moderate, not tight; source noise and bond multiplicity are not modelled.
