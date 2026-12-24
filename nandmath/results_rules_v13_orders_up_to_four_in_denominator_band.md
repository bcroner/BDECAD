# Results, v13 (orders H^1..H^4 and e^1..e^4 in a reserved denominator band)

Run 2026-12-24 on the linked computer's compute VM. Rules and predictions: rules_registered_v13_orders_up_to_four_in_denominator_band.md (with supplement v13b registered before the supplementary run). The reference model is mine, so a pass means the circuit matches the registered rules, not that the rules are the intended mathematics.

## Results against the registered predictions
- P1 build: 2,440,077 NANDs (RECIPX core 855,625 + MULX core 1,278,646 + 305,806 new). Predicted 2,428,282 to 2,460,000. PASS.
- P2 hand identities: 80 checks (multiply orders up to 2..4 and FAILs at order 5, add at same order, add FAIL at different orders, multiply 1/-1 order cancelling to order 0) 0 errors, plus 27 further checks (reciprocal branch at all eight orders, three each; 2H times 3e = 6; mixed-order part FAIL; non-integer coefficient times 1H FAIL) 0 errors. The hand identity list in the registration says reciprocal over d = +1 H^2; in the machine the reciprocal branch needs both selector signs 1, so d is always negative and I checked d = -1 H^k giving -1 e^k and z*w = -a e^k. PASS with that clarification.
- P3 quota run, first pass: 150 cases, 0 mismatches against the reference, but the generator was flawed (see v13b disclosure): half of the intended multiply successes were mixed-sign FAILs (negative coefficient in L), and the 50 random cases all failed. Coverage was therefore poor; that pass is not counted as evidence of the multiply or random categories.
- P3b supplement: 20 multiply successes with result order 2..4 in absolute value, 20 of 20 succeeded, 0 mismatches. 50 random cases (mul, add, finite mix), 45 succeeded, 0 mismatches. PASS.
- P4 regression against the v12 body on 300 old-style cases (specials only at orders +-1, finite, zero): registered prediction "0 differences" was NOT met: 8 differences. All 8 are the same class: a product of two order-1 (H*H) or two order -1 (e*e) terms, which v12 FAILed by rule and v13 now accepts with result order +-2. This follows from the new rules but my P4 text did not exclude it. The other 292 cases (38 successes overall) are identical in FAIL flag and in z'. Counted as FAIL for P4 as registered; the cause is a registration oversight, not a circuit error.
- P5 machine: 30 programs, 584 cycles, 0 mismatches on the machine's own state. Coverage target not met: only 2 add and 6 multiply and 1 reciprocal successes (target was at least 5 add and 5 multiply); 448 part FAILs, 89 mixed-sign FAILs, 33 reciprocal FAILs, 5 multiply FAILs. WEAK coverage.
- P6: addresses 0 and 1 intact in every run. PASS.

## Behavior changes versus v12
- H*H gives H^2, e*e gives e^2, H*e returns order 0 (finite). Orders beyond 4 FAIL.
- Finite denominators in the band (2^64-7 up to 2^64-1) can no longer be written; any finite result landing there FAILs.
- Reciprocal of a +-1 coefficient at any order swaps the order's sign.

## Not done
- The e^2 correction term of 1/(alpha H + beta i) is not produced (still FAIL); the encoding now has room for it, which is the next build.
- Rational coefficients on special parts, reciprocal of other coefficients, higher orders, special plus finite nonzero.
- Machine-level success coverage is thin; no long successful runs.
