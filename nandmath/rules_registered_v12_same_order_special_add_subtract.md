# Same-order special add and subtract in the +/* instruction (v12). Registered

Registered 2026-12-24, BEFORE any computation. Builds on v10 (instruction) and v11 (RECIPX2). User request: build same-order special add/subtract. The e^2 question is a separate discussion (no encoding chosen yet; nothing here holds e^2).

## Rule per part (X, Y are the two operand parts of the sum; for L - R, Y is R with its numerator bitwise negated)
Kinds by denominator pattern: y = 0 is H, y = 2^64-1 is e, else finite. "Exact zero" = finite with x pattern +0 or -0.
1. finite + finite: unchanged (v5/v10 exact fraction sum with overflow, reserved-denominator checks).
2. H + H or e + e (same order): coefficients add as 64-bit one's complement integers (two passes). FAIL on coefficient overflow (equal sign bits, result sign bit differs). If the sum is a zero pattern (all zeros or all ones) the result is the FINITE exact zero: x = that pattern, y = 1. Otherwise result x = sum, y = the shared special denominator.
3. special + exact finite zero (either order of operands): result = the special part unchanged.
4. Everything else FAILs: H + e, special + finite nonzero, any special part with x = 0 (either pattern).
Instruction changes: the v10 rule "any special operand in sum or difference FAILs" is REMOVED (replaced by 1-4). The reciprocal branch now uses RECIPX2 (v11) in place of RECIPX; the 1/0 rule applies only when both parts of d are exact finite zero. Everything else as v10.

## Hand-checked identities (independent of my reference model)
H1. eq case: z = 3H + 0i, L = R = 2H + 0i gives z' = 5H real part (x 5, y 0), imaginary exact 0/1.
H2. eq case: z = 3H, L = R = -3H gives real part finite exact zero (value 0, y = 1).
H3. reciprocal branch: L = (-2)H, R = (-3)H (both a-numerators negative), imaginary parts 0/1 both, z = 5/1: d = +1H, 1/d = 1*e, z' real part (x 5, y 2^64-1), imaginary 0/1.
H4. H + e FAILs; 2H + finite 3/1 FAILs; (special with x = 0) FAILs. 2H + exact zero 0/1 gives 2H.
Each hand-check run as 10 variants with random integers where applicable, 0 errors.

## Predictions
N1. Build: instruction gate count reported; prediction between 2,400,000 and 2,480,000.
N2. Quota run of 150 cases against the updated reference (pattern-level, mine): 15 each of: add same-order H, add same-order e, add cancelling to zero, difference special in multiply branch, difference special in reciprocal branch (+-1 coefficient, success), difference cancelling to finite zero then 1/0 rule, mixed H+e FAIL, special + finite nonzero FAIL, special x=0 FAIL, coefficient overflow FAIL; plus 30 random from a special-rich word mix. 0 mismatches. Seed 20261230.
N3. Regression: the v10 case sets (K2-style quota 120, K3 20, K5 30 programs) re-run on the new body against the UPDATED reference: 0 mismatches; the 1/0 results of K3 unchanged.
N4. Machine: 30 random 6-instruction programs over pools rich in special words, 0 mismatches against the reference on the machine's own state.
N5. Addresses 0 and 1 intact in every run.

## Scope
Not built: e^2 or any higher order, rational coefficients on special parts, special + finite nonzero, reciprocal of non +-1 coefficients. Reference model is mine.
