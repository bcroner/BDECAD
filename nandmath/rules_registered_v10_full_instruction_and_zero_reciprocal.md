# The whole +/* instruction as one NAND body, plus 1/0 = infinity. Registered v10

Registered 2026-12-24, BEFORE any computation. User decisions: a finite 0 is an exact zero; 1*0 means e (coefficient 1) (the v9 encoding); 1/0 must NOT fail; integer coefficients kept; wire the instruction end to end.

## 1/0 rule (new)
The reciprocal of a complex divisor that is exactly zero (S = U^2 + V^2 = 0 in RECIP) is no longer FAIL: it returns (+-1)/0 + (0/1) i, i.e. +-1*H real, imaginary exact zero. The sign is the sign bit of the divisor's a-numerator pattern (-0 gives -infinity, +0 gives +infinity). EXPECTED CONSEQUENCE, flagged: in the machine the reciprocal branch is reached only when both operand sign bits are 1, and a zero difference d = L - R then comes out as the -0 pattern, so 1/d is -H in the machine. +H arises only from a divisor word written with a +0 a-numerator, which this instruction never forms.
Reciprocal of an infinite or infinitesimal divisor remains FAIL (v9 scope).

## Instruction (L, R words of 256 bits, accumulator z a 256-bit word, WB word address, CB branch)
One straight-line NAND body, all branches computed and selected by gates:
1. eq = (L == R) as 256-bit patterns. sL, sR = sign bits (top bit of the a-numerator) of L and R.
2. If eq: z' = z + L (exact fraction sum per part).
3. Else if sL != sR: FAIL (undefined).
4. Else d = L - R (exact fraction difference per part, unreduced). If sL = sR = 0: w = d. If sL = sR = 1: w = RECIPX(d). Then z' = z * w with MULX (v9).
5. FAIL: z unchanged. Overflow of a 64-bit numerator or denominator in the sum or difference, a finite denominator equal to 2^64-1, any special (y = 0 or 2^64-1) part in the operands of the sum or difference (sum and difference are finite-only), or any FAIL of RECIPX or MULX.
Machine level (harness, as in the v1-v2 call-stack machine): the call copies the words at L and R into the body's windows; the body returns z' and FAIL. On success z becomes z', z' is written to the word at WB at the start of the next cycle, IP+1. On FAIL z is unchanged, the single bit at address WB is set to 1, IP = CB. Addresses 0 and 1 hold 0 and 1 and are never written.

## Predictions
K1. The body builds; its instruction count is REPORTED, not predicted.
K2. Single instructions against a reference model of the rules above: 120 cases from a quota sampler, 15 each of: add succeeded, multiply succeeded, reciprocal-then-multiply succeeded, reciprocal of exact zero succeeded, mixed-sign FAIL, difference FAIL (special operand or overflow), plus 30 random cases. FAIL flag equal in all; when no FAIL, z' equal as (x value, y exact pattern) in all four fields. 0 mismatches.
K3. 1/0: z = 3/1, L = -3/1, R = -6/2 (both sign bit 1, different patterns, d exactly 0) gives real part x = -3, y = 0 (-3*H), imaginary exact zero; z = 1/2 with the same L, R gives FAIL (non-integer coefficient). 10 variants each, 0 errors.
K4. Add with a special operand FAILs: 10 cases with eq true and z or L special; z unchanged, 0 errors.
K5. End to end: 30 random programs of 6 instructions over a pool of 8 words, run on the machine harness (pending write next cycle, FAIL sets WB bit and jumps to CB, at most 20 cycles). At every cycle the NAND body's FAIL flag and z' equal the reference model's on the machine's actual state: 0 mismatches.
K6. Addresses 0 and 1 hold 0 and 1 in the machine memory and in every body run.

## Scope
Not tested: literal operand words, infinity operands to sum and difference, reciprocal of infinite or infinitesimal, rational coefficients, timing of the pending write beyond one cycle. The reference model is mine.

## Supplement v10b (registered 2026-12-24 AFTER seeing K2, BEFORE its run)
Seen in K2: the generator for "difference FAIL" produced only special-operand failures (15 of 15); no sum or difference OVERFLOW case reached the circuit (in a 60-draw check afterwards, 3 of 60 draws were overflow, 29 special). That subcase of K2 was therefore not exercised.
S1. 30 cases each of three overflow kinds, L != R, finite words, reference tag must be 'sumfail': (a) numerator overflow, L_a = 2^62 / 1 and R_a = -2^62 / 1 (difference 2^63); (b) denominator product >= 2^64, y_L = y_R = 2^33; (c) denominator product exactly 2^64 - 1, y_L = 2^32 - 1, y_R = 2^32 + 1 (reserved pattern). Other fields random finite small. Seed 20261228. PASS = FAIL flag 1 in all 90 and reference tag 'sumfail' in all 90; 0 mismatches.
