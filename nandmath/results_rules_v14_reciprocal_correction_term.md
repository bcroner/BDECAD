# Results, v14 (reciprocal correction term)

Run 2026-12-24 on the linked computer's compute VM. Rules and predictions: rules_registered_v14_reciprocal_correction_term.md. No rule or test changed after seeing results. The reference model is mine.

- P1 build: 2,443,559 NANDs (RECIPX core 855,625 + MULX core 1,278,646 + 309,288 new; v13 had 305,806 new, so the correction cases cost 3,482). Predicted 2,440,077 to 2,470,000. PASS.
- P2 hand-expected values (written from the formulas, not from the reference): 48 instruction-level checks (case C with alpha = -1 and case D with the real part a negative finite integer, k = 1 and 2, b including +-1 and +-(2^62-1)), then 40 more reaching alpha = +1 and a positive integer b by making d = L - R (L and R both carrying negative real numerators), 0 errors in 88.
- P3 FAIL set: 105 checks (order 3, order 4, coefficient 2, non-integer finite part, b = 2^62, both parts special, special at order -1 with finite b), all FAIL as predicted, 0 errors.
- P4 regression against the v13 body: 400 cases (300 random old-style plus 100 biased toward the reciprocal branch with special/finite pairs). 66 differences, all in the registered class (v13 FAIL, v14 success, d is case C or D); 0 outside the class; v14 against the reference: 0 mismatches. PASS.
- P5 numeric truncation check, floating point with e = 1e-4: the stored leading-order reciprocal differs from the true 1/w by at most 0.49998 of the bound 2(1+b^2)e^(3k) over 20 words in each of the two symmetric cases. PASS. This confirms only that the dropped terms are third order; it does not make the stored word exactly 1/w. Product of stored reciprocal and w is 1 + b^2 e^(2k) by algebra, not 1.
- P6 machine: 30 programs, 582 cycles, 0 mismatches. Coverage target NOT met: 1 case C/D reciprocal success (target 3); the programs mostly FAILed (407 part fails, 90 mixed-sign, 76 reciprocal fails). WEAK coverage. Instruction-level tests above carry the weight for C and D.
- P7 constants at addresses 0 and 1 intact in every run. PASS.

## Reading the outcome
The reciprocal of an infinite word with a finite integer other part is now defined at leading order in each part. Stored value: real a e^k, imaginary -b e^(2k) (case C), the mirror for case D. It is an approximation by rule: the next real-part term is dropped. Not done: infinitesimal specials with a finite part, coefficients other than +-1, non-integer b, orders 3 and 4, rational coefficients, special + finite nonzero.
