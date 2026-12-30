# Prediction P007: rule D9 on pairs that reach ladder positions 55 to 86

Status: **PASSED** (tested 2026-12-30, n = 279: Spearman rho(D9) = 0.672, needed 0.5; D7 on the same rows 0.583, so D9 beat D7 by 0.089, needed 0.05). Same rows: D8 0.574, level product alone 0.482, fill sum alone -0.083. Split (not part of pass/fail): heavier partner in positions 57 to 70, n 131: D9 0.778, D7 0.746; heavier partner elsewhere, n 148: D9 0.553, D7 0.461. Rows and values: `data/p007_rows.csv`.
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

## Checks and caveats
- 308 rows typed, 29 removed as already used, 279 tested.
- Overlap check against earlier rows (31 pairs that were removed): median difference 10.5 kJ/mol, with a few large source disagreements, mostly the barium halides (BaF 580.6 here vs 364.0 in NBS 1970; BaCl 443.0 vs 259.0; BaBr 402.0 vs 269.9) and lead chalcogenides (PbS 398 vs 305). Those overlapping pairs are not in the test. Source disagreement of this size is a noise floor on any rank correlation.
- 308 values typed by hand from a web-fetched table; transcription is cross-checked only through the overlaps.
- D9 was chosen from seen data (475 rows), then registered; this is its first fresh-data test. The pass is on ladder positions 55-86 only.
