# Prediction P011: rule D11 (half-shell multiple-bond capacity) on light p-block (C, N, O) and early d-block pairs

Status: **FAILED** (tested 2026-12-30: Subset A mid-p-block + open/early-d-block n = 167: Spearman rho(D11) = 0.3373 vs rho(D10) = 0.4393, diff -0.1020 [needed >= +0.04 and >= 0.65]; Full Pooled Benchmark n = 675: rho(D11) = 0.6461 vs rho(D10) = 0.6954, diff -0.0492 [needed >= +0.015]). Rule D10 remains the best-supported model.

## Motivation (Lessons N6, R3, R4)
- Lessons N6, R3, and R4 all noted that the largest remaining errors in `D9` / `D10` are **under-predictions** on pairs combining half-filled light p-block atoms (positions `6, 7, 8` = C, N, O in level 2; `14, 15, 16` = Si, P, S in level 3) with either each other (`CO 1076, N2 945, CN 754, NO 632, SiO 800 kJ/mol`) or early d-block atoms (`TiC, VC, ZrC, NbN, TaN, ThO, LaO`), where multiple bonds (`order = 2` or `3`) form.
- Pure ladder definition (zero element symbols, zero fitted parameters):
  - For any species with `effective_fill_d10 > 0`:
    - Let `dist_mid = |effective_fill_d10 - 0.5|` (distance from the half-filled midpoint of its active level or outer 6-slot sub-level).
    - Define the parameter-free **multiple-bond capacity factor** `mult_cap(m) = 1.0 + max(0.0, 1.0 - 2.0 * dist_mid)` (ranges smoothly from `1.0` at edges `eff_f -> 0 or 1` up to `2.0` at the half-filled midpoint `eff_f = 0.5`).
    - For a pair `(a, b)`, `pair_mult = sqrt(mult_cap(a) * mult_cap(b))` (geometric mean so both partners must have open mid-shell capacity to form strong multiple bonds, e.g., `C + O`, `N + N`, or `C + early d-block` where `d`-fill is near `0.2..0.4` and `C` is at `0.5`).
  - Rule `D11`: `strength_d11(a, b) = strength_d10(a, b) * pair_mult(a, b)`.

## Row selection (fixed now, by structure only)
- **Subset A (High-capacity p-block & early d-block pairs):** All non-hydrogen pairs `(a, b)` across the existing dataset (`data/luo_crc_diatomics_pos35.csv`, `data/p006_rows.csv`, `data/p007_rows.csv`, `n = 675` unique pairs) where at least one partner is in the mid-p-block (`position in {6, 7, 8, 14, 15, 16}`) AND the other partner has `0.15 <= effective_fill_d10 <= 0.75`.
- **Full Pooled Benchmark:** All `n = 675` unique non-hydrogen pairs pooled.

## Test (fixed now)
- **Pass:**
  1. On Subset A (mid-p-block + open/early-d-block pairs), `Spearman rho(D11, D298) >= Spearman rho(D10, D298) + 0.04` AND `rho(D11) >= 0.65`.
  2. On the Full Pooled Benchmark (`n = 675`), `Spearman rho(D11, D298) >= Spearman rho(D10, D298) + 0.015` (i.e., `>= 0.710`, improving over `D10`'s `0.6954` without degrading non-multiple-bonded pairs).
- **Fail:** Otherwise. Ties stay ties.
