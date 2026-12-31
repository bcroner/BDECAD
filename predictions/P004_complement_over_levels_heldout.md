# Prediction P004: rule D7 (complementary fills over level product) on held-out non-hydrogen diatomics

Status: **FAILED on the first condition** (tested 2026-12-30: Spearman rho(D7) = 0.332 on the 45 held-out molecules, needed 0.5; baseline level product 0.183, so D7 beat the baseline by 0.149, which met the second condition). In-sample on the 138 NBS rows, for reference only: D7 0.525, baseline 0.478.
Rule D7: strength ordering of A-B follows (1 - |fill_A + fill_B - 1|) / (level_A x level_B) (`chem/bond.py`, `strength_d7`). No fitted parameters.

## Disclosure
- D7 was chosen from an in-sample screen on the NBS data (`LESSONS.md`, N5 and its follow-up): complementary fills had rho +0.41 and the level product +0.48 on non-hydrogen pairs. D7 itself has not been evaluated on any data.
- The held-out values were printed (names and D298) once, when listing which archive molecules are absent from the NBS parse, before this was written. No rule was compared with them.
- Hydrogen pairs are not covered by D7 (hydrogen uses D5).

## Held-out set (fixed now)
45 non-hydrogen diatomics from the archived `diatomics_dipole_dissociation.csv` (D298, kJ/mol; Luo-derived, a different source from NBS) that are not in the 138-row NBS parse: CO, MgO, SiO, CS, PN, SO, NaF, SiS, NO, CN, NS, AlO, BeO, CF, FO, NaLi, SiN, SiF, CP, PO, MgS, BCl, ClO, SiCl, TiO, AsO, LiI, LiO, AlC, BeS, SiBr, GaO, GeO, SiSe, AsP, CSe, SeO, CBr, BrO, TeO, IO, ScO, VO, SbN, SbF.
Ladder position = atomic order (as everywhere in this repo).

## Test (fixed now)
- Pass: Spearman rho(D7, D298) >= 0.5 AND rho(D7) exceeds the baseline rho(1/(level_A x level_B)) by at least 0.05.
- Fail: otherwise. A pass on the first condition only is reported as "no better than levels alone".
- Ties stay ties.
