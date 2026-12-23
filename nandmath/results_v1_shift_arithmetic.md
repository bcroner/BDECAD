# Results for registered v1 (rules_registered_v1_shift_arithmetic.md)

Run 2026-12-23, exact Fraction arithmetic, seed 20261223, on the linked computer's compute VM (run_vbmyagzcfchfpc6jxv3t4tk84s). The rules were not changed after seeing results.

| Prediction | Registered | Result | Verdict |
|---|---|---|---|
| P1 | 144 instructions, 44 distinct ops (12 add, 10 real mult, 22 imaginary mult) | 44 (12, 10, 22); real {+-1..+-5}; imaginary {+-2..+-12} | PASS |
| P2 | x i not reachable with nonzero integer shifts; (1/2,-1/2) gives x i | not reachable; (1/2,-1/2) = x i | PASS |
| P3 | x0 only from (+0,-0), (-0,+0); (+0,+0), (-0,-0) add 0 | exactly those two; both same-sign zero pairs add 0 | PASS |
| P4 | 10000 random sequences of 1-6 instructions are all complex-affine | 10000 of 10000 | PASS |
| P5 | z^2 and 1/z not reachable (not affine) | z^2 not affine; 1/z not affine | PASS |
| P6 | non-injective exactly when the sequence contains x0 | 111 with x0, all non-injective; 0 with x0 but injective; 0 without x0 but non-injective | PASS |

Disclosed change from the user's earlier examples (not a prediction): (1,5) is x(-4), (2,6) is x(-4), (5,1) is x4.
Complex-input spot checks: L=3+4i, R=0 gives x(3+4i); L=R=2+i gives add (2+i).

## What this does and does not show
- P1 to P3 and P6 confirm the code matches counts derived by hand from the rules. They test the code, not the idea.
- P4 and P5 are the informative ones: with constant shifts every program is z -> alpha z + beta. No polynomial of degree 2 or more, no 1/z. For those, the shifts must be read from variables (the NAND operands), which is the open link.
- Nothing here addresses how NAND bits produce the shifts, or "all of mathematics".
