# Prediction P012: replication of D10 (inner sub-closure at width - 6) on rows not used to design it

Status: **INCONCLUSIVE** (run 2026-12-30). Registered before any fresh row was fetched. Source used: Huber and Herzberg 1979, read from the scan you attached. All 53 non-hydrogen pairs touching positions 30-35, 48-53 or 80-85 that the book gives were already in the earlier rows, so fresh n = 0 (needed >= 30): neither a pass nor a fail.

## What I had seen before registering (disclosure)
- All rows already in `data/` (NBS 31 hydrides, Luo CRC Table 1 non-hydrogen rows, P006/P007/P008 rows, the 51 Luo noble-gas rows) and the in-sample scan of k (the outer block width) on 754 non-hydrogen pairs: rho 0.678 at k = 6, 0.666 at k = 7, 0.597 at k = 8, 0.539 at k = 4, 0.614 with no sub-closure; applying the rule to width-8 levels gave 0.611 (see `AUDIT_2026-12-30.md` and lesson A2).
- I have seen no row of the source I will use for this test.

## Rule (frozen; `chem/bond.py`, `strength_d10`, `strength_d10_hydrogen`; no change allowed)
Sub-closure at position == width - 6 for levels with width >= 18 (positions 30, 48, 80, 112); 6-slot outer sub-level above it; closure zeroing at position == width. k = 6.

## Rows (fixed now, by structure only)
- Source: a measured diatomic dissociation-energy table that is NOT Luo CRC Table 1 and NOT NBS 31 (chosen and named in the data commit, before any value is computed on). Value = D0 or D298, one kind per row, kJ/mol, stated per row.
- Pairs: plain-valued ground-state diatomics, no closed-level (noble-gas) partner, where at least one partner sits at ladder positions 30-35, 48-53 or 80-85. Hydrides in the same positions are analysed separately (rule D10_H).
- Excluded: any pair whose unordered element pair already appears in any `data/*.csv` (dedupe by pair key). Rows are kept or dropped by these structural rules only, never by value.
- Minimum size: n >= 30 non-hydrogen pairs. With fewer, the result is "inconclusive", not a pass or a fail.

## Test (fixed now)
Statistic: Spearman rho (ties averaged) against the measured value.
- **Pass** needs all of: (1) rho(D10, k=6) >= 0.60; (2) rho(D10) >= rho(D9) + 0.05, D9 = same rule without sub-closure; (3) rho at k = 6 is greater than rho at each of k = 4, 8, 10 (tests whether 6 is special on fresh rows).
- **Fail**: any of the three misses (with n >= 30).
- Reported but not part of pass/fail: k = 5, 7, 12; hydride subset (D10_H vs D5, n reported); rows touching only positions 30, 48, 80.

## Not allowed after seeing results
Changing k, the position sets, the statistic or the thresholds. A change needs a new registration (P013) and does not rescue this one.

## Result (2026-12-30)
- Deviation disclosed: I removed duplicates against the cloud-side pooled rows (NBS 31 and Luo) as well as `data/*.csv`; this is stricter than registered and can only shrink n. Rows are the 180 ground-state D0 lines the scan's text layer let me detect; I read each molecule and value by eye from page crops; partially visible rows (e.g. LaSe, TlBi, NiI) were not used. Hydrides and ions excluded.
- Exploratory only, NOT the P012 test (the pairs are not fresh; the measurements are a different compilation): on the same 53 pairs with Huber-Herzberg D0 values, rho by outer-block width k: none 0.468, k4 0.078, k5 0.225, **k6 0.712**, k7 0.527, k8 0.486, k10 0.517, k12 0.418. With the earlier-table values for the same pairs: none 0.557, k4 0.120, k5 0.257, k6 0.621, k7 0.568, k8 0.566, k10 0.614, k12 0.514.
- Source agreement on the 53 pairs: rank correlation 0.931 between Huber-Herzberg and the earlier table, median ratio 0.993. Two large disagreements: Br2 (Huber-Herzberg 190.1 kJ/mol vs 45.4 in my pooled rows) and ZnS (200.7 vs 406.0). Both look like errors in my earlier rows, not in the book; to be checked.
- Data: `data/hh_p012_rows.csv`. Data: values read by eye from a scan, not checked against a second reader.
