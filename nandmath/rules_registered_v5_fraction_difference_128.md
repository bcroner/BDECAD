# Fraction difference in NAND with 128-bit parts. Registered v5

Registered 2026-12-23, BEFORE any computation. User decisions: each part is 128 bits (my reading: numerator 64 bits + denominator 64 bits, so the cross-multiplication fits in 128 bits); build the NAND multiplier. Builds on v4 (one's complement numerators, unreduced fractions, pattern equality, sign-bit selector).

## Layout (assumptions of mine where marked)
Part = numerator (64 bits, one's complement, top bit = sign) then denominator (64 bits, unsigned, nonzero). Word = a-part then b-part = 256 bits [64/64 split is MY reading of "128 bits"]. Selector sign bit is the top bit of the a-numerator.

## Programs (bit-addressed NAND, TRUE = fail, as in v1-v4; addresses 0 and 1 constants)
- UMUL64: unsigned 64x64 -> 128 by shift-and-add. 4096 partial-product ANDs (2 NANDs each = 8192); row 0 is the accumulator start; rows 1..63 each add a 64-bit row into acc[i..i+63] with 64 full adders (9 NANDs), carry-out becomes acc[i+64].
- SMULU: signed (one's complement) 64-bit numerator x unsigned 64-bit denominator -> signed 128-bit one's complement. Magnitude = x XOR sign (64 XORs of 4 NANDs), UMUL64, result = product XOR sign (128 XORs).
- SUB128: one's complement subtract of 128-bit values: NOT the subtrahend (128 NANDs), then two-pass add with end-around carry (2 x 128 full adders).
- FRACDIFF: for fractions n1/d1 and n2/d2: num = SMULU(n1,d2) - SMULU(n2,d1) by SUB128; den = UMUL64(d1,d2). Result is the unreduced fraction num/den (128-bit numerator, 128-bit denominator). Overflow: requires |n| < 2^62 and d < 2^64 in the tests so the 128-bit numerator cannot overflow; behaviour past that is NOT defined or tested here.

## Predictions
Y1. Instruction counts by construction: UMUL64 = 44480; SMULU = 45248; SUB128 = 2432; FRACDIFF = 137408.
Y2. UMUL64 returns the exact product on 200 random 64-bit pairs plus edge cases (0, 1, 2^64-1 in all combinations), 0 errors.
Y3. SMULU returns a 128-bit one's-complement value equal to the exact signed product on 100 random pairs with |n| < 2^62 plus +0 and -0 numerators, 0 errors (zero may be either pattern).
Y4. FRACDIFF: on 40 random fraction pairs (|n| < 2^62, 1 <= d < 2^64), numerator equals n1*d2 - n2*d1 and denominator equals d1*d2 as exact integers, and num/den equals the exact Fraction difference. Includes at least 5 pairs with a negative result.
Y5. Equal-valued unreduced fractions (1/5 and 2/10; 3/7 and 6/14) give a zero numerator (either pattern) and denominator d1*d2.
Y6. Addresses 0 and 1 hold 0 and 1 after every run.

## Pass / fail
Exact match passes; failures are reported as failures; any change after seeing results is a new version.

## Scope
Not tested: the reciprocal 1/d in bits, z*d in bits, storing z, infinity and infinitesimal words, overflow behaviour, reduction by gcd (not wanted: many-to-one is intended).
