# Prediction P003: rule D6 for pairs that do not include hydrogen

Status: **FAILED** (tested 2026-12-30: Spearman rho = 0.123, n = 138 non-hydrogen diatomics from NSRDS-NBS 31; needed 0.5). Parse: 138 kept; dropped 18 hydrogen, 4 polyatomic, 4 bounds, 8 without a plain value. Baselines reported: fill product alone -0.315; level product alone 0.478.
Rule D6: strength ordering of A-B follows (fill_A x fill_B) / (level_A x level_B), with fill and level taken from each partner's ladder position (see `chem/bond.py`, `strength_d6`). It reduces to D5's ordering for hydrogen. No fitted parameters.

## Disclosure
D6 is a guess built from the hydrogen results (D5). The only values seen so far are hydrides. No non-hydrogen dissociation energy has been looked at when this file was written.

## Data and selection (fixed now)
- Source: the attached NSRDS-NBS 31 table (Darwent 1970), column D0 at 0 K, kJ/mol.
- Rows: every diatomic A-B where both atoms are not hydrogen, both are neutral atoms with ladder position at most 118, and the table gives a plain value (bounds with < or >, blank entries and polyatomic reactions are dropped).
- Ties in the prediction stay ties. Duplicate entries for one molecule: keep the first.
- Parsing is by code; the number of rows kept and dropped is reported.

## Test (fixed now)
- Pass: Spearman rho >= 0.5 between D6 and the table value, with at least 20 rows.
- Fail: below 0.5, or fewer than 20 rows (reported as a coverage gap, not a pass).
- Also reported, not part of the pass rule: rho for the baseline (fill_A x fill_B alone) and for the level product alone, to see which part of D6 matters.
