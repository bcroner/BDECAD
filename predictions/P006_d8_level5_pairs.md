# Prediction P006: rule D8 on pairs that reach into the 18-wide fifth level (ladder positions 37 to 54)

Status: **FAILED** (tested 2026-12-30, n = 157: Spearman rho(D8) = 0.339, needed 0.5; D7 on the same rows 0.469, so D8 was 0.130 BELOW D7). Same rows: level product alone 0.428, fill sum alone -0.178. Split (not part of pass/fail): heavier partner at positions 37-46, n 73: D8 0.583, D7 0.658; heavier partner at 47-54, n 84: D8 0.124, D7 0.028. Rows and values: `data/p006_rows.csv`. Checks: 9 typed pairs overlap the archive CSV (max difference 0.0); 34 overlap the NBS 0 K table (median difference 1.8 kJ/mol, as expected for 298 K vs 0 K). 196 rows typed, 39 removed as already used.
Rule: D8 exactly as in P005 and `chem/bond.py` (`strength_d8`). No refit. Baseline D7.

## Why
P005 passed only for partners at positions <= 35. This asks whether D8 carries to the next level up. It is the same rule on new rows, not a new rule.

## Disclosure
The Luo CRC table (Table 1, D298, via the web fetch of the Imperial College copy) was printed in full to me before this was written, as it was for P005. No rule was compared with any of these values. Values are typed by me from that print and checked against the archive CSV and the NBS parse wherever a pair overlaps.

## Row selection (fixed now, by structure only)
Rows of Table 1 with: both partners at ladder positions <= 54 (hydrogen through xenon's position), at least one partner at positions 37 to 54, no hydrogen, no noble-gas partner (closed levels are handled separately), a plain value (a range or an inequality or approximation sign drops the row; plus-or-minus is fine), and the pair not used by P004 or P005 or in the NBS 138 rows.

## Test (fixed now)
- Pass: Spearman rho(D8, D298) >= 0.5 and rho(D8) at least 0.05 above rho(D7), on all selected rows.
- Else fail. Ties stay ties. If n < 20 the test is void and said so.
- Also reported, not part of pass/fail: rows split by whether the heavier partner is at 37 to 46 (early fifth level) or 47 to 54.
