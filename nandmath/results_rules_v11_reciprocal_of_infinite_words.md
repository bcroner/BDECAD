# Results: v11 reciprocal of infinite and infinitesimal words (2026-12-24)

Registration: rules_registered_v11_reciprocal_of_infinite_words.md (written before computing). Run id run_ybcpx2rykfhb7t88tth0kdj37k, seed 20261229, compute VM on the user's computer, body executed by the same C NAND loop as v10. No rule or test was changed after seeing results.

- L1 PASS: 330 cases, 0 mismatches (FAIL flag, x by value, y exact). Succeeded: 40 A=H, 40 A=e, 40 B=H, 40 B=e (all +-1 coefficients), 20 finite pass-through. FAILed as predicted: 40 other coefficients, 40 second-order correction, 30 both special, 30 special with x = 0, 10 finite (zero words and overflow).
- L2 PASS: recip(recip(w)) = w on 40 of 40 words (by value, exact y).
- L3 within prediction: RECIPX2 = 859,317 gates, 3,692 more than RECIPX (855,625); predicted 1,000 to 5,000.
- L4 PASS: addresses 0 and 1 intact in every run.
- L5 PASS: exact-fraction check of the finding; worst error was 0.25 of the allowed bound.

## Finding
The user's "keep the correction as a separate e term" cannot be done as stated: for 1/(alpha*H + beta*i) the correction is -(beta/alpha^2) e^2, second order, so an e term would be wrong by a factor H. Rule adopted instead: a special part with a finite nonzero other part FAILs. Decision open for the user: add an order field for e^2, or accept FAIL.

## Not done
The v10 instruction is unchanged. Its add/subtract take finite words only, so an infinite d never reaches RECIPX2 there. Reference model is mine. Integer coefficients only: 1/(2*H) = (1/2)*e still FAILs.
