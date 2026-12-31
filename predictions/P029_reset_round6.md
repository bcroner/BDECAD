# P029: the practical predictor. Registered 2026-12-31 after round 5, before computing

Round 5 failed: fitted on the ledger alone, the kernel missed molecules the ledger lacks by 79.6 kJ/mol and ran high by 44.6 on average; molecules with a partner at a closed ladder level were worst (174).

No untouched data is left, so this is a practice-test (10-fold cross-validation) result, not a sealed one.

Guess: fitted on all exact ledger pairs plus the fresh Luo pairs (non-hydrogen), the round 2 kernel
- (i) has a 10-fold mean error of at most 60 kJ/mol;
- (ii) improves by at least 5 if every pair with a closed-level partner is instead given the median of the training pairs of that kind.
