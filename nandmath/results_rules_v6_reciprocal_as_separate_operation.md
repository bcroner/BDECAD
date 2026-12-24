# Results for registered v6 (rules_registered_v6_reciprocal_as_separate_operation.md)

Run 2026-12-23, seed 20261223, linked computer's compute VM (run_myzwp71bz5f06ahnykexnsnyv2). Rules not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| Z1 | RECIP = 213477 NAND instructions | 213477 | PASS |
| Z2 | 60 in-range words: FAIL 0, exact formulas, b*w = 1 exactly | 0 errors (a zero divisor appearing by chance was checked to FAIL instead) | PASS |
| Z3 | FAIL flag equals integer reference on 100 mixed cases (10 zero, 30 large, 60 small) | 0 mismatches | PASS |
| Z4 | a * w = a / b exactly (exact arithmetic, 60 a) | 0 errors | PASS |
| Z5 | real-only divisor gives w = q/p exactly, 20 cases | 0 errors | PASS |
| Z6 | addresses 0 and 1 intact | intact | PASS |

## What this shows and does not show
- The reciprocal of a complex fraction word runs as its own 213,477-instruction NAND operation that writes a word, with a FAIL flag for a zero divisor or a result that does not fit the 32-bit fields. Division is then a multiply by that word, in a separate operation.
- Z4 uses exact rational arithmetic for the multiply; the NAND complex multiply is NOT built. Z3 does not record how many of the 30 large cases actually overflowed versus fit, only that every flag matched the reference.
- With 32-bit fields the reciprocal overflows quickly (QS*U needs about 3 times the width of the inputs); the tests that pass in range use |p|, |r| <= 60 and q, s <= 100. Unreduced fractions grow with every operation, and no gcd reduction is allowed by design, so a long program will hit FAIL unless the fields are wider or reduction is allowed somewhere.
- Not done: complex multiply in NAND, storing z, infinity and infinitesimal words, and wiring RECIP to the (-,-) selector pattern.
