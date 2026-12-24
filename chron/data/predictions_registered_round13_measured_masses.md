# Registered expectation, round 13: stiffness fits with measured isotope masses in place of whole mass numbers
Written BEFORE any measured isotope mass was looked up or any fit rerun. Done at the user's request as a sensitivity check;
it uses measured masses only for mu (reduced mass) and the force-law inputs, nothing else changes.

## What changes
- Every mass number A in mu, k and r is replaced by the measured mass of that isotope (python package periodictable 2.1.0,
  which carries measured isotope masses). Ranks, hump and early terms are untouched.
- Stored stiffness: k_new = k_old * mu_new/mu_old exactly (the measured fundamental is unchanged).
- Bond length has two bounds. Bound A: r unchanged (taken as measured directly). Bound B: r_new = r_old*sqrt(mu_old/mu_new) (r from Be with mu).
- Polyatomics (rounds 9 and 10): masses in the G-matrix use measured masses; frequencies and geometry unchanged.

## Expectation (frozen)
Size of change: relative change in mu is at most 0.8 per cent where hydrogen is a partner (1.0078 against 1) and about 0.1 per cent or less
where both atoms are heavy. So every k changes by less than 1.5 per cent, and the leave-one-out typical miss of the plain and pair-level laws moves by less than 0.01
(ratio scale). The ordering plain, pair-level, hydrogen-core does not change. Polyatomic measured f changes by 0.8 per cent or less.

## Flag rule
Report as a sensitivity finding if: any molecule's k changes by more than 1.5 per cent; or a leave-one-out typical miss moves by more than 0.02;
or the model ordering changes; or a polyatomic prediction ratio crosses 1.0. Otherwise report no sensitivity.
Baseline is recomputed with the same code on the unchanged data; if no definition of typical miss reproduces 1.319, say so.
