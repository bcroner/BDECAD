# Orders H^1..H^4 and e^1..e^4 held in a reserved denominator band (v13). Registered

Registered 2026-12-24, BEFORE any computation. User decision: option 1 (reserved denominator band), four orders on each side. Builds on v12.

## Encoding (a part is still x/y, two 64-bit fields; x is the integer coefficient, one's complement)
y = 0           : H   (order +1)   (as before)
y = 2^64 - 1    : e   (order -1)   (as before)
y = 2^64 - 2    : e^2 (order -2)
y = 2^64 - 3    : e^3 (order -3)
y = 2^64 - 4    : e^4 (order -4)
y = 2^64 - 5    : H^2 (order +2)
y = 2^64 - 6    : H^3 (order +3)
y = 2^64 - 7    : H^4 (order +4)
Reserved band = {0} plus [2^64-7, 2^64-1]. y = 2^64-8 is an ordinary finite denominator. In the NAND circuits: band = (y bits 63..3 all ones) AND (y bits 2..0 not all zero), low three bits 7,6,5,4,3,2,1 mean orders -1,-2,-3,-4,+2,+3,+4. Consequence stated up front: a finite denominator in the band cannot be written, and any finite result whose denominator lands in the band FAILs.

## Rules (extending v9/v11/v12)
Multiply (MULX2): the four parts z_a, z_b, w_a, w_b with orders o_k (0 for finite). A special part with x = 0 FAILs. Real result terms (z_a w_a) and (z_b w_b), imaginary terms (z_a w_b) and (z_b w_a): a term is nonzero when both factors have x != 0; its order is the sum of the factor orders. Two nonzero terms of different order FAIL. The part's result order is that order (0 if no nonzero term). |result order| > 4 FAILs. Coefficient arithmetic as v9 (specials count as integers with denominator 1; overflow rules unchanged). If the coefficient is zero the result is a finite exact zero with y = DD. Else if order != 0 the coefficient must be an integer (DD = 1) and y = the code of the order; else y = DD, FAIL if DD low 64 bits are in the band.
Add/subtract (part rule): finite + finite as before but a denominator product in the band FAILs; same-order special + same-order special (equal y) adds coefficients (overflow FAIL, zero gives finite 0/1); special + finite exact zero unchanged; all else FAIL.
Reciprocal (RECIPX2): coefficient must be +-1 with the other part an exact finite zero; the result order is the negative (H^k becomes e^k and e^k becomes H^k); everything else as v11. The correction term of 1/(alpha*H + beta*i) (-(beta/alpha^2) e^2, v11 finding) is NOT yet produced: that FAIL rule is unchanged in this version.

## Hand-checked identities (independent of my reference model; each 10 variants with random integers)
(a) z = 2H, d = 1H gives 2 H^2 (x 2, y 2^64-5). (b) z = 2e, d = 1e gives 2 e^2 (y 2^64-2). (c) z = 2 H^2, d = 1e gives 2H (y 0). (d) z = 2H^4 times d = 1H FAILs; z = 2 e^4 times d = 1e FAILs. (e) reciprocal branch: d = +1 H^2 gives 1 e^2; z = 5 gives 5 e^2 (y 2^64-2). (f) z = 3 H^3 plus L = R = 2 H^3 gives 5 H^3; 3 H^3 plus 2 H^2 FAILs. (g) 2H times 3e = 6 finite (x 6, y 1). (h) z with real part H and imaginary part finite 1/1 times w = 1/1 + 1/1 i FAILs (terms of order 1 and 0 in one part). (i) z real part 1/2 times 1H FAILs (non-integer coefficient).

## Predictions
P1. Build: gate count reported; prediction between 2,428,282 and 2,460,000.
P2. The hand-checked identities: 0 errors.
P3. Quota run vs updated reference (mine), 20 each of: multiply success with result order 2..4 in absolute value; multiply FAIL from order > 4; reciprocal success over all eight orders; add success at orders 2..4; add FAIL from different orders; plus 50 random from a word mix using all eight orders. 0 mismatches. Seed 20261232.
P4. Regression: on 300 random old-style cases (specials only y = 0 or 2^64-1, plus finite), the new body and the v12 body (both still in memory) give identical FAIL flags and identical z' (x by value, y exact). 0 differences.
P5. Machine: 30 random 6-instruction programs over special-rich pools using all eight orders: 0 mismatches against the reference on the machine's own state.
P6. Addresses 0 and 1 intact in every run.

## Scope
Not built: the e^2 correction term of the reciprocal; rational coefficients; orders beyond +-4; the reference model is mine.

## Supplement v13b (registered 2026-12-24 after seeing the first P3 pass, BEFORE the supplementary run)
Disclosure of what was seen: hand identities 80/80 plus 27 reciprocal/other hand checks passed; the first P3 run had 0 mismatches over 150 cases, but the generator was flawed: the multiply-success cases put a negative coefficient into L half the time, which sets the selector sign (sL=1, sR=0), so 10 of 20 intended multiply successes were mixed-sign FAILs, and the 50 random cases all failed (0 successes). Counts as they stood: mulok 10 success / 10 fail; random 0 success / 50 fail.
Supplement S1 (P3b): 20 multiply successes with the multiplier d = L (R = zero) having positive coefficient (so selector (+,+)), result order 2..4 in absolute value, z coefficient any sign; PASS needs all 20 to succeed AND 0 mismatches. 50 random cases drawn so that selector is (+,+) or L=R and parts are all special-or-finite with matching orders; PASS needs at least 10 successes and 0 mismatches. Seed 20261233.
Then P4 (300 regression cases vs the v12 body: identical FAIL flag and identical z' when no fail), P5 (30 programs, 6 instructions each, machine harness on the new body), P6 (constants intact). Pass/fail as stated in P4-P6 above. Programs generator for P5: operand words drawn from a pool of 12 words with all eight orders, finite and zero words; z starts as a finite word; registered success target: at least 5 add and 5 multiply successes across the 30 programs, else reported as weak coverage.
