# Prediction P007: rule D9 on pairs that reach ladder positions 55 to 86

Status: **PENDING** (frozen before the rows are typed or any statistic is computed).
Rule D9 (`chem/bond.py`, `strength_d9`): comp x (f_A / level_A + f_B / level_B), with comp = 1 - |f_A + f_B - 1|. No fitted parameters. Baseline D7; D8 and the level product are reported too.

## Where D9 came from (disclosure)
- An in-sample screen of 14 parameter-free forms on the 475 non-hydrogen rows used so far (NBS 138, P004's 45, P005's 135, P006's 157). D9 was the best pooled form (0.606) and the best on NBS (0.570), P004 (0.518) and P005 (0.699); on P006 it scored 0.442 against D7's 0.469. D7 pooled 0.495, D8 0.538, level product 0.434.
- The fill-over-level form is the one that first appeared for hydrogen (D5). Here it is multiplied by the complement. That D9 is a hydrogen-style form extended to all pairs is a modest sign of one rule, not proof.
- Chosen from seen data: a pass here is the first real test.

## Row selection (fixed now, by structure only)
Rows of Luo's CRC Table 1 (D298, kJ/mol; via the web fetch of the Imperial College copy) with: both partners at ladder positions <= 86, at least one at positions 55 to 86 (so lanthanides, Hf to Au, Hg, Tl, Pb, Bi, Po and Cs, Ba, La are in), no hydrogen, no noble gas, a plain value (ranges, inequality or approximation signs drop the row; plus-or-minus is fine), actinide partners (position above 86) out, and the pair not already used (NBS 138, P004, P005, P006).
Disclosure: the whole table was visible to me before this was written; no rule was compared with a value. Values are typed by me and checked against the archive and NBS wherever a pair overlaps.

## Test (fixed now)
- Pass: Spearman rho(D9, D298) >= 0.5 and rho(D9) at least 0.05 above rho(D7), on all selected rows.
- Else fail. Ties stay ties. If n < 20 the test is void and said so.
- Also reported (not pass/fail): split by whether the heavier partner is in the lanthanide span (positions 57 to 70) or not.
