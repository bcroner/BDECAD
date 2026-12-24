# Complex multiply in NAND, fail on overflow. Registered v7

Registered 2026-12-23, BEFORE any computation. User decisions: fail on overflow; build the complex multiply. Word layout is v4/v6 (128 bits: a-part = 32-bit one's complement numerator + 32-bit unsigned denominator; b-part likewise). No gcd reduction.

## MUL (NAND program): z = (n1/d1) + (n2/d2)i times w = (n3/d3) + (n4/d4)i
Denominators of inputs are assumed nonzero (not checked here). Exact product over the common denominator DD = d1*d2*d3*d4:
- real = (n1*n3*d2*d4 - n2*n4*d1*d3) / DD
- imag = (n1*n4*d2*d3 + n2*n3*d1*d4) / DD
Circuit by construction: |n1..n4| by XOR with own sign (4 x 32 XORs); four 32x32 magnitude products n13, n24, n14, n23 with sign = XOR of signs (4 mults, 4 sign XORs, then 4 x 64 XORs to make the 64-bit one's complement products); denominator products d13 = d1*d3, d24 = d2*d4, d14 = d1*d4, d23 = d2*d3 (four 32x32 mults) and DD = d13*d24 (64x64 mult); T1 = n13*d24, T2 = n24*d13, T3 = n14*d23, T4 = n23*d14 (four signed-by-unsigned 64x64 -> 128 SMULU, as in v5); real = T1 - T2 by SUB128; imag = T3 + T4 by two-pass one's complement ADD128.
FAIL = 1 when the real or imaginary result does not fit a 32-bit one's complement numerator (bits 31..127 not all equal to the sign bit) or DD does not fit 32 bits (bits 32..127 not all zero). Outputs are undefined when FAIL = 1. The output denominators of both parts are the low 32 bits of DD.

## Predictions
V1. MUL is exactly 321197 NAND instructions (512 + 43904 + 16 + 1024 + 43904 + 44480 + 180992 + 2432 + 2304 + 1623 + 6).
V2. On 40 random in-range cases (|n| <= 100, 1 <= d <= 15): FAIL = 0, numerators equal the integer formulas above as values, denominator equals DD, and the value equals the exact complex product (rational arithmetic). 0 errors.
V3. FAIL flag equals the integer reference (|real num| or |imag num| >= 2^31, or DD >= 2^32) on 60 mixed cases, including 20 with large values (|n| up to 2^31 - 1, d up to 2^32 - 1) and 40 small. 0 mismatches.
V4. Multiplication by special words: w = 1/5 (u = 1/5, v = 0) scales z exactly; w = i (u = 0/1, v = 1/1) gives (-y) + x i exactly; w = 0 (either zero pattern) gives value 0 in both parts; 10 cases each, 0 errors.
V5. Division chain: for 12 random in-range cases (a: |n| <= 3, d <= 2; b: |p|,|r| <= 4, q,s <= 6, not both p and r zero), RECIP (the 213477-instruction program of v6) writes w, then MUL takes w; both FAIL flags are 0 and the result value equals a/b exactly.
V6. Addresses 0 and 1 hold 0 and 1 after every run.

## Scope
Not tested: storing z in memory as part of the machine loop, reading the operand words through addresses via the call-stack machine, infinity and infinitesimal words, and wiring MUL and RECIP to the sign-bit selector.
