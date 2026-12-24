# v15: order as a third field per part, rational coefficients at every order, larger order wins. Registered

Registered 2026-12-24, BEFORE any computation. User decisions this session: (1) a sum of different orders keeps the larger order and drops the smaller (H + 3 = H, e + 3 = 3, H + e = H); (2) rational coefficients through a third 64-bit field per part. Builds on v14's machine and replaces the v9-v14 band encoding. Delivered in stages with a test per stage; each stage's predictions are frozen here before it runs. The reference model is mine.

## Word format (replaces the band)
Complex word = 6 fields of 64 bits: a.x, a.y, a.o, b.x, b.y, b.o (384 bits). A part is (x / y) times E^o: x one's complement signed numerator, y unsigned denominator, o the order. E^o: o>0 is H^o (infinite), o=0 finite, o<0 is e^|o| (infinitesimal).
- y valid iff 1 <= y <= 2^64-2. y = 0 and y = 2^64-1 are reserved and FAIL in any operand (they are no longer infinity codes).
- o valid iff its upper 60 bits are zero and its low 4 bits, read as a two's complement number, lie in -4..4 (patterns 0..4 and 12..15). Anything else in an operand FAILs.
- Exact zero part: x is +0 or -0 (all zeros or all ones). Output canonical zero is x = 0, y = 1, o = 0. Operands that are zero still need valid y and o.
- Order comparison is by the signed order: H^4 > H^3 > H^2 > H > finite > e > e^2 > e^3 > e^4.

## Part addition (used for L, R difference, for add, and for combining product terms)
Both parts valid, else FAIL. If one part is exact zero the result is the other part (both zero: canonical zero). Else the part with the larger order wins unchanged and the other is dropped. Equal orders: rational sum (n1 y2 + n2 y1) / (y1 y2) at that order; FAIL if |numerator| >= 2^63 or the denominator product >= 2^64-1; a zero numerator gives canonical zero.

## Multiply (z by w)
Four terms: T1 = za wa, T2 = zb wb, T3 = za wb, T4 = zb wa. A term is zero if either numerator is zero, else numerator = x1 x2 (|.| < 2^63 else FAIL), denominator = y1 y2 (< 2^64-1 else FAIL), order = o1 + o2 (outside -4..4 FAIL). Overflow and order checks apply to every nonzero term even if it is then dropped. Result real = T1 - T2 and imag = T3 + T4 by the part addition rule above (so mixed orders keep the larger).

## Reciprocal of d = (a, b), both parts valid
- a and b both zero: real = +-1 at order +1 (sign taken from a's x pattern: +0 gives +1, -0 gives -1), y = 1; imag canonical zero. (v10 rule; always -H in the machine.)
- a zero, b not: real zero; imag = -(y_b / x_b) at order -o_b (sign moved to the numerator; the magnitude |x_b| becomes the denominator).
- b zero, a not: real = y_a / x_a at order -o_a; imag zero.
- both nonzero, o_a = o_b = k: the v10 reciprocal of the finite complex number a + b i (RECIPX core) on the coefficients, both result parts at order -k.
- both nonzero, o_a > o_b: real = y_a / x_a at order -o_a; imag = -(x_b y_a^2) / (y_b x_a^2) at order o_b - 2 o_a.
- both nonzero, o_a < o_b: imag = -(y_b / x_b) at order -o_b; real = (x_a y_b^2) / (y_a x_b^2) at order o_a - 2 o_b.
FAIL when a numerator reaches 2^63 or a denominator reaches 2^64-1 at any step, or a result order leaves -4..4. This is leading order in each part, not exact (the v14 limit), and it contains the v14 case C/D results.

## Instruction (unchanged outline)
384-bit equality L = R: z' = z + L (part addition of the parts). Else selector from sign bits of a_L and a_R numerators: (+,+) multiply by d = L - R (part addition with R negated by bitwise NOT of numerators); (-,-) multiply by the reciprocal of d; mixed FAIL. Fail sets bit 0 of the WB word and jumps to CB as before.

## Stages and predictions
Stage 1, part adder alone (this file's rules). P1.1 gate count between 300,000 and 900,000. P1.2 200 random pairs against my reference plus a quota (30 each): zero+x, equal order sum, cancellation to zero, larger wins both ways at all order pairs, overflow FAIL, invalid y, invalid o: 0 mismatches. P1.3 hand-expected: 3H + 2H = 5H, H + 3 = H, 3 + e = 3, e + e^2 = e, (1/2)H + (1/3)H = (5/6)H, 1/2 - 1/2 = canonical zero: 0 errors.
Stage 2, multiply. P2.1 gate count 0.4M to 1.5M. P2.2 300 cases vs reference, 0 mismatches; coverage: at least 60 successes with result order nonzero; hand-expected (1/2)H * (1/3)e = 1/6 finite, H*H = H^2, (3 + e i) times (2) = (6 + 2e i) kept as (6, order 0) real and (2e) imaginary parts.
Stage 3, reciprocal. P3.1 gate count 1.0M to 2.5M including the RECIPX core. P3.2 300 cases vs reference, 0 mismatches; hand-expected: 1/(2H) = (1/2) e; 1/(H + 5i) = e - 5 e^2 i (v14 result); 1/(1/2 H) = 2 e; 1/(3i) = -(1/3) i; the 1/0 rule.
Stage 4, full instruction. P4.1 gate count 2.0M to 4.5M. P4.2 400 instruction cases vs reference, 0 mismatches. P4.3 30 programs (6 instructions) 0 mismatches; coverage target at least 5 add, 5 multiply and 3 reciprocal successes else reported weak. P4.4 constants at addresses 0 and 1 intact in every run. P4.5 for old integer-coefficient words translated into the new format, the new instruction's results equal v14's results EXCEPT where v14 FAILed (mixed sums now succeed, rational reciprocals now succeed) and except the multiply overflow rule differences (per-term bound): any difference must lie in those classes.

## Supplement v15a (registered after seeing the Stage 1 first run, BEFORE the supplementary run)
Seen so far: P1.1 gate count 143,702 is BELOW the predicted 300,000 to 900,000 (prediction missed on the low side). P1.2: 307 cases, 0 mismatches, and P1.3: 7 hand checks, 0 errors. Coverage gap: the random magnitudes were up to 10^18, so only 6 of 30 equal-order sums and 18 of 30 cancellations succeeded (the rest overflowed by rule). Supplement S1b: 60 equal-order sums and 30 exact cancellations with numerators and denominators at most 10^6 in magnitude, every order from -4 to 4 (seed 20261251). PASS needs every one of the 90 to succeed (no overflow possible at that size) and 0 mismatches against the reference.
