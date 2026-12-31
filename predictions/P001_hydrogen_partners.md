# Prediction P001: ranking of partners for hydrogen (mass 1), masses 1 to 18, age 0

Status: **FAILED** (tested 2026-12-30 against 14 measured H-X dissociation energies, ladder positions 1 to 17: Spearman rho = -0.073, n = 14, needed 0.7). Closed-level pairs (positions 2, 10, 18) have no measured value and were not tested.
Rules used: A2 (fuel left = 1 - age/32) times D3 (empty side meets full side), closed levels pair at 0. Code at commit `9867d0e` (`chem/bond.py`, `pairing_aged_a2`).

## Predicted ranking (strongest pairing first)
| rank | pair | pairing |
|---|---|---|
| 1 | H with mass 3 | 0.4375 |
| 2 | H with mass 9 | 0.4375 |
| 3 | H with mass 11 | 0.4375 |
| 4 | H with mass 17 | 0.4375 |
| 5 | H with mass 4 | 0.3750 |
| 6 | H with mass 8 | 0.3750 |
| 7 | H with mass 12 | 0.3750 |
| 8 | H with mass 16 | 0.3750 |
| 9 | H with mass 5 | 0.3125 |
| 10 | H with mass 7 | 0.3125 |
| 11 | H with mass 13 | 0.3125 |
| 12 | H with mass 15 | 0.3125 |
| 13 | H with mass 1 | 0.2500 |
| 14 | H with mass 6 | 0.2500 |
| 15 | H with mass 14 | 0.2500 |
| 16 | H with mass 2 | 0.0000 |
| 17 | H with mass 10 | 0.0000 |
| 18 | H with mass 18 | 0.0000 |

## Test (fixed now)
- Observable: an ordering of bond strength for the same H-with-mass pairs, taken from the author's own measurements or from sources the author names. Needs at least 10 of the 18 pairs.
- Pass: Spearman rank correlation of at least 0.7 between predicted pairing and measured strength.
- Fail: below 0.7. A fail is logged in `LESSONS.md` with the rule(s) to backtrack.
- Ties in the prediction are ties; they are not broken afterwards.
- The pairs the rules score 0 (closed levels) are included as predicted-weakest.
- Not predicted: anything involving mass above 18, ages above 0, or absolute strength values.
