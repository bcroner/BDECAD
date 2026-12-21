# Registered prediction, round 14: white-dwarf mass falls as age rises
Claim (the user's, stated in chat): mass drops as age rises.

## Not blind (disclosed)
Before this registration the author had seen, in a search snippet, masses for the Table 7 stars and cooling ages for five of them
(40 Eri B, Procyon B, Gl 86 B, 12 Psc B, HD 159062 B). No correlation was computed in code. By eye the sign looks non-negative,
so a fail is likely. This is registered anyway so the result is on record, not tuned afterward.

## Sample
Table 7 of arXiv 2012.04847: every white dwarf that has both a dynamical mass and a cooling age printed in that table.
Age used: the cooling age's central value (for '2-3 Gyr' use 2.5; for an asymmetric error use the printed centre).
Cooling ages are model-derived (standard cooling tracks); that is a limit, stated once.

## Frozen statistic
Spearman rank correlation rho between mass and cooling age, N stars. One-sided exact permutation p for rho negative
(all N! orderings, no simulation).
PASS: p < 0.05 AND rho <= -0.60. FAIL: p >= 0.05. Report rho, N, p either way.
With N = 6, p < 0.05 needs rho at or below about -0.83, so only a near-perfect trend can pass. That is a weak test.
No tuning: no star is dropped or added after the ages are read, except one whose age is missing in the table.
