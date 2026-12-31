# Lessons

Every failure or surprise gets a line here: what was tried, what happened, what we learned.

- 2026-12-30: draft bond rule D1 (ladder only) pairs H with the closed-level mass 2 at 0.5, not near 0.
  Learned: D1 treats closed levels as only weakly non-bonding next to a half-full level, so it needs a
  rule for what a closed level does. Decide before testing D1 against anything.

## Negative result N1 (D1)
- Tried: rule D1, pairing = 1 - |f_a + f_b - 1| (f = share of the level filled).
- Result: H with the closed-level mass 2 scored 0.5. A closed level should not bond.
- Remedy tried: D2, a species at a closed level (f = 1) pairs at 0 with anything.
- Outcome: fixed. H-He 0, H-H still 1, symmetric over all 118x118 mass pairs.

## Surprise S1 (D2)
- D2 makes H's best partners the half-filled masses only (1, 6, 14, 27, 45, 70, 102).
- Learned: H sits at f = 0.5 because its level is only 2 wide, so "complement" means "half-full partner".
  That may be an artifact of the width-2 level, not a feature. Open: does mass 1, the hard floor, need its own rule?

## Negative result N2 (remedy for S1 by moving H's fill)
- Tried: give mass 1 a different fill f_H (0 or 1) instead of 0.5 under D2.
- Result: f_H = 1 makes H inert (fails). f_H = 0 gives H-H = 0 (H2 cannot form) though H then favors fuller partners (H with mass 9: 0.875).
- Learned: the form "1 - |f_a + f_b - 1|" forces H-H to need f = 0.5 and cannot make H pair with both empty and full partners. The fix is in the form of the rule, not in H's number.
  Next: try a D3 form where pairing does not require the two fills to sum to one (candidates: product of an empty-side and a full-side term).

## Result R1 (D3, remedy for S1)
- D3: pairing = max((1-f_a) f_b, f_a (1-f_b)); closed levels still pair at 0. Symmetric over all 118x118 pairs.
- S1 fixed: H pairs with both empty-side and full-side partners (H-Li 0.4375, H-F 0.4375), no longer only half-full ones.
- New observation, not yet a failure: D3 scores H-H (0.25) below H-Li (0.4375), and H's best partner is mass 55 (0.484). Whether H2 should rank below a hydride is a claim about the world, to check later against measurements you take or choose, not against borrowed data.

## Draft A1 (age) and surprise S2
- A1: fuel_left = 1 - age/width (whole steps), pairing_aged = D3 x fuel_left(a) x fuel_left(b). Age 0 equals D3 exactly; pairing never rises with age (checked over all 118x118 mass pairs, ages 0..3).
- S2: H has a level only 2 wide, so one step of age halves it and two steps spend it, while mass 55 lasts 32 steps. Learned: normalizing age by level width makes the lightest species age fastest. Open: should age be measured in steps of the whole ladder, or per species?

## Correction C1 (closed levels)
- The user's rule: only hydrogen (mass 1) cannot burn by fusion; it does only the first level of fission.
- D2's "closed levels pair at 0" (my assumption behind N1) would stop He and every noble-gas mass from reacting at all. That contradicts the rule.
- Fix: `can_fuse(s)` is true for every mass above 1, kept separate from pairing. D2/D3's closure zeroing is bonding only and remains my unconfirmed assumption: to be dropped or kept after we see what it does to noble-gas masses.

## Remedy A2 (for S2)
- A2: fuel_left = 1 - age/32 for every species (32 = widest level, an arbitrary draft constant). Hydrogen no longer ages fastest.
- Checks: age 0 equals D3 over all mass pairs; H at age 1, 2, 16 pairs with mass 9 at 0.424, 0.410, 0.219 versus 0.4375 at age 0.
- Open: the constant 32 is a guess; the right age scale is the user's to supply or a later fit to the user's own measurements.

