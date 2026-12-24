# Every number is x/y with two successive 64-bit fields. Registered v8

Registered 2026-12-24, BEFORE any computation. User rule: all numbers in the system are a quotient of two successive 64-bit numbers x and y, x/y. My reading: a number occupies 128 consecutive bits, x (64 bits, one's complement, top bit = sign, +0 = all zeros, -0 = all ones) then y (64 bits, unsigned, nonzero, not reduced). A complex number is two such numbers, a then b, so a complex word is 256 bits [my reading: "all numbers" includes the real and imaginary parts, not the 64-bit-field-per-part of v4/v6; 32/32 is dropped]. Equality is pattern equality over the 256 bits; many-to-one is kept; no gcd reduction. Overflow rule from the user: FAIL.

The sign bit read by the selector is the top bit of the a-numerator x. The selector and equality are the v3 programs on this layout (equality now over 256 bits); they are not re-tested here.

## RECIP (word b = p/q + (r/s)i, all fields 64-bit), same formulas as v6
U = |p|*s, V = |r|*q, QS = q*s, S = U^2 + V^2; real = sign(p)*QS*U / S; imag = -sign(r)*QS*V / S (both denominators = low 64 bits of S).
FAIL when S = 0, or S, QS*U, QS*V do not fit 63 bits (bits 63..255 not all zero).
Circuit: |p|, |r| by XOR with sign (2 x 64 XORs); U, V, QS by three 64x64->128 multipliers; U^2, V^2, QS*U, QS*V by four 128x128->256 multipliers; S by a 256-bit adder (carry-in 0); OR-reduction of bits 63..255 of S, QS*U and QS*V; zero test of S bits 0..62; output numerators by XOR with the sign (imaginary sign = NOT sign(r)).

## MUL (z = n1/d1 + (n2/d2)i times w = n3/d3 + (n4/d4)i, all fields 64-bit), same formulas as v7
real = (n1*n3*d2*d4 - n2*n4*d1*d3)/DD; imag = (n1*n4*d2*d3 + n2*n3*d1*d4)/DD; DD = d1*d2*d3*d4.
Circuit: |n1..n4| (4 x 64 XORs); four 64x64 magnitude products with sign XOR and 128 XORs each; four 64x64 denominator products d13, d24, d14, d23; DD = d13*d24 (128x128->256); T1 = n13*d24, T2 = n24*d13, T3 = n14*d23, T4 = n23*d14 by four signed-by-unsigned 128x128->256; real = T1 - T2 (SUB256), imag = T3 + T4 (two-pass ADD256).
FAIL when real or imag does not fit 64-bit one's complement (bits 63..255 not all equal to bit 255) or DD does not fit 64 bits (bits 64..255 not all zero).

## Predictions
W1. RECIP is exactly 854981 NAND instructions (512 + 133440 + 716288 + 2304 + 1734 + 190 + 513) and MUL exactly 1273165 (1024 + 179984 + 177920 + 179072 + 722432 + 4864 + 4608 + 3261).
W2. Complex-word round trip: encode a 256-bit word (a.x, a.y, b.x, b.y) and decode returns the same, 2000 random words; +0/-0 differ; 1/5 and 2/10 differ.
W3. MUL on 25 random in-range cases (|n| <= 2^14, 1 <= d <= 2^10): FAIL = 0, numerators and denominator equal the integer formulas, value equals the exact complex product. 0 errors.
W4. MUL FAIL flag equals the integer reference (|real num| or |imag num| >= 2^63, or DD >= 2^64) on 40 mixed cases, 15 of them large (|n| up to 2^63 - 1, d up to 2^64 - 1). 0 mismatches.
W5. MUL by special words, 8 cases each: w = 1/1 (identity, z unchanged in value), w = i (z*i = (-y) + x i), w = 1/5, w = 0 (either zero pattern, both parts zero in value). 0 errors.
W6. RECIP on 20 random in-range words (|p|,|r| <= 2^8, 1 <= q,s <= 2^10): FAIL 0, output numerators equal sign(p)*QS*U and -sign(r)*QS*V, denominators S, b*w = 1 exactly; FAIL flag equals the integer reference on 25 further mixed cases (5 zero divisors, 10 large). 0 errors / mismatches.
W7. Division chain RECIP then MUL on 8 cases (a: |n| <= 3, d <= 2; b: |p|,|r| <= 4, q,s <= 6, not both zero): both FAIL 0 and the result equals a/b exactly.
W8. Addresses 0 and 1 hold 0 and 1 after every run.

## Scope
Not tested: the machine loop with stored z, reading operand words by address, selector wiring, infinity and infinitesimal words, zero denominators in inputs (assumed nonzero), reduction.
