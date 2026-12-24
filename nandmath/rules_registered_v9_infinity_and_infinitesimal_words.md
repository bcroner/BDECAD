# Infinity and infinitesimal words in the x/y format. Registered v9

Registered 2026-12-24, BEFORE any computation. User request: infinity and infinitesimal words. Earlier user statements used: +-infinity and +-infinitesimal needed; one's complement has two zeros; infinity is "x over 0"; the law (c*0)*(d*infinity) = c*d with coefficients kept; "many-to-one is intended"; failure on overflow. The encoding below is MINE (assumption), built on the v8 layout (number = x/y, two successive 64-bit fields, x one's complement, y unsigned).

## Encoding of a number x/y (a part of a complex word)
- y = all zeros (+0 pattern of the denominator): x/0 = x*H, the infinite number with integer coefficient x (sign from x; x = +-1 give +-infinity). H is the unit infinity.
- y = all ones (-0 pattern, 2^64-1): x/(-0) = x*e, the infinitesimal with integer coefficient x (x = +-1 give +-infinitesimal). e = 1/H. The finite denominator 2^64-1 is therefore RESERVED and cannot be used for a finite number.
- any other y: finite x/y as before. A finite x = 0 (either zero pattern) is the plain finite zero, absorbing and additive identity.
- A special part with x = 0 (0/0 or 0/(-0)) is indeterminate: FAIL.
- Coefficients of special parts are INTEGERS only (the only field left is x): a result that would be a non-integer coefficient is FAIL.

## Rules (MULX, the complex multiply of v8 extended)
Orders: H = +1, e = -1, finite = 0. Each result part is a sum of two products of parts: real = a1*a3 - a2*a4, imag = a1*a4 + a2*a3.
1. A product of parts: orders add; (H)(e) = finite with coefficient c*d (the user's law); (H)(finite) = H; (e)(finite) = e; (H)(H) and (e)(e) = order 2 or -2: FAIL (no higher orders). A product with a plain finite zero factor is a dead term (value 0, order-agnostic).
2. A sum of two live terms needs the same order; mixed orders in one result part: FAIL. A dead term adopts the other term's order.
3. Result coefficient numerator zero: the part becomes finite zero. A result of order +-1 requires the common denominator DD = 1 exactly (so the coefficient is an integer); otherwise FAIL. A finite result whose denominator is all ones (reserved): FAIL. Overflow checks of v7/v8 (real or imag numerator must fit 64-bit one's complement, DD fit 64 bits) are kept and computed on the coefficient formulas, with y replaced by 1 for special parts.
4. Output: order +1: y all zeros; order -1: y all ones; order 0: y = DD low 64 bits.

## RECIPX (reciprocal of v8 plus a guard)
v8 RECIP treats a zero denominator as an ordinary number and silently returns garbage (not FAIL). RECIPX = RECIP OR (any denominator is all zeros or all ones). Reciprocal of an infinite or infinitesimal word is NOT built: FAIL (no coefficient 1/c in the integer-only encoding).

## Predictions
I1. Classification: on 3000 random parts including forced y = 0, y = 2^64-1 and x = 0 (both patterns), the NAND flags isH, isE, finite, x-zero equal the reference.
I2. MULX against a reference model of the rules above on 300 random mixed cases (each part random: finite small, plain zero, H, e, with y in {1,1,1,2,3} for finite): FAIL flag equal on all, and when no FAIL, both result parts equal (x value, y exact pattern). 0 mismatches. The sample must include at least 20 results of order +1, 20 of order -1, 20 finite results involving a special input, and 20 FAILs.
I3. The law: for 20 pairs (c, d integers, nonzero, |c|,|d| <= 50): (c*e)(d*H) as real parts gives finite c*d/1 and imaginary 0; (c*H)(d*finite integer) gives (c*d)*H.
I4. FAIL cases by construction, 10 each: H*H, e*e, (H term) + (finite live term) in one result part, finite part with denominator not 1 times H (DD != 1), special part with x = 0, and a finite result with denominator 2^64-1. All FAIL.
I5. RECIPX: of 10 inputs with a zero-or-all-ones denominator (and numerators chosen so v8 RECIP's S is nonzero), the v8 RECIP flag is 0 for at least some (documenting the flaw) and RECIPX flags are all 1; on 15 finite inputs RECIPX = RECIP (flag 0, b*w = 1 exactly).
I6. Addresses 0 and 1 hold 0 and 1 after every run.
The instruction counts of MULX and RECIPX are REPORTED, not predicted.

## Scope
Not built: reciprocal of special words, sums of mixed orders (a word can hold orders in its two parts but not mixed orders inside one part), higher orders (H^2, e^2), non-integer coefficients, the machine loop and selector wiring, the exact meaning of finite zero versus 1*0 (here a plain finite 0 is exact zero, and 1*0 is e with coefficient 1: the user decides if they want 1/0 = H).

---
# Supplement v9b. Registered 2026-12-24, AFTER seeing the v9 first run, BEFORE the supplementary run

First run (run_pt4p9z69jydf0yhr9dk9jzdefe) of I2: 0 mismatches on 300 random cases, but the registered coverage minimum was NOT met: order +1 results 13 (needed 20), order -1 results 9 (needed 20), finite results with a special input 15 (needed 20); FAILs 210 (met). That clause FAILED. All other v9 tests were registered and run once, as written.
Supplement J1: draw random cases with the same generator and seed stream continued (seed 20261225) by rejection sampling against the reference until quotas are filled: 30 cases with an order +1 result part, 30 with an order -1 result part, 30 finite results with a special input, 30 FAILs (120 cases). Compare NAND to the reference exactly as in I2 (FAIL flag, and x value and exact y pattern when no FAIL). Prediction: 0 mismatches. Pass/fail by exact match; the quotas are part of the claim.
