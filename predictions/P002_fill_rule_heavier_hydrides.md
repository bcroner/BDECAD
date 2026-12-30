# Prediction P002: hydrogen bond strength follows the partner's level fill (rule D4)

Status: **PENDING** (frozen before the test is run).
Rule D4: strength ordering of H-X follows f(X), the share of its ladder level that X fills (position in level / level width). No other term.
Derived from: the seen failure of P001 on ladder positions 1 to 17. Not derived from the data below.

## Disclosure
The D298 values for the five held-out molecules were listed on screen (from the archived CSV) before this was written, though the rule was derived from positions 1 to 17 only. The rest of the archived hydrides have no D298 value in that file.

## Held-out set (ladder positions above 18)
| molecule | partner position | fill f |
|---|---|---|
| CrH | 24 | 0.2778 |
| GaH | 31 | 0.6667 |
| GeH | 32 | 0.7222 |
| HBr | 35 | 0.9444 |
| HI | 53 | 0.9444 |

Predicted order, weakest to strongest: CrH, GaH, GeH, then HBr and HI tied.

## Test (fixed now)
- Observable: D298 (kJ/mol) from the archived `diatomics_dipole_dissociation.csv`.
- Pass: Spearman rho >= 0.9 (n = 5; one-sided p about 0.04). Ties in the prediction stay ties.
- Fail: below 0.9, logged in `LESSONS.md`.
- Weakness: n = 5 is small. A pass means "not contradicted", not confirmed. More hydrides beyond position 18 would make this stronger.