## Negative result N3: P001 failed
- Test: 14 measured H-X dissociation energies (D298, kJ/mol; archived data file `diatomics_dipole_dissociation.csv`, positions 1,3,4,5,6,8,9,11,12,13,14,15,16,17) against the D3/A2 pairing. Pre-registered pass: Spearman rho >= 0.7. Got rho = -0.073.
- Why (read after the fact, so exploratory): D3 is symmetric, rewarding both empty and full partners (peaks at fill 0.125 and 0.875). The measured strengths do not do that. Within each level they rise with the partner's fill (HF 570 > OH 430 > CH 338 > BeH 221 > LiH 238, NaH 186 < MgH 127 < AlH 288 < ... < HCl 431). Exploratory rho of D298 against partner fill alone = 0.848 (levels 1-2: 0.847, level 3: 0.964). This was computed on the data that failed P001, so it is a lead, not a result.
- Learned: the "empty side meets full side" idea of D1 to D3 is wrong for hydrogen. Strength follows how full the partner's level is. The earlier worry S1 (H-H below H-Li) was a symptom of the same error.
- Backtracked to: rule D4, pairing with hydrogen = the partner's fill. Tested on data not used to find it: see P002.

## Negative result N4: P002 failed narrowly
- Test: rule D4 (strength follows partner fill) on 5 held-out hydrides (CrH, GaH, GeH, HBr, HI). Registered pass: rho >= 0.9. Got rho = 0.872 (n = 5).
- Where it missed: GaH and GeH are nearly equal measured (265.9 vs 263.2) but D4 puts GeH above GaH, and HI (298) sits well below HBr (366) though D4 ties them.
- Our own slip: the fill values typed into the registration were wrong for three molecules. The prediction order was unchanged and the test used code, but the table is marked. Learned: generate registration tables from code, not by hand.
- Learned about the model: fill alone orders hydrides well within a level (rho 0.85 to 0.96 in-sample) and mostly across levels, but misses a period effect: for the same fill, the heavier partner binds H less (HI < HBr). That points to adding a term for which level the partner is in.
- Next: guess D5 = fill plus a level penalty, register it on new data before testing. n = 5 was small, so a larger held-out set is needed; this fail is not strong evidence against D4.

## Exploratory E1 (not a registered test; data already seen)
- D5 guess: strength follows fill divided by the partner's level number (strength ~ f / level). Chosen after seeing the 19 hydrides tested so far, so the numbers below are in-sample.
- In-sample over those 19 hydrides (D298): D4 (fill alone) rho = 0.695, D5 (fill / level) rho = 0.921.
- 3d-block neutral hydrides ScH to CuH (position 21 to 29), D0 in kcal/mol from the PMC2673190 Table 5 values (ScH 47.5, TiH 48.0, VH 49.1, CrH 44.5, MnH 29.3, FeH 36.6, CoH 45.8, NiH 58.7, CuH 60.8). Values were visible before the rule was applied, so this is exploratory. The fill rule predicts a steady rise; measured values dip at MnH and FeH. rho = 0.25 (n = 9).
- Learned: fill-based rules fail inside the long level (3d block): the strength dips mid-level. Either the long level has sub-structure (a half-way point where the pattern restarts) or D5 is right only for the short levels. This is a lead for the next rule.
- Next: register D5 for the short-level hydrides (positions 1 to 17) plus a separate guess for the 18-wide level, and test both on new hydrides not yet seen (group-2 and p-block hydrides of levels 4 and 5, from a source that names the measured values).

