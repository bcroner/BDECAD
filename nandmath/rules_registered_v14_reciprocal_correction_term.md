# Reciprocal of an infinite word with a finite other part: the second-order correction term (v14). Registered

Registered 2026-12-24, BEFORE any computation. Builds on v13 (orders up to 4 in the denominator band). Scope is only the correction term; rational coefficients, reciprocals of coefficients other than +-1, and special-plus-finite-nonzero are NOT in this version (they need a design decision first).

## Maths, and a limit I am stating up front
For w = a H^k + b i with a = +-1 and b a nonzero finite integer:
  1/w = (a H^k - b i)/(H^2k + b^2) = a e^k - b e^2k i + (terms of order e^3k, e^4k ...).
A part holds one order only, so each part keeps its LEADING term: real part a e^k, imaginary part -b e^2k. The next real-part term (-a b^2 e^3k) is dropped. So the stored reciprocal is leading order in each part, not exact. Product check: (a e^k - b e^2k i)(a H^k + b i) = 1 + b^2 e^2k (exact algebra), so the stored reciprocal times w is 1 up to a relative error of order e^2k, not exactly 1. This is the same sense in which the v11 FAIL was avoided; it is a rule, not a theorem.
Symmetric case: w = b + a H^k i gives 1/w = (b/a^2) e^2k - (1/a) e^k i + ..., i.e. real part b e^2k (a = +-1), imaginary part -a e^k.

## Rules added to RECIPX2
Case C: part A special with order k in {+1,+2} (H or H^2), coefficient x = +-1, part B a finite integer: y = 1, x not a zero pattern, |value| < 2^62. Result: A' = (x_A, code of order -k); B' = (bitwise NOT of x_B, code of order -2k).
Case D: part B special with order k in {+1,+2}, coefficient +-1, part A a finite integer (y = 1, nonzero, |value| < 2^62). Result: A' = (x_A, code of order -2k); B' = (bitwise NOT of x_B, code of order -k).
Everything else for specials stays as v13: a special part with a finite nonzero part that is not an integer (y != 1) FAILs; coefficient other than +-1 FAILs; orders 3 or 4 on the special part FAIL (the second term would be order 6 or 8); orders -1..-4 (infinitesimal specials) with a finite nonzero other part FAIL; both parts special FAIL; the v11 cases (other part exact finite zero) are unchanged.
The multiply stage is unchanged.

## Predictions
P1 build: gate count between 2,440,077 and 2,470,000 (RECIPX2 grows by a few thousand gates).
P2 hand identities, expected values written by me from the formulas above (not from the reference model), 12 random integers each: C and D at k=1 and k=2 with a = +-1 and b random in [-1000,1000] \ {0} and also |b| near 2^62-1: 0 errors. Checked at the instruction level: L and R chosen so the selector is (-,-) and d = L - R is the word w (R = exact -0 in both parts; L = w with a negative-x special coefficient or negative b as needed so sL = sR = 1 requires L's real numerator negative; cases where that cannot be arranged are tested through the reciprocal unit directly and reported as such).
P3 FAIL set (each 15): order 3 special; order 4 special; coefficient 2; finite part with y != 1; b = 2^62 exactly; both parts special; special order -1 with finite nonzero b. Expected: all FAIL.
P4 regression against the v13 body, 300 random old-style instruction cases (specials at orders +-1..+-4, finite parts, zero parts, all selectors): identical FAIL flag and identical z' EXCEPT cases where the reciprocal branch input is case C or D, where v13 FAILs and v14 succeeds. PASS needs every difference to be in that class and 0 differences outside it.
P5 numeric check of the truncation: for k=1,2, a=+-1, b in {1,-1,3,-7,100}, with e = 1e-4 and H = 1/e as floating point complex numbers, the stored (leading-order) reciprocal differs from the true 1/w by at most 2 |b|^2 e^3k relative to ... absolute error <= 2 (1 + b^2) e^3k. PASS if all inside.
P6 machine: 30 random programs (6 instructions, operand pool of 12 words including case C/D words) 0 mismatches against the reference on the machine's own state; coverage target: at least 3 reciprocal successes of case C or D across the 30 programs, else reported as weak.
P7 constants intact at addresses 0 and 1 in every run.
