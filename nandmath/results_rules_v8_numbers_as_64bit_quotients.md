# Results for registered v8 (rules_registered_v8_numbers_as_64bit_quotients.md)

Run 2026-12-24, seed 20261224, linked computer's compute VM (run_5qjjvkbvmzpheyv6556s12rdmp). Rules not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| W1 | RECIP 854981, MUL 1273165 NAND instructions | exactly those | PASS |
| W2 | 256-bit complex word round trip; +0/-0 and 1/5 vs 2/10 differ | 2000 words, 0 failures; both differ | PASS |
| W3 | MUL on 25 in-range cases exact | 0 errors | PASS |
| W4 | MUL FAIL flag equals reference on 40 mixed cases (15 large) | 0 mismatches; reference FAIL in 15 of 40 | PASS |
| W5 | MUL by 1, i, 1/5, 0 (both zero patterns), 8 cases each | 0 errors of 40 checks | PASS |
| W6 | RECIP in-range exact (20) and flag matches reference (25 mixed) | 0 errors, 0 mismatches | PASS |
| W7 | RECIP then MUL equals a/b exactly on 8 cases | 0 errors | PASS |
| W8 | addresses 0 and 1 intact | intact | PASS |

## What this shows and does not show
- With every number held as x/y in two successive 64-bit fields (a complex number is 256 bits), the reciprocal (854,981 NANDs) and the complex multiply (1,273,165 NANDs) run exactly as NAND programs, failing on overflow. Division is the reciprocal then the multiply.
- The in-range tests use values far below the field limits (|n| <= 2^14, d <= 2^10 for MUL), so unreduced results fit; the large cases (reference FAIL in 15 of 40 for MUL) exercise the overflow path. Without reduction each multiply roughly doubles the bits of the denominator, so a program of a few multiplies already reaches FAIL on 64-bit fields.
- Not done: machine loop with stored z, operands read by address, selector wiring, infinity and infinitesimal words, zero input denominators (assumed nonzero), the v3 selector and equality re-tested on 256-bit words.
