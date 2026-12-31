# Prediction P013: D10 sub-closure on Luo CRC Table 1 rows not yet used (rows carrying uncertainty marks), k = 6 vs 4, 8, 10

Status: REGISTERED 2026-12-30, before any such row was fetched. Result: pending.
Relation to P012: P012 (independent source) stays open and unscored. P013 is the weaker fallback chosen because no independent source could be reached (NIST WebBook diatomic pages give spectroscopic constants only; their D_e column is the centrifugal distortion constant, not a dissociation energy).

## Disclosure
- Same table, same compilers and same hand of mine as the rows used to design D10, so this is NOT an independent source; it is fresh rows only. A pass counts as "fresh rows, same table", never as a clean replication.
- I have seen the in-sample k scan (lesson A2: rho 0.678 at k = 6, 0.666 at k = 7, 0.597 at k = 8, 0.539 at k = 4 on 754 pairs). I have not seen any row that P013 will use, to my knowledge; any I recognise on fetching will be listed as seen.

## Rule (frozen)
D10 exactly as in `chem/bond.py` (sub-closure at width - 6 for width >= 18; closure zeroing at position == width; 6-slot outer sub-level). Comparison rules: D9 form (no sub-closure) and the same rule with k = 4, 8, 10.

## Rows (fixed now, by structure only)
- All Luo CRC Table 1 diatomic rows (Do298, kJ/mol) whose value carries an uncertainty mark or range ("±"), no noble-gas partner, where at least one partner sits at positions 30-35, 48-53 or 80-85.
- Excluded: any unordered element pair already in any `data/*.csv`. Value used = the central number, never an end of a range; rows given only as ranges without a central number are dropped by that structural rule. Rows are kept or dropped by these rules, never by value.
- Minimum size n >= 30, else "inconclusive".

## Test (fixed now)
Spearman rho (ties averaged) against the tabulated value. Pass needs all of: (1) rho(D10, k = 6) >= 0.60; (2) rho(D10) >= rho(D9) + 0.05; (3) rho at k = 6 greater than rho at each of k = 4, 8, 10. Fail otherwise (n >= 30). Reported only: k = 5, 7, 12; rows touching only 30, 48, 80; rows with an uncertainty above 15 percent of the value, versus below.

## Not allowed after seeing results
Changing k, the position sets, the statistic, the thresholds or the row rules. A change needs a new registration and does not rescue this one.
