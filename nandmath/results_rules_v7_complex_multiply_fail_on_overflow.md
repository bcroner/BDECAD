# Results for registered v7 (rules_registered_v7_complex_multiply_fail_on_overflow.md)

Run 2026-12-23, seed 20261223, linked computer's compute VM (run_16s7xmkc764rzrvtqmtrrpknfj). Rules not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| V1 | MUL = 321197 NAND instructions | 321197 (RECIP rebuilt: 213477) | PASS |
| V2 | 40 in-range cases: FAIL 0, exact formulas, value equals exact complex product | 0 errors | PASS |
| V3 | FAIL flag equals integer reference on 60 mixed cases (20 large) | 0 mismatches; reference FAIL in 20 of 60 | PASS |
| V4 | x(1/5), xi, x0 (both zero patterns): exact | 0 errors of 40 checks | PASS |
| V5 | RECIP then MUL equals a/b exactly on 12 cases, both flags 0 | 0 errors | PASS |
| V6 | addresses 0 and 1 intact | intact | PASS |

## What this shows and does not show
- Complex multiply of two 128-bit fraction words is a 321,197-instruction NAND program, exact, unreduced, with a FAIL flag on overflow of the 32-bit fields. Division is RECIP (213,477) then MUL, two separate operations, exact on 12 cases.
- Of the 60 mixed V3 cases, 20 failed by the reference, so the overflow path was exercised (and every flag matched). The small ranges tested are tight: |n| <= 100, d <= 15 for MUL; |p|,|r| <= 4, q,s <= 6 for the division chain. A chain of several operations will hit FAIL quickly because denominators multiply and nothing is reduced.
- Not done: the machine loop that stores z, reads operands through addresses via the call-stack machine, wires the sign-bit selector to MUL and RECIP, infinity and infinitesimal words, input denominators of zero (assumed nonzero).
