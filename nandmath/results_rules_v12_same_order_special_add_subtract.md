# Results: v12 same-order special add/subtract in the +/* instruction (2026-12-24)

Registration: rules_registered_v12_same_order_special_add_subtract.md (written before computing). Run ids: build run_bp9v4twvsbyffwn1n8mp261r4m; hand checks and N2 run_4pqjcpnp44zkfrgzpytnc4x4c7; N3-N5 run_qqhtzv27jaqgfd71gxmwv19skp. Seeds 20261230 (hand checks, N2), 20261231 (N3, N4). Compute VM on the user's computer, same C NAND loop as v10/v11. No rule or test changed after seeing results.

- N1 within prediction: one straight-line body of 2,428,282 NAND instructions (predicted 2.40M to 2.48M): RECIPX core 855,625 + MULX 1,278,646 + 294,011 new (equality, selection, two part-adders with same-order special handling, RECIPX2 wrapper, 1/0 word, FAIL logic).
- Hand-checked identities PASS: 0 errors of 80 (H1 3H + 2H = 5H style sums, H2 cancellation to finite exact zero, H3 reciprocal branch with d = +1H giving z * 1e, H4 H + e FAIL, special + finite nonzero FAIL, special x = 0 FAIL, special + exact zero unchanged).
- N2 PASS: 180 cases (15 each of add H, add e, cancel to zero, difference in multiply branch, difference in reciprocal branch, difference cancelling to finite zero then 1/0 rule, mixed H+e FAIL, special + finite nonzero FAIL, special x = 0 FAIL, coefficient overflow FAIL; plus 30 random), 0 mismatches. (Registration said 150 cases plus 30 random: the ten categories at 15 each are those 150.)
- N3 PASS: regression of the v10-style case sets, 120 cases, 0 mismatches against the updated reference; the 1/0 re-run (K3) 0 errors of 20.
- N4 PASS: 30 random 6-instruction programs, 354 cycles, 0 mismatches. Weak coverage: special-rich pools failed early most of the time (252 special-part FAIL, 49 mixed-sign FAIL, 22 multiply FAIL, 21 reciprocal FAIL against only 5 add and 5 multiply successes), so the machine-level test says little about long successful runs.
- N5 PASS: addresses 0 and 1 intact in every run.

## Behavior changes versus v10
- Add/subtract of same-order special parts now succeed ((x1 +- x2) H or e); an exact cancellation gives a finite exact zero (y = 1), which then triggers the 1/0 rule in a reciprocal branch.
- v10's rule "any special operand to add/subtract FAILs" is replaced by the per-part rules; the v10 K4 expectation no longer holds for same-order special pairs.
- The reciprocal branch now uses RECIPX2, so an infinite or infinitesimal difference with a +-1 coefficient and an exactly zero other part is reachable in the instruction (hand-check H3).

## Caveats
Reference model is mine (pattern-level). Integer coefficients only; e^2 and higher orders FAIL; special + finite nonzero FAILs; H + e FAILs.
