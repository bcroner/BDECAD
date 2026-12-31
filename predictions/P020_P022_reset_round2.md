# Reset round 2 (P020 to P022). Registered 2026-12-31, after round 1 DEV results, before any round 2 computation and before SEALED was touched

## What round 1 DEV showed (n = 264 non-hydrogen pairs)
Rank correlation: D9 0.700, D10 0.732, NEST 0.501, DEPTH 0.718. P014 pass, P015 pass (overall margin only 0.033 against 0.03), P016 fail, P017 fail (but better than D10 on the 26 block-end pairs), P018 pass on only 6 hydrides.
D10's mean absolute error after a linear calibration is 99 kJ/mol. It over-predicts metal pairs with half-filled or nearly full inner blocks (Mn2, Fe2, Co2, Pd2, Cu and Ag pairs) and under-predicts CO, N2 and the oxides and alloys of early long-level species (Th, La, Hf, Ta).

## Guesses
- P020 (one term at a time): start from the constant; repeatedly add the single ladder-only pair feature that most lowers 10-fold cross-validated error on DEV (folds: numpy default_rng(0)); keep it only if the drop is at least 2 kJ/mol; at most 8 terms. Pass: SEALED error at least 10 kJ/mol below calibrated D10's.
- P021 (smooth function of position): kernel ridge with a symmetric product Gaussian kernel on per-species ladder features; width and ridge chosen by the same folds on DEV only. Pass: SEALED error <= the element table's.
- P022 (predicting elements never seen): for every element in at least 3 non-hydrogen pairs, fit on all pairs without it and predict the pairs with it (uses DEV and SEALED together, run once at the end). Pass: the best ladder-only model beats the element table by at least 10 kJ/mol.

Per-species features: level, fill f, pull f/level, block index, block fill, open capacity min(block position, block size - position), outer count (size of the first block if past it, plus block position), block-end flag. All come from the ladder widths alone.
