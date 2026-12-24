# Results for registered machine v2 (machine_registered_v2_wb_fail_nand.md)

Run 2026-12-23, exact Fraction arithmetic, seed 20261223, on the linked computer's compute VM (run_bmqtffwbkh4mzpszgyacfwcvbs). The rules were not changed after seeing results.

| Test | Registered | Result | Verdict |
|---|---|---|---|
| R1 | SP-relative reads, R0 garbage and never read: nested call resumes at 11; recursion 5 frames all correct; SP ends at 100 | nested resumes at 11; 4 of 4 inner returns correct, outermost 301; SP 100 | PASS |
| T7 | z reaches WB one cycle later: mem[700] unset after call 1, 5 after call 2; mem[701] 25i after call 3; mem[702] unset after call 3, 2+25i after one idle cycle | exactly that; z ended at 2+25i | PASS |
| T8 | undefined L or R cell: z unchanged, mem[WB] = 1, IP = CB; both defined: success | L undefined: WB 1, IP 900; R undefined: WB 1, IP 901; both defined: z = 2, IP 13, write pending | PASS |
| T9 | 9-NAND full adder correct; 64-bit adder of 576 NANDs equals (a+b) mod 2^64 on 10000 random plus edge pairs; NAND multiplier correct on 100 pairs | adder 576 gates, 10005 pairs, 0 wrong; multiplier 100 pairs, 0 wrong | PASS |
| T10 | z^2, z^3, z^2+z+1 exactly right on 20 points; no program of up to 4 instructions equals 1/z | all three correct on 20 points; 0 of 20000 random programs equal 1/z | PASS |

The next instruction reading the previous WB as an operand (T7's last clause) is exercised by every T10 program, which reads cell 900 written by the flush at the start of the following cycle.

## What this shows and does not show
- With operands readable from cells, the machine computes polynomials in z exactly (z^2, z^3, z^2+z+1 checked). Constant shifts alone give only affine maps (v1 result); the extra power comes from operands read from cells.
- A 64-bit adder and a multiplier can be built from NAND gates alone, correct modulo 2^64 on every pair tried. This is arithmetic on bit-strings. It is NOT connected to the shift rules: the +/* process here is a simulator routine using exact fractions, not a NAND circuit.
- Division and 1/z are not reached by + and *: 0 of 20000 random programs matched. This is expected, since every program is a polynomial in z; the random search is a weak check of a structural fact.
- The z-to-WB timing, the fail rule (undefined operand) and cell operands are my assumptions A1 to A4, accepted only by default so far.
- Not shown: that +/* can be implemented from NAND bits, that fractions, infinity or infinitesimals are representable in a bit pattern, or anything about "all of mathematics".
