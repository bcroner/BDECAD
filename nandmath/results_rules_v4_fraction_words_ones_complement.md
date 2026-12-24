# Results for registered v4 (rules_registered_v4_fraction_words_ones_complement.md)

Run 2026-12-23, seed 20261223, linked computer's compute VM. Runs: run_zrscfr65s9qsythjznqvkvdya9 (X1-X5 first pass), run_hwf3mw0y2tn9sx3y5bfz05d11x (X5 exhaustive). Rules not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| X1 | round trip exact; +0/-0 differ; 1/5 vs 2/10 differ | 10000 words, 0 failures; both differ | PASS |
| X2 | ADD32 = 576, SUB32 = 608 NANDs; correct on 5000 random pairs + zero cases | 576 and 608; 0 add errors, 0 sub errors | PASS |
| X3 | x - x gives the -0 pattern (all ones) | 502 of 502 | PASS |
| X4 | selector 10 NANDs, truth table; dispatch 0 mismatches on 3296 pairs; equality 894 NANDs, 0 mismatches on 2000 | exactly so (904 NANDs combined) | PASS |
| X5 | all six multipliers reachable; x(1/5) by at least two routes | first pass FAILED to show it (see below); exhaustive run: all six reachable, x(1/5) by both direct (+,+) and reciprocal (-,-) routes | PASS after deviation |
| X6 | fraction difference (cross-multiplication) not done | not done | out of scope |

## Deviation to disclose
My first X5 pass subsampled the word sets (every 3rd and 5th) for speed, which I did not register. It found only x(-5), x(-5i), x(1/5), x(i/5) and missed x5i and x(-i/5): an artifact of the subsampling, not of the rule. The exhaustive run over all 48 distinct (sign, value) parts (2304 words) is the registered claim and passes. Counts there are (a-part pairs) per route, not instruction counts.

## What this shows and does not show
- One's-complement add and subtract with end-around carry work as 576- and 608-instruction NAND programs on 32-bit numerators. x - x lands on -0, so zero has two patterns in use, as you wanted.
- The selector and dispatch work on the new layout with the sign at the top bit of the a-numerator.
- With numerator/denominator parts, x(1/5) is reachable two ways (direct and reciprocal): the many-to-one you intended.
- NOT shown: fraction subtraction in bits (n1*d2 - n2*d1 overflows a 32-bit field), 1/d in bits, z*d in bits, storing z, infinity and infinitesimal words. The 32/32 numerator/denominator split and the operand-sign position are my assumptions.
