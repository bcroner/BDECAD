# P025: is it the ladder order the kernel uses? Registered 2026-12-31 while the sealed scores were still being computed (none seen). DEV pairs only

Control: give each element another element's ladder position (20 random reassignments among the positions present, numpy default_rng(1)) and rerun the round 4 kernel's 10-fold error on DEV.

Prediction: every one of the 20 shuffled ladders has an error at least 20 kJ/mol above the real ladder's.

If it fails, the kernel's accuracy does not come from where atoms sit on the ladder.
