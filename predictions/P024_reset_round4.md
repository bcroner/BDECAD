# P024: per-feature widths and a rule-based prior for the ladder kernel. Registered 2026-12-31 after round 3 DEV results (cross-validated error 42.5 kJ/mol), before round 4 computation and before SEALED was touched

Guesses, on DEV only:
e. Some ladder features matter more than others: one greedy pass over the 8 species features, scaling that feature's width by 0.5, 2 or 4 (a step is taken if the error drops by at least 0.5), then the ridge re-tuned over {0.003, 0.01, 0.03}. Adopted only if the total drop is at least 2 kJ/mol.
f. The hand rules carry something the kernel misses: fit the kernel to the residual of a calibrated rule (D10 or DEPTH) instead of the mean. Adopted only if the drop is at least 2 kJ/mol.

Pass (SEALED): the adopted model's mean absolute error is at least 2 kJ/mol below the round 3 kernel's. If nothing is adopted on DEV, the guess has already failed.

Headline number: the model picked on DEV (this round's if adopted, otherwise round 3's), not whichever model happens to do best on SEALED.
