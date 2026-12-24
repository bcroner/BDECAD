# Results for registered v9 (rules_registered_v9_infinity_and_infinitesimal_words.md, incl. supplement v9b)

Run 2026-12-24, linked computer's compute VM. Runs: run_pt4p9z69jydf0yhr9dk9jzdefe (v9), run_tq2bsv8jh4dabkvrmnrv6e7mah (v9b). Rules not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| I1 | classification flags equal reference on 3000 random parts | 0 mismatches | PASS |
| I2 | MULX equals reference on 300 random cases (FAIL flag, x value, y pattern), with at least 20 each of order +1, order -1, finite-with-special, FAIL | 0 mismatches; outcome mix +1: 13, -1: 9, finite-with-special: 15, FAIL: 210, other finite: 53. Coverage minimums NOT met for +1, -1 and finite-with-special | exact-match PASS, coverage clause FAIL |
| J1 (v9b, registered after seeing I2) | quota sample, 30 each of +1, -1, finite-with-special, FAIL (120 cases): 0 mismatches | 0 mismatches, quotas filled in 734 draws | PASS |
| I3 | (c e)(d H) = c*d finite and (c H)(d finite) = (c*d) H, 20 pairs each | 0 errors of 40 | PASS |
| I4 | 10 each of H*H, e*e, H plus live finite term in one part, H times finite denominator 5 (DD != 1), special part with x = 0: all FAIL; reserved denominator 2^64-1 finite result: FAIL | 0 errors of 50; reserved case FAIL (reference also FAIL) | PASS |
| I5 | v8 RECIP flag 0 for some special-denominator inputs (the flaw); RECIPX flags all 1; 15 finite inputs unchanged and exact | v8 flag was 0 in 3 of 10; RECIPX flag 1 in 10 of 10; 0 errors of 15 | PASS |
| I6 | addresses 0 and 1 intact | intact | PASS |

Reported (not predicted) counts: MULX 1,278,646 NAND instructions (v8 MUL 1,273,165, so +5,481); RECIPX 855,625 (v8 RECIP 854,981, so +644). (An intermediate printout of "854982" for v8 RECIP in the run double counted one instruction; the circuit is 854,981 plus 644.)

## What this shows and does not show
- Infinite (x/0) and infinitesimal (x/2^64-1) numbers with integer coefficients work as words: (c e)(d H) = c d, H and e times a finite integer scale, H*H, e*e and mixed-order sums FAIL, non-integer coefficients FAIL, and a special part with x = 0 FAILs. Verified against a reference model of the rules registered, and the model and circuit agree on 420 mixed cases.
- The reference model is mine: it checks the circuit against my encoding and rules, not against your intended mathematics. The choices to confirm are listed in the registration (plain finite 0 absorbing; 1*0 as e with coefficient 1; 1/0 stays FAIL; integer coefficients only).
- Found and fixed a flaw: v8 RECIP (and v8 MUL, which assumed nonzero input denominators) silently treated a zero denominator as an ordinary number. RECIPX guards the reciprocal; MULX classifies every part.
- Not done: reciprocal of an infinite or infinitesimal word, higher orders, rational coefficients, the machine loop and selector wiring, limits and e as a computation.
