# Prediction P008: rule D9 scores hydrogen pairs (hydrogen partners not seen before)

Status: **FAILED** (tested 2026-12-30, n = 20 fresh hydrogen partners: Spearman rho(D9) = 0.171, needed 0.6). Same rows: D5 (partner fill over level) 0.51, D4 (partner fill alone) 0.515, 1/level 0.15, D7 0.086. Rows: `data/p008_rows.csv`. Fresh partners: As, Cd, Cs, Hg, In, K, Mo, Pd, Pt, Rb, Rh, Ru, Sb, Se, Sn, Sr, Te, Tl, Yb, Zn.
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

## Notes
- All 50 plain-valued hydrogen rows of the table were listed; 30 partners were already seen and excluded; 20 fresh. Bounds (<=, >) and cations or polyatomics were dropped as per the selection rule.
- Exploratory afterwards (not part of the test): without Zn, Cd and Hg (the three weakest hydrides: 85.8, 69.0, 39.844 kJ/mol), D5 0.846, D4 0.769, D9 0.373 on n = 17. On all 50 rows (in-sample): D5 0.743, D4 0.565, D9 0.402.
