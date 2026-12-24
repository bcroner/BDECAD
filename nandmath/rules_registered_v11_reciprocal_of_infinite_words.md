# Reciprocal of infinite and infinitesimal words (RECIPX2). Registered v11

Registered 2026-12-24, BEFORE any computation.

## Decisions taken from the user (2026-12-24)
- NAND polarity (a), "and always has been my intent": v = 1 - (mem[L] & mem[R]); pass only when both operand bits are 1; TRUE (1) = fail, jump to CB. This is what v1-v10 already implement; nothing changes.
- Integer coefficients only; use the law (c*e)(d*H) = c*d. No third field.
- 1/(1*H) is allowed as 1*e, so unit and integer-negative coefficients (+-1) work; every other coefficient FAILs for now.
- For a complex reciprocal of an infinite word: "try to keep the correction as a separate e term".

## Finding that changes the last decision (analytic, checked numerically in L5)
For w = alpha*H + beta*i (beta finite, nonzero): 1/w = (alpha*H - beta*i)/(alpha^2 H^2 + beta^2). Real part = (1/alpha) e + O(e^3). Imaginary part = -(beta/alpha^2) e^2 + O(e^4). So the correction is SECOND order (e^2), not e. A separate e term cannot hold it: storing it as 1*e would be wrong by a factor H. The same holds for w = alpha + beta*H*i (real part of 1/w is (alpha/beta^2) e^2). A correction of first order e arises only when both parts are order H, and then it is not a correction but an equal-order coefficient: 1/((alpha+beta i)H) = e (alpha - beta i)/(alpha^2+beta^2), integer only when alpha^2 + beta^2 = 1, i.e. when one part is zero.
RULE ADOPTED (my reading, flagged for the user): a special part with a finite NONZERO other part FAILS in reciprocal, with the reason "correction is second order". Nothing is silently dropped.

## Rules of RECIPX2 (input word a + b i, parts as v8/v9: x/y, y = 0 means x*H, y = 2^64-1 means x*e)
1. Both parts finite: the v9 RECIPX result and flag unchanged (a zero word FAILs here; the 1/0 rule of v10 lives in the instruction).
2. A special, B finite exact zero (x pattern +0 or -0, y finite): A must be +-1 times H or e (x pattern +1 or -1). Result: A' = same x, y swapped (H becomes e, e becomes H); B' = 0/1 (x +0, y = 1). Otherwise FAIL.
3. A finite exact zero, B special: B must be +-1. Result: A' = 0/1; B' = x negated (bitwise NOT), y swapped. (1/(beta*H*i) = -i*(1/beta)*e.) Otherwise FAIL.
4. Both special: FAIL. A special with B finite nonzero, or B special with A finite nonzero: FAIL (second-order correction). A special part with x = 0 (either pattern): FAIL.

## Predictions
L1. RECIPX2 as a NAND program equals the reference model (flag; x by value, y exact pattern) on 330 cases, 0 mismatches: 40 each of rules 2 (A = H and A = e) and 3 (B = H and B = e) with +-1 coefficients succeeding; 40 FAIL with other coefficients (+-2, +-3, +-5); 40 FAIL "correction" (+-1 special with finite nonzero other part); 30 both special; 30 special with x = 0; 30 both finite (pass-through, including zero words). Seed 20261229.
L2. Involution: recip(recip(w)) equals w on 40 words of rules 2 and 3 (w with the other part exactly 0/1), by value and exact y.
L3. Cost: extra gates over the 855,625 of RECIPX between 1,000 and 5,000 (reported).
L4. Address 0 and 1 intact in every run.
L5. Numeric check of the finding, exact Fractions: for H = 10^k (k = 3..9), alpha = +-1, beta = 1..5, Im(1/(alpha*H + beta*i)) * H^2 equals -beta/alpha^2 to relative error below 10^-(2k-2), and Re(1/w) * H equals 1/alpha to relative error below 10^-(2k-2).

## Scope
The v10 instruction is NOT changed: its sum and difference accept finite words only, so an infinite d never reaches RECIPX2 there. Making it reachable needs add/subtract of same-order special parts ((x1 +- x2)*H), not built. Higher orders (e^2) still FAIL. The reference model is mine.
