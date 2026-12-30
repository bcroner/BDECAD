# Prediction P008: rule D9 scores hydrogen pairs (hydrogen partners not seen before)

Status: **PENDING** (frozen before any hydrogen row of the Luo table is fetched or seen).
Rule D9 (`chem/bond.py`, `strength_d9`), applied to hydrogen at ladder position 1 (fill 0.5, level 1) with a partner. No refit, no special case for hydrogen.

## Why
For hydrogen pairs the repo has used a separate rule (D5: partner fill over partner level; it fits the 19 hydrides already seen at rho 0.921, in-sample). D9 is the same fill-over-level form multiplied by a complement, and passed on non-hydrogen pairs (P005, P007). This asks whether one rule covers both.

## Rows (fixed now, by structure only)
Hydrogen rows (H-X) of the Luo CRC Table 1 (D298, kJ/mol; the Imperial College copy, read through a web fetch), with: partner at ladder position <= 86, no noble gas, no isotope (D or T), a plain value (ranges, inequality or approximation signs drop the row; plus-or-minus is fine), and the partner NOT one of those already seen in earlier hydrogen work. Already-seen partners (excluded): H, Li, Be, B, C, N, O, F, Na, Mg, Al, Si, P, S, Cl, Ca, Sc, Ti, V, Cr, Mn, Fe, Co, Ni, Cu, Ga, Ge, Br, Ag, I, Ba, Au.
Disclosure: no hydrogen row of this table has been shown to me before this registration. I know general chemistry values for some hydrides from memory; I have not used them to choose the rule or the threshold.

## Test (fixed now)
- Pass: Spearman rho(D9, D298) >= 0.6 on the selected rows, with n >= 15.
- Fail: otherwise. If n < 15 the test is void and said so.
- Also reported, not part of pass/fail: D5, D4 (partner fill alone), the partner's level alone, and D7.
