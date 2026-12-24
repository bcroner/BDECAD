# Complex words and sign-bit selector. Registered v3

Registered 2026-12-23, BEFORE any computation. User decisions: operands are addresses of 128-bit words written by an earlier WRITE_BACK, two 64-bit halves a (real) and b (imaginary); the selector reads the sign bits of a_L and a_R: (+,+) multiplies by d, (-,-) multiplies by 1/d, mixed patterns left undefined for now. Builds on v2 files (real-input rules there are kept, not used here).

## Word layout (assumption of mine: the user did not give the 64-bit encoding)
A 128-bit word at address w: bits w..w+63 are the a-part, bits w+64..w+127 the b-part. Each part is sign-magnitude: sign at its top bit (w+63 for a, w+127 for b; 1 = negative), magnitude in the lower 63 bits, least significant bit first. +0 and -0 are different bit patterns. Parts are integers.

## Rule (L, R words; d = L - R componentwise on values; zero has value 0 whatever its sign)
1. Identical 128-bit patterns: add L to the accumulator.
2. Else sign(a_L) and sign(a_R) both +: multiply by d.
3. Else both -: multiply by 1/d, with 1/(x+yi) = (x - yi)/(x^2+y^2); FAIL if d = 0.
4. Mixed signs: undefined. Placeholder registered behaviour: FAIL.
The accumulator z is exact rational complex in the simulator; it is not yet stored in bits.

## NAND programs (bit-addressed, NAND-with-branch from v2, TRUE = fail, CB = next instruction)
- SELECTOR: from s_L = bit L+63 and s_R = bit R+63 compute mult = NOT s_L AND NOT s_R, recip = s_L AND s_R, mixed = s_L XOR s_R, using NOT x = NAND(x,x), AND = 2 NANDs, XOR = 4 NANDs.
- EQUALITY: eq = AND over 128 bits of XNOR(L_i, R_i), XNOR = XOR + NOT (5 NANDs), accumulated by sequential ANDs.

## Predictions
V1. Word round-trip: encode then decode returns the same (sign, magnitude) parts for 10000 random words and edge cases; +0 and -0 give different 128-bit patterns.
V2. Class counts over the grid a, b in {+0,-0,+1,-1,+2,-2} (36 words, 1296 instructions): adds 36; x0 6; recip-of-zero fails 6; mixed fails 648; multiplies by nonzero d: 300 (+,+) and 300 (-,-). (6 + 6 + 648 + 36 + 300 + 300 = 1296.)
V3. With integer parts of magnitude 0..6, both signs, the multipliers x5i, x(-5i), x(i/5), x(-i/5), x(1/5), x(-5) are all reachable.
V4. SELECTOR is exactly 10 NAND instructions; truth table: (s_L,s_R) = (0,0) gives mult 1, recip 0, mixed 0; (1,1) gives mult 0, recip 1, mixed 0; (0,1) and (1,0) give mult 0, recip 0, mixed 1.
V5. EQUALITY is exactly 894 NAND instructions and matches pattern equality on 2000 random word pairs (half forced equal), plus all single-bit-flip cases tried and the (+0 vs -0) b-part case.
V6. The dispatch class computed from the NAND flags (eq, mult, recip, mixed) equals the reference class by sign pattern (add / multiply / reciprocal / undefined) on 2000 random pairs and on all 1296 grid pairs.

## Pass / fail
Exact match passes. A failure is reported as a failure. A change after seeing results is a new version.

## Scope
This tests the sign-bit selector and the equality check as NAND programs on 128-bit words, and the rule table in exact arithmetic. It does NOT compute L - R, 1/d or the product z*d in bits, does not store z in bits, and does not encode fractions, infinity or infinitesimals. Division and reciprocal arithmetic in NAND are the next gap.
