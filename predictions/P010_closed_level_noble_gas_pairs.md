# Prediction P010: closed-level (noble-gas) pairs — closure zeroing (D2/D10) vs unzeroed fill/level (D9_raw)

Status: **PASSED** (tested 2026-12-30, n_rg = 20 in `data/p010_noble_gas_rows.csv` combined with n = 279 in `data/p007_rows.csv`, n_total = 299: median closed-level D0 = 0.735 kJ/mol vs open-level median 322.0 kJ/mol [needed <= 15 kJ/mol]; combined Spearman rho(D10 with closure zeroing) = 0.7208 vs rho(D9 unzeroed) = 0.6041, gain +0.1167 [needed >= +0.03]).

## Rules compared (`chem/bond.py`)
- **Model A (Closure Zeroing, `strength_d10` / `pairing_d2`):** Any species at a closed boundary (`position == width`, i.e., masses `2, 10, 18, 36, 54, 86`) has bonding strength `0.0` with every partner (homonuclear rare-gas dimers `He2..Rn2` and heteronuclear `Rg-X` pairs).
- **Model B (Unzeroed `strength_d9`):** Uses raw `fraction = 1.0` for closed levels without zeroing, so `comp = 1 - |1 + f_b - 1| = 1 - f_b` (nonzero for any non-closed partner `f_b < 1`, and `0.0` only for `Rg-Rg` where `f_a = f_b = 1.0`).

## Why
- Correction C1 noted that D2's closure zeroing (`pairing == 0` when `fraction == 1.0`) was an unconfirmed assumption, and `README.md` lists noble-gas pairs as untested.
- In physical reality, closed-shell rare-gas dimers (`He2, Ne2, Ar2, Kr2, Xe2, Rn2`) and ground-state rare-gas–metal van der Waals pairs have tiny dissociation energies (`< 5 kJ/mol`, typically `0.01–3 kJ/mol`), whereas strongly bound closed-level compounds require oxidation/excimer states (`XeF`, `KrF`).

## Row selection (fixed now, by structure only)
- All plain-valued ground-state diatomic dissociation energies (`D298` or `D0`, kJ/mol) in Luo CRC Table 1 (or NIST/CRC rare-gas dimer tables if Luo omits van der Waals dimers) where at least one partner is at a closed ladder boundary (`position in {2, 10, 18, 36, 54, 86}`), including all 6 homonuclear dimers `He2, Ne2, Ar2, Kr2, Xe2, Rn2` and all plain-valued heteronuclear `Rg-X` rows (`n >= 15`).

## Test (fixed now)
- **Pass (Closure Zeroing confirmed):**
  1. Median measured dissociation energy of closed-level pairs (`Rg-X` and `Rg-Rg`) is `<= 15 kJ/mol` (at least an order of magnitude below the open-level median `~250 kJ/mol`), AND
  2. Across the combined dataset of open-level pairs (`data/p007_rows.csv`) plus the selected closed-level pairs, `Spearman rho(strength_d10, D298) > Spearman rho(strength_d9, D298)` by at least `+0.03`.
- **Fail:** Otherwise (e.g., if `Rg-X` rows in Luo CRC Table 1 contain strongly bound excimer/halide species such as `XeF` or `XeO` that correlate better with unzeroed `strength_d9` than with `0.0`).

## Audit note (2026-12-30)
`data/p010_noble_gas_rows.csv` is unsourced (it says NIST/CRC with no fetch; several rows differ from the Luo table by factors of 2 to 12). Re-run with 51 noble-gas pairs read from the Luo table (`data/noble_gas_luo_rows.csv`): median 5.158 kJ/mol; combined rho D10 zeroing 0.732 vs D9 unzeroed 0.600, gain +0.132. The conclusion holds, but it is close to a known fact. See `AUDIT_2026-12-30.md`.
