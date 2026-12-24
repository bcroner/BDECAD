# Results for registered v5 (rules_registered_v5_fraction_difference_128.md)

Run 2026-12-23, seed 20261223, linked computer's compute VM (run_qq5q4rf33n9cty46xksqjekvs7). Rules not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| Y1 | UMUL64 44480, SMULU 45248, SUB128 2432, FRACDIFF 137408 NANDs | exactly those | PASS |
| Y2 | UMUL64 exact on 200 random + edge cases | 209 cases, 0 errors | PASS |
| Y3 | SMULU exact on 100 random signed + +0/-0 | 104 cases, 0 errors | PASS |
| Y4 | FRACDIFF numerator n1*d2 - n2*d1, denominator d1*d2, value exact; at least 5 negative | 40 pairs, 0 errors, 23 negative results | PASS |
| Y5 | equal-valued unreduced fractions give zero numerator | 1/5 - 2/10 -> 0/50; 3/7 - 6/14 -> 0/98 | PASS |
| Y6 | addresses 0 and 1 intact | intact on all runs | PASS |

## What this shows and does not show
- The full difference of two unreduced fractions (64-bit one's-complement numerators, 64-bit denominators) runs as a 137,408-instruction NAND program, exact, with no reduction by gcd (many-to-one kept). A fraction's value is not simplified, so 1/5 - 2/10 is 0/50, not 0/1.
- Tested range: |numerator| < 2^62, denominator < 2^64, so no overflow. Overflow behaviour, the result's 128-bit numerator/denominator fitting back into the 64/64 fields, 1/d, z*d, storing z, and infinity and infinitesimal words are NOT done.
- The 64/64 split of a 128-bit part is my reading of "128 bits".
