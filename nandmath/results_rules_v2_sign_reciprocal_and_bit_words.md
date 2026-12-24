# Results for registered v2 (rules_registered_v2_sign_reciprocal_and_bit_words.md)

Run 2026-12-23, exact Fraction arithmetic, seed 20261223, on the linked computer's compute VM (run_mgq493r53mrxpd1fvh62w26axy). The rules were not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| S1 | 144 integer-shift instructions give 52 distinct ops (12 add, 18 real, 22 imaginary) | 52 (12, 18, 22); imaginary coefficients 2..12 and -1/2..-1/12 | PASS |
| S2 | integer shifts: x(-5i) and x(i/5) unreachable, x5i reachable; tenths grid: all three reachable | integer: x(-5i) no, x(i/5) no, x5i yes (as predicted). Tenths grid: x(-5i) yes, x(i/5) yes, x5i NO | FAIL (tenths clause, x5i) |
| S3 | x0 only from (+0,-0); fail only from (-0,+0); (+0,+0), (-0,-0) add 0 | exactly those | PASS |
| C1 | NAND(1,1) falls through; NAND(0,1) jumps to CB | as predicted | PASS |
| D1 | ADD64 = 576 NANDs, 576 steps, constants intact, correct on 10005 pairs | 576 instructions, 576 steps, 0 wrong, addresses 0 and 1 intact | PASS |
| D2 | MUL64 = 41024 NANDs, constants intact, correct on 100 pairs | 41024 instructions, 0 wrong, addresses 0 and 1 intact | PASS |

## About the S2 failure
The failed clause is my prediction, not a rule defect: on the tenths grid every shift has magnitude at most 1, so for opposite-sign pairs d = l - r is at most 2, and x5i (d = 5) cannot arise. I predicted it wrongly. x5i is reachable on the integer grid, so the rule still reaches it. The result stands as a FAILED prediction; the grid in the prediction was badly chosen.

## What this shows and does not show
- The sign-pattern reciprocal works as registered, including the fail case for (-0,+0), the reciprocal of zero. Consequence found: with integer shifts, the imaginary multipliers are only the positive integers >= 2 and the negative reciprocals -1/2 .. -1/12; x(-5i) and x(i/5) need fractional shifts. The sign pattern fixes the sign of d for opposite-sign pairs, so the sign of an imaginary multiplier is tied to whether it is an integer-type or a reciprocal-type.
- With the bit-address convention (0th bit address, constants at addresses 0 and 1) and the NAND-with-branch instruction (TRUE = fail jumps to CB), a PID body of straight-line NAND instructions computes a 64-bit add and multiply exactly modulo 2^64.
- NOT shown: the +/* shift rules as a NAND program; signed words, fractions, infinity or infinitesimals in bits; complex arithmetic in bits; division; anything about "all of mathematics". Branch (CB) was exercised only in the tiny C1 test; the adder and multiplier are straight-line. Polarity (a) is my default, not a user choice.
