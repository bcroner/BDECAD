# Fraction words, one's complement, NAND add/subtract. Registered v4

Registered 2026-12-23, BEFORE any computation. User decisions this round: each 64-bit part holds a numerator/denominator pair; one's complement, not sign-magnitude; no subtraction on sign-magnitude words. Builds on v3 (selector on sign bits of a_L and a_R; (+,+) multiply by d, (-,-) multiply by 1/d, mixed undefined).

## Word layout (my assumptions where marked)
128-bit word at w, LSB first within each field:
- a numerator w..w+31 (32 bits, one's complement, top bit w+31 = sign; negative = bitwise NOT of magnitude; +0 = all zeros, -0 = all ones)  [32/32 split is MY assumption]
- a denominator w+32..w+63 (32 bits, unsigned, nonzero, not reduced)
- b numerator w+64..w+95 (one's complement), b denominator w+96..w+127.
Part value = numerator/denominator. The selector reads the a-numerator sign bits (w+31).

## Rule (L, R words; exact rationals; d = L - R componentwise)
1. Identical 128-bit patterns: add L. (Pattern equality, so 1/5 and 2/10 are different words; +0 and -0 are different words. Many-to-one is kept.)
2. Else both a-sign bits 0: multiply by d. Both 1: multiply by 1/d, FAIL if d = 0. Mixed: undefined (fail placeholder).

## NAND programs (bit-addressed, TRUE = fail, polarity (a) as before)
- ADD32: one's-complement add of two 32-bit numerators: 32 full adders (9 NAND each) with carry-out, then end-around carry: a second pass of 32 full adders adding the carry bit to the sum (other input address 0). 576 NANDs.
- SUB32: NOT of the subtrahend (32 NANDs, NOT x = NAND(x,x)) then ADD32: 608 NANDs.
- SELECTOR (10 NANDs) and EQUALITY (894 NANDs) as in v3, with selector bits w+31.

## Predictions
X1. Round trip: encode then decode returns the same (numerator value incl. sign of zero, denominator) for 10000 random words; +0 and -0 numerators differ in bits; 1/5 and 2/10 differ.
X2. ADD32 is 576 instructions and SUB32 608. On 5000 random pairs with |x| < 2^30 plus the cases +0,-0 with +0,-0, results equal the exact integer sum and difference as values (a result of zero may be either pattern).
X3. In SUB32, x - x gives the -0 pattern (all ones) for every x tested (500 random plus +0 and -0).
X4. SELECTOR truth table as in v3 (10 NANDs) and dispatch class from NAND flags equals the reference class on the 1296-pair grid of numerators {+0,-0,+1,-1,+2,-2} (a and b, denominator 1) and on 2000 random word pairs, 0 mismatches. EQUALITY is 894 NANDs and has 0 mismatches on 2000 pairs.
X5. With numerators of magnitude 0..6 and denominators 1..6 (both signs), the multipliers x5i, x(-5i), x(i/5), x(-i/5), x(1/5), x(-5) are all reachable, and x(1/5) is reachable by at least two different (L,R) routes (direct d=1/5 with (+,+); reciprocal of d=5 with (-,-)).
X6. Not done here: fraction difference needs cross-multiplication n1*d2 - n2*d1 (a 32x32 multiply to 64 bits, overflows a 32-bit field). Stated as out of scope, not tested.

## Pass / fail
Exact match passes; failures reported as failures; changes after seeing results are a new version.
