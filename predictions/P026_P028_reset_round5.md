# Reset round 5 (P026 to P028). Registered 2026-12-31 after the single SEALED scoring, before any round 5 computation

Where things stand: on SEALED the round 2 ladder kernel missed by 38.9 kJ/mol, the later refinements by 40.8 and 41.6 (P023, P024 failed), D10 by 85.4; the bar is 23.2 and was not met.
Backtrack: return to the round 2 kernel (width 1.0, ridge 0.03). SEALED is spent; the fresh test set from here on is every non-hydrogen pair in the Luo table that has no exact Huber and Herzberg value. (Those Luo values were seen in earlier sessions and helped shape D10; no model below is fitted on them.) Luo values are at 298 K, the ledger at 0 K, a few kJ/mol apart.

- P026 (does it travel?): the kernel fitted on all exact non-hydrogen ledger pairs predicts the fresh set with mean error at most 55 kJ/mol and at least 25 below the element table.
- P027 (a new idea for the model): one side gives what it holds beyond its last closed level (q), the other takes what it lacks to its next (w - q); the units shared are the larger of min(q_a, w_b - q_b) and min(q_b, w_a - q_a). The same with block position and block size. Pass: forward selection on DEV, with these terms added to the round 2 library, picks a units term and lowers the cross-validated error at least 5 below 84.9; and on the fresh set the selected formula misses by at least 10 less than calibrated D10.
- P028 (can data alone get there?): a learning curve of the round 2 kernel on all exact ledger pairs (30 random splits per size), fitted as a power law, reaches the bar only above 1,000 training pairs.
