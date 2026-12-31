# P023: sharpen the best smooth model. Registered 2026-12-31 after round 2 DEV results, before round 3 computation and before SEALED was touched

Round 2 DEV cross-validated mean absolute error (kJ/mol): constant 151.4, element table 104.3, D10 99.8, four selected ladder terms 84.9, ladder forest 71.6, ladder kernel 46.3 (width 1, ridge 0.03, which is the edge of the ridge grid).

Guesses, tried in this order on DEV only; each is kept only if it lowers the cross-validated error by at least 2 kJ/mol:
a. finer and lower grids: width {0.75, 1, 1.5}, ridge {0.003, 0.01, 0.03}
b. add single-species similarity to the pair kernel, weight {0.1, 0.3, 1}
c. exponential kernel in place of the Gaussian
d. average the best kernel with the ladder forest

Pass (SEALED): the final choice has mean absolute error at least 2 kJ/mol below the round 2 kernel. If nothing is kept on DEV, the guess has already failed.
