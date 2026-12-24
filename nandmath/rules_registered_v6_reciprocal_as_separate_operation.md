# Division as reciprocal word plus multiply. Registered v6

Registered 2026-12-23, BEFORE any computation. User decision: a/b is done as multiplication of a by the reciprocal of b in SEPARATE operations, rather than widening a and b to 128 bits each. My reading: (1) the v5 128-bit parts are NOT carried forward; the word stays 128 bits with the v4 layout (a-part: 32-bit one's complement numerator, 32-bit unsigned denominator; b-part likewise); (2) reciprocal is its own operation RECIP that writes a word to WRITE_BACK; (3) the multiply then takes that word as an operand. The v5 files stay as a record of the wider design (not committed yet, the user did not answer the commit question).

## RECIP (NAND program), input word b = p/q + (r/s)i, p and r one's complement 32-bit, q and s unsigned 32-bit nonzero
Exact reciprocal over a common denominator, no gcd reduction:
- U = |p|*s, V = |r|*q, QS = q*s, S = U^2 + V^2
- real part = sign(p) * (QS*U) / S ; imaginary part = -sign(r) * (QS*V) / S  (same denominator S in both parts)
Check: 1/(x+yi) = (x - yi)/(x^2+y^2) with x = U/(qs), y = V/(qs) gives these.
Output word: numerators one's complement 32-bit, both denominators = low 32 bits of S.
FAIL flag = 1 when S = 0 (reciprocal of zero), or S, QS*U or QS*V does not fit 31 bits (would not fit a 32-bit one's complement numerator or denominator field). Outputs are undefined when FAIL = 1.

Circuit by construction: |p|, |r| by XOR with the sign bit (2 x 32 XORs); U, V, QS by three 32x32->64 shift-and-add multipliers; U^2, V^2, QS*U, QS*V by four 64x64->128 multipliers; S by a 128-bit adder with carry-in 0; overflow flags by OR-reducing bits 31..127 of S, QS*U and QS*V; zero flag by OR-reducing bits 0..30 of S; output numerators by XOR with sign (imaginary sign = NOT sign(r)).

## Predictions
Z1. RECIP is exactly 213477 NAND instructions (256 + 32928 + 177920 + 1152 + 870 + 94 + 257).
Z2. On 60 random words with |p|, |r| <= 60 and 1 <= q, s <= 100 (all fit): FAIL = 0; the output numerators equal sign(p)*QS*U and -sign(r)*QS*V as values, denominators equal S, and b * w = 1 exactly (exact rational complex arithmetic). 0 errors.
Z3. FAIL flag equals the integer reference (S = 0, or S, QS*U, QS*V >= 2^31) on 100 mixed cases: 10 zero divisors (p = 0 and r = 0, either zero pattern), 30 random large words (|p|, |r| up to 2^31 - 1, q, s up to 2^32 - 1), 60 small. 0 mismatches.
Z4. For 60 random complex a (fractions) and the in-range b of Z2: a * w equals a / b exactly (exact rational arithmetic; the NAND complex multiply is NOT built here).
Z5. A real-only divisor (r = 0, p != 0) gives w with value q/p exactly (imaginary part value 0), 20 cases.
Z6. Addresses 0 and 1 hold 0 and 1 after every run.

## Scope
Not tested: complex multiply z*w in NAND (cross-multiplications of four fractions with different denominators), storing z, overflow handling inside MUL, infinity and infinitesimal words, integration with the sign-bit selector (the (-,-) pattern would call RECIP then MUL).
