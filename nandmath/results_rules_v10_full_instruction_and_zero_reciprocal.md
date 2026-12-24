# Results: v10 whole +/* instruction as one NAND body, 1/0 = infinity (2026-12-24)

Registration: rules_registered_v10_full_instruction_and_zero_reciprocal.md (written before computing; supplement v10b registered after seeing K2, before its run).
Run on the user's own computer (compute VM). Body executed by a small C loop doing exactly the NAND step v = 1 - (mem[L] & mem[R]). Seeds 20261226 (exploratory smoke test, 24 cases, 0 mismatches, not counted), 20261227 (K2-K6), 20261228 (v10b). Run ids: K2-K6 run_0ats5sveec4h3rc7sy7ksphfk2; v10b run_cdrhwv2xp1zn47zffe8fdhekck.

## K1 build (reported, not predicted)
One straight-line body of 2,418,200 NAND instructions: RECIPX 855,625 + MULX 1,278,646 (the v9 circuits, relocated unchanged) + 283,929 new (256-bit equality, operand selection, two exact fraction add/subtract circuits with overflow and special checks, 1/0 word, selection, FAIL combination).

## Outcomes
- K2 PASS: 120 single instructions, 0 mismatches against the reference model (FAIL flag, and value of x and exact pattern of y in all four fields). Quota filled: 15 add, 15 multiply, 15 reciprocal-then-multiply, 15 reciprocal-of-zero, 15 mixed-sign FAIL, 15 difference FAIL, plus 30 random (random ones landed: 1 add, 1 mixed, 2 multiply-FAIL, 26 special-operand FAIL).
- K2 COVERAGE GAP (disclosed): the 15 "difference FAIL" cases were ALL special-operand failures; my generator rarely produced a sum or difference overflow, so that subcase was not exercised in K2.
- v10b PASS (registered after seeing the gap): 90 cases (30 numerator overflow, 30 denominator product >= 2^64, 30 denominator product exactly 2^64-1), reference tag 'sumfail' and FAIL flag 1 in all 90, 0 mismatches.
- K3 PASS: 1/0 gives -k*H with imaginary exact zero (x = -k, y = 0; imaginary 0/1) in 10 of 10 variants; the same L, R with z real part k/2 or k/3 FAILs (non-integer coefficient) in 10 of 10.
- K4 PASS: add with a special operand FAILs in 10 of 10; the machine harness left z unchanged, set bit 0 of the WB word, and jumped to CB.
- K5 PASS: 30 random 6-instruction programs, 344 machine cycles, 0 mismatches between the body and the reference on the machine's own state. Cycle mix: add 20, multiply 15, reciprocal 10 succeeded; FAIL: mixed 133, special 119, multiply-FAIL 39, reciprocal-FAIL 8. (Many random programs fail early; successes are a minority.)
- K6 PASS: addresses 0 and 1 held 0 and 1 after every body run in K2 and K5.

## Findings
1. As predicted, 1/0 is -H in the machine: reciprocal is reached only when both a-numerators have sign bit 1, and an exactly zero difference then carries the -0 pattern. +H never arises from this instruction.
2. The 1/0 rule makes the v9 reciprocal's FAIL on S = 0 unreachable inside the instruction (masked); the stand-alone RECIPX still FAILs there.
3. Zero differences are -0 patterns (one's complement), so equal-valued but differently written words subtract to -0, never +0.

## Caveats
- The reference model is mine (pattern-level emulation of the registered rules), so passing shows the circuit matches the rules, not that the rules are the intended mathematics.
- Machine level (operand reads by word address, pending write, WB bit and CB jump) is a harness, as in v1-v2, not NAND gates. Selection, equality, add/subtract, reciprocal and multiply ARE NAND gates in the one body.
- The WB fail bit is bit 0 of the WB word (my reading of "[WB] = 1").
- Not tested: literal operand words, infinity operands to add/subtract, reciprocal of infinite or infinitesimal words, rational coefficients, higher orders (H^2), field growth without reduction.
