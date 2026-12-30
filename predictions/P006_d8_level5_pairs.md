# Prediction P006: rule D8 on pairs that reach into the 18-wide fifth level (ladder positions 37 to 54)

Status: **PENDING** (frozen before the rows are typed or any statistic is computed).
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