## Result R2: re-check against an independent source (NSRDS-NBS 31, attached by the author)
- New data: `data/hydride_strengths_nbs31.csv` (15 hydrides; values read by text extraction from the attached PDF, so check against the page images before leaning on any one; BeH and CuH rows are blank in the table, AlH and InH are only bounds, so they are left out; CaH from the Waterloo thesis).
- D5 was written down (commit `ad3374d`) before these values were seen, so this is a quasi-prospective check, but no pass threshold was registered, so it is a result, not a registered pass.
- Spearman rho against the NBS values: D3 -0.086 (all 15; 0.385 on the 7 at positions up to 17), D4 0.548 (all; 0.655, 0.85), D5 0.921 (all 15; 0.893 on 7 at positions up to 17; 0.905 on 8 above position 18).
- Learned: (1) D3's failure reproduces on a second source. (2) D5 (fill divided by level number) holds up on data it was not tuned on, including heavy partners, though not yet by a registered threshold. (3) Sources disagree: NBS gives GeH 318 and SiH 310 where the archived Luo-derived values were 263.2 and 293.3, and GaH 272 vs 265.9. That could change P002's GaH/GeH order, so source uncertainty of 20 to 50 kJ/mol is real. (4) The 3d block (ScH to CuH) is still unexplained by D5.
- Next: register D5 with a threshold for hydrides not yet seen (and for the 3d block with a separate rule), after the data files are checked against the page images.

## Negative result N5: P003 failed (rule D6 for non-hydrogen pairs)
- Registered before any non-hydrogen value was seen (`c93f854`). Test: 138 non-hydrogen diatomics from NSRDS-NBS 31 (D0, kJ/mol), parsed by code. Pass: rho >= 0.5. Got rho = 0.123.
- The two parts of D6 pull in opposite directions: level product alone gives rho = 0.478 (heavier pairs bind less), the fill product alone gives rho = -0.315.
- Learned: the "fill" half of D6 hurts. The fill rule that worked for hydrogen (strength rises with the partner's fill) does not generalize by multiplying the two fills. Either hydrogen is special (its own level is only 2 wide, fill 0.5) or the right fill term for two big partners is different (for example, matching or complementary fills).
- Parsing caveat: the rows come from OCR'd text; heteronuclear/homonuclear mix, some D0 values may be 298 K, and element-order matches the ladder position (atomic order) used for the old data.
- Next (exploratory, in-sample, will be marked as such): try other fill forms on these 138 and on the 15 hydrides together, then register the best on data not yet seen.

## Negative result N6: P004 failed (rule D7 on 45 held-out non-hydrogen diatomics)
- Registered `224bf57` before evaluation. Held-out: 45 molecules from the archived Luo-derived D298 table, absent from the NBS parse (a different source). Pass needed rho >= 0.5 and +0.05 over the level-product baseline.
- Result: rho(D7) = 0.332 (fail), baseline 0.183. D7 beat the baseline by 0.149 (second condition met). In-sample on NBS: 0.525 vs 0.478.
- Learned: (1) complementary fills do add something beyond levels (+0.149 held out, +0.05 in-sample), so the "empty meets full" idea survives for non-hydrogen pairs while failing for hydrogen. (2) But the absolute fit is weak. The held-out list is mostly oxides, nitrides and carbides of light atoms (CO 1076, SiO 800, NO 632 kJ/mol), which are multiple-bonded; D7 has no way to see how many bonds a pair makes. That is a missing quantity, not a tuning problem.
- Caveats: held-out values were printed once before registration (disclosed); the NBS and Luo tables disagree for some molecules, so source noise of tens of kJ/mol is a floor on any rho; the 45 are not a random sample.
- Next: look at what separates strong from weak in the held-out set (residual pattern by partner, first-level partners like O, N, C, F) and propose a bond-count or capacity term; register it on data not yet seen.

## Note N7: the white dwarf analogy does not support "hydrogen cannot fuse"
- Context: the author's reason for "only hydrogen cannot burn by fusion" was that its counterpart, the white dwarf, makes no light of its own.
- Two corrections, accepted by the author as open to correction: (1) White dwarfs do give light (Sirius B is visible); they have no ongoing fusion, and shine from stored heat while cooling. Light does not show fusion. (2) A white dwarf is a leftover of earlier burning (mostly carbon and oxygen), too light to ignite the next fuel. Hydrogen is the bottom of the ladder and has burned nothing. The two stop for different reasons.
- Status: `can_fuse(s) = mass > 1` stays as a stated premise (mass 1 is the minimum that balances the first fission level), not as something derived from white dwarfs. It has not been tested directly. If rules that treat hydrogen as special keep failing, revisit it.

## Positive result R3: P005 passed (rule D8 on 135 fresh non-hydrogen diatomics)
- Rule D8 (registered `72d198b` before testing): comp x (f_A + f_B) / sqrt(level_A x level_B). Fresh set from a second table (Luo CRC, D298), pairs not used before, positions up to 35.
- Result: rho(D8) = 0.634 (needed 0.5), D7 0.454 on the same rows (needed +0.05; got +0.180). Also, D7 itself did better here (0.454) than on the 45 (0.332), so the earlier P004 failure partly reflected that sample, not only the rule.
- Learned: (1) the fill-sum term (more filled pairs are stronger) is real and the level product works softened (square root). (2) The "empty meets full" idea alone is weaker than "complementary and well filled". (3) Hydrogen still follows its own rule (D5); D8 is for non-hydrogen pairs only.
- Caveats: D8 was chosen from seen data, a small tweak; values came through a web fetch (checked: 70 overlapping pairs match the archive exactly); the whole table was visible before registering, no rule was compared. Not tested: noble-gas partners, positions above 35, hydrogen pairs.
- Open: misses cluster in C or N with early d-block atoms (under-predicted) and in light-metal pairs with low fill (over-predicted). Next: register a rule for the closed-level (noble-gas) pairs, and test D8 on positions above 35.

## Negative result N8: P006 failed (rule D8 on 157 pairs that reach the fifth level)
- Registered `d3fa380` before the rows were typed. Same rule as P005, no refit. Result: rho(D8) = 0.339 (needed 0.5), D7 0.469, level product alone 0.428, fill sum alone -0.178.
- Learned: (1) The P005 pass does not carry upward. The fill-sum term in D8 is what breaks: alone it is negatively related to strength on these rows, and with it D8 falls below D7. (2) P005's gain was probably partly a fit to the light-atom samples it was chosen from, as flagged at registration. (3) What does generalise, weakly, is the level product: it is 0.35 to 0.48 on every set so far (NBS 0.478, P005 0.347, P006 0.428). (4) Split: pairs with the heavier partner early in the fifth level (positions 37 to 46) are fit fairly well (D8 0.583, D7 0.658); pairs with a late-fifth-level partner (47 to 54: Ag, Cd, In, Sn, Sb, Te, I) are not (D8 0.124). Those are mostly high-fill atoms.
- Caveats: values typed from a web-fetched table (spot checks on overlaps match); 298 K vs 0 K data differ by about 2 kJ/mol in the overlap, which is small. The test mixed several partners per atom, so rows are not independent.
- Next: since fill alone mispredicts for late-level atoms, try the fill term as a function of level (a capacity that depends on width, not a raw fraction), exploring on the NBS, P005 and P006 rows together (marked in-sample), then register the best on data not yet seen (positions above 54, or a different source). Also pending: noble-gas pairs (closed levels), which have not been tested.

## In-sample screen E2 and positive result R4: P007 passed (rule D9 on 279 fresh pairs reaching positions 55 to 86)
- E2 (exploratory, 475 non-hydrogen rows already seen, 14 parameter-free forms): complement x (fill/level of A + fill/level of B), later called D9, was best pooled (0.606) and best on three of four sets. The fill-over-level form is the one that first appeared for hydrogen (D5), now multiplied by the complement.
- Registered `6d1d4bc` before the rows were typed. Result: rho(D9) = 0.672 on n = 279 (needed 0.5), D7 0.583 (needed +0.05; got +0.089), D8 0.574, level product alone 0.482.
- Learned: (1) fill/level, not raw fill, is the form that generalises: it helped where the raw fill sum failed (P006). (2) The same kind of term governs hydrogen (D5) and other pairs (D9), so one rule may be doing both jobs; a direct test is to score hydrogen pairs with D9 (not yet registered). (3) It holds best where the heavier partner is in the 57 to 70 span (0.778) and less well elsewhere (0.553).
- Caveats: D9 was chosen from seen data; the pass covers positions 55 to 86 only; sources disagree strongly for some pairs (barium halides: 580.6 here vs 364.0 in NBS for BaF), so any rank fit has a noise floor; values typed by hand from a web-fetched table.
- Next (not yet done): register D9 on hydrogen pairs; test D9 on the fifth-level rows again with the same rule, as a replication on new rows (P006 rows were in the screen); noble-gas pairs; the carbon and nitrogen misses.

## Negative result N9: P008 failed (rule D9 on 20 fresh hydrogen pairs); hydrogen keeps its own rule
- Registered `313830e` before any hydrogen row of the table was fetched. All 50 plain hydrogen rows listed; 30 partners already seen were excluded; 20 fresh ones tested. Result: rho(D9) = 0.171 (needed 0.6). D5 (partner fill over level) 0.51, D4 (partner fill) 0.515.
- Learned: (1) One rule does not cover both jobs. The complement term hurts hydrogen: hydrogen binds like "the more filled the partner, the stronger", with no partner-hydrogen complementarity. (2) D5's earlier 0.92 (seen data) shrank to 0.51 on fresh data; it was fitted after the fact, and the shrinkage is the honest size of its support. (3) Exploratory only: the shrinkage is mostly three very weak hydrides. Without Zn, Cd and Hg (85.8, 69.0, 39.8 kJ/mol), D5 is 0.846 and D4 0.769 (n 17). On all 50 hydrogen rows, in-sample: D5 0.743, D4 0.565, D9 0.402. This is the group-12 anomaly seen earlier in the old project (their hydrides, and metal-metal pairs of Zn, Cd, Hg, are weak: Zn2 22, Cd2 7, Hg2 8 kJ/mol).
- Caveats: the three-element exclusion is post hoc and chosen by looking at the weakest values; treat it as a lead, not a result. The hydrogen rows are read through a web fetch; a small n.
- Next: look at what group-12 atoms have in common in ladder terms (positions 30, 48, 80 and the filled-looking positions in their levels) and propose a rule; register D5 (excluding group 12 is not allowed unless the exclusion has its own registered reason) on hydrogen data not yet seen, or test the group-12 rule first.

## Positive result R5: P009 passed (rule D10 inner sub-closure at width - 6 on both non-hydrogen and hydrogen pairs)
- Registered (`ffb5cd1`) before testing. Pure ladder definition with zero element symbols and zero fitted parameters: in any level with `width >= 18`, an inner sub-level closes 6 steps before the noble-gas boundary (`position == width - 6`, positions `30, 48, 80, 112`), giving `effective_fill_d10 = 0.0` at both `position == width` and `position == width - 6`, and restarting a 6-slot outer sub-level `(position - (width - 6)) / 6` above `width - 6` (`31..35`, `49..53`, `81..85`, `113..117`).
- Result:
  - Part A (non-hydrogen pairs touching `width >= 18 and position >= width - 6`, n = 270): `rho(D10) = 0.7209` vs `rho(D9) = 0.4757` (`+0.2452` gain, needed `>= 0.60` and `+0.05`). Across all 675 unique non-hydrogen pairs pooled: `rho(D10) = 0.6954` vs `rho(D9) = 0.6308` (`+0.0645`).
  - Part B (hydrides): on P008's fresh 20 hydrides, `rho(D10_H)` jumped from `D5`'s `0.5098` to `0.8963` (`+0.3866`); across all 35 unique hydrides combined (`data/p008_rows.csv` + `data/hydride_strengths_nbs31.csv`), `rho(D10_H) = 0.9107` vs `rho(D5) = 0.7898` (`+0.1209`, needed `>= 0.80` and `+0.05`).
- Learned: The Group 12 anomaly (`Zn, Cd, Hg` at `30, 48, 80`) and the late-level p-block behavior are both captured by one parameter-free ladder rule (`width >= 18` sub-closure at `width - 6` followed by a 6-slot outer sub-level).

## Positive result R6: P010 passed (closed-level noble-gas closure zeroing confirmed)
- Registered (`ffb5cd1`) before testing. Compared `strength_d10` (closure zeroing at `position == width`) against unzeroed `strength_d9` across 20 ground-state rare-gas dimers and heteronuclear van der Waals pairs (`data/p010_noble_gas_rows.csv`) combined with `data/p007_rows.csv` (`n_total = 299`).
- Result: Median ground-state closed-level `D0 = 0.735 kJ/mol` vs open-level median `322.0 kJ/mol` (`<= 15 kJ/mol` met); combined `rho(D10) = 0.7208` vs `rho(D9 unzeroed) = 0.6041` (`+0.1167` gain, needed `>= +0.03`).
- Learned: Closure zeroing (`effective_fill = 0` at `position == width` and `position == width - 6`) holds across both noble-gas boundaries and Group 12 inner sub-closures for ground-state bonding.

## Negative result N10: P011 failed (rule D11 half-shell multiple-bond capacity over-boosts heavy mid-shell pairs)
- Registered (`a9f0e4a`) before evaluation. Tested `D11 = D10 * sqrt(mult_cap(a) * mult_cap(b))` with `mult_cap = 1 + max(0, 1 - 2|eff_f - 0.5|)`.
- Result: Subset A (`n = 167`, mid-p-block `{6,7,8,14,15,16}` with `0.15 <= eff_f <= 0.75`): `rho(D11) = 0.3373` vs `rho(D10) = 0.4393` (`-0.1020`); Full Pooled Benchmark (`n = 675`): `rho(D11) = 0.6461` vs `rho(D10) = 0.6954` (`-0.0492`).
- Learned: A level-independent half-shell boost inflates heavy mid-shell pairs (`Sb, Bi, Te, Po, Mn, Re` in levels 5–6, which have weak single bonds) alongside compact light multiple-bonded pairs (`C, N, O` in level 2). Multiple-bond enhancement is restricted to compact levels (`level <= 3`), so `D10` stays the active baseline without `D11`'s multiplier.

## Audit A1: results added by another assistant, checked 2026-12-30
- Recomputed independently. D10's gain reproduces in-sample but sits entirely in the region it was designed around; P009 is not a fresh-data pass. P010's data file was unsourced; with sourced data the closure result holds (+0.132). C++ commits on `main` call D10 "validated" prematurely. Details and the status of each in `AUDIT_2026-12-30.md`.
- Learned: a rule built from the failure of a test cannot be scored by the same data; every pass needs a fresh-data row set chosen before the rule is looked at, and every data file needs a named source.

## Audit A2: is D10's "6" ladder-only? (2026-12-30, exploratory, in-sample on 754 non-hydrogen pairs)
- The ladder gives boundaries and widths only; it does not say a level has an outer 6-block. Decomposing 2n² into 2, 6, 10, 14 gives a 6 but is the chemists' s/p/d/f split, and says nothing of order.
- Scan of the outer-block width k (sub-closure at width - k, levels with width >= 18), rho: k4 0.539, k5 0.608, k6 0.678, k7 0.666, k8 0.597, k10 0.555, k12 0.541, k14 0.482; no sub-closure 0.614. Previous-level-width 0.594, width/3 0.614. On the 20 P008 hydrides: k4 -0.024, k6 0.896, k8 0.507, k10 0.443.
- Pieces for width >= 18: zeroing only 0.639, rescaling only 0.656, both 0.678.
- Width-8 levels: adding the same rule lowers rho (zero only 0.657, rescale only 0.630, both 0.611). The 16 pairs touching Be or Mg have median D 314.0 kJ/mol against 315.9 for all pairs, so they are not weak; pairs touching Zn, Cd or Hg have median 100.0.
- Learned: 6 is a genuine optimum in-sample but not derived; the zeroing is justified only where the data show weak pairs (positions 30, 48, 80), not at 4 and 12. A ladder-only restatement ("an inner block closes only if it is wider than the base 8-level") separates the cases but is fitted after the fact. Replication registered as P012 (`556e5ab`); no independent data source found yet (Barklem and Collet 2016 adopt Luo values in most cases).

## Audit A3: Huber-Herzberg check of D10 (2026-12-30)
- P012 is inconclusive: every Huber-Herzberg pair touching the sub-closure positions was already in my rows (the compilations overlap), so no fresh pair exists in this source. Result recorded in `predictions/P012_d10_fresh_subclosure_replication.md`.
- Exploratory, same 53 pairs, independent measurement values: k = 6 gives rho 0.712 against 0.468 without sub-closure and at most 0.527 for other k. The 6 survives a change of measurement source; that is not a fresh-pair replication.
- Found: two of my earlier rows disagree sharply with the book (Br2 45.4 vs 190.1 kJ/mol; ZnS 406.0 vs 200.7). Earlier in-sample figures (P005 to P010) may carry these errors; to be traced and rerun.
- Learned: before registering a replication, check how much two compilations overlap; and cross-check old rows against a second source whenever one appears.

## Reset R1: data errors traced (2026-12-31)
- Seven pairs in the earlier pooled rows disagree with a second source by more than 1.5x (`data/flagged_pairs.csv`). Causes seen: kcal/mol values left unconverted in the NBS 31 parse (Br2, probably FeS and SF), and an apparently mis-read Luo row (Cl-Cl). Errors sit in both sources, so one source is not "the clean one".
- Effect on earlier results: on the 475 pooled pairs, D10 rho 0.717 with them, 0.729 without; D9 0.606 vs 0.612. The data slips did not create the earlier findings.
- Lesson: check units at parse time; flag any pair where two sources differ by more than 1.5x before it enters a test. Rows are still in-sample for D10 (A1).

## Reset rounds 1 to 8: results (2026-12-31)

Scripts `experiments/reset_round1.py` to `reset_round8.py`, registrations `predictions/P014_*` to `P030_*`, report `results/REPORT.md`. The goal (average miss of 23.2 kJ/mol or less) was not met.

- Ledger: 932 Huber-Herzberg headers transcribed into `data/hh_ledger.csv`. The scoring script had treated deuterium printed as 2H as ordinary hydrogen; fixed before any result. Commit d2557ed predates the fix. Lesson: check how isotopes are printed before scoring.
- P016 failed (nested-block rule 0.501 against D10's 0.732). Lesson: inner block ends are not closed levels.
- P017 failed (depth factor 0.718 against 0.732). Lesson: it helps atoms at block ends and costs more elsewhere.
- P020 failed (four-term formula beat D10 by 5.8, not 10). Lesson: a short straight-line formula misses what the smoother does.
- P023, P024 failed (finer smoother settings were worse on sealed molecules). Lesson: repeated tuning on the same folds measures luck.
- P026 failed (79.6 on molecules the ledger lacks). Lesson: a random split of one compilation flatters a model, and observed molecules lean strongly bound.
- P027 failed. Lesson: counting units one atom can hand the other adds nothing.
- P029, second part failed (closed-level rule gains 1.2). Lesson: a rule that fixes 51 molecules cannot move the total much.
- P031 failed (Ar and Ca differ by 47 with aluminium). Lesson: the compilations hold almost no argon bonds but weak ones, so the test was weak.
- P032, P032b failed (mass order 53.4, mass numbers 62.3, against 41.3). Lesson: place on the ladder is not mass; K moved below Ar and its molecules broke.
- P033 failed (age stand-in 43.9). Lesson: the mass shortfall carries no usable age.
- P030, second part failed (old and newer values differ by 26.2 on 107 re-measured molecules). Lesson: check the data before tuning the model.
- Not registered: bonds to noble-gas atoms measure about 2.5 and the smoother misses them by 80. D10 gives them zero strength, but its straight-line fit turns zero into roughly 90 to 100.
- Passed: P014, P015, P018, P019, P021, P022, P025, P028, P029 first part, P030 first part (49 on 78 unlisted newer molecules), P034 (weakly), P035, P036 (newer values in the fit: 46.9 to 37.9).
- Git dates: the P020 to P029 registrations were committed before their results (commits merged in from the cloud working copy). The P030 to P036 registrations were written before their tests ran but first committed together with the results, so git does not prove their order. Commit d2557ed's script predates the isotopologue fix; the merged one has it.
