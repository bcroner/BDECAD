# Reset round: where the bond-energy model stands

**Not solved.** The best test so far uses 78 molecules measured since 2008 that neither compilation lists, predicted before I searched for them. The smoother, which only knows where each atom sits on your ladder, misses a bond energy by 49 kJ/mol on average. Your current rule, D10, misses by 89. The bar was 23. On 140 sealed molecules earlier in this round, the predictor I picked beforehand missed by 42, the smoother by 39 and D10 by 85. On 410 molecules that the Huber-Herzberg ledger does not list, the smoother misses by 80.

![Sealed predictions and error by model](bond_energy_tests.png)

Left and middle: predicted against measured for the sealed molecules. Right: average miss by model, with 95% bootstrap intervals (they treat molecules as independent, so they are probably too narrow). Squares are molecules from the Luo compilation that the ledger lacks. The dashed line marks the bar: twice the average disagreement between the two compilations on 316 shared molecules. I set that bar, and registered it before reading any result.

## Newer measurements: a blind test

Before any search I froze four predictors' answers for every pair from the first 92 places and recorded the file's fingerprint. A helper then searched PubMed and found 199 values for 185 molecules in 59 papers published 2009 to 2026. Each number matches its paper's PubMed record or full text. 195 of the 199 rest on the abstract only (not read in full).

| Predictor, on the 78 unlisted molecules | Average miss | Median miss |
|---|---|---|
| Smoother | 49 | 45 |
| Forest | 51 | 30 |
| Element table (one fitted number per element) | 71 | 55 |
| D10 | 89 | 89 |

`newer_measurements_vs_predictions.csv`

- The smoother beat the element table by 21 (95% range 10 to 33), so ladder places carry something that per-element numbers do not. Those places match the ordinary periodic table, so this says nothing for or against your model of matter.
- Bonds to a noble-gas atom break it. Seven such molecules measure 2.5 kJ/mol on average. The smoother misses them by 80 and the forest by 9. On the other 71 the smoother misses by 46 and the forest by 56.
- Old data is part of the error. For 107 molecules with an old and a newer value, the two differ by 26 on average (median 14), and a third differ by more than 23. Luo's values for these average 31 above the newer ones. Huber-Herzberg's differ by 15, with almost no lean. These molecules were re-measured for a reason, so this does not describe either compilation as a whole. I did not compare the gaps with the old error bars.
- Where the smoother disagreed most with an old value, that value was more often off: 48% of the top quarter against 29% of the rest. With so few molecules, chance gives a gap that size about 1 time in 10.
- Putting newer values into the fit cut the miss on left-out molecules from 47 to 38 with whole papers held out (45 to 35 with random folds).

## What this does and does not show

- **These tests cannot tell your model from the ordinary periodic table.** The ladder positions in the code are the numbers chemists call atomic numbers, and the blocks built from your ladder widths come out as the table's s, p, d and f blocks. The main runs did not use mass number or age; the next section tests them.
- The order does matter: with elements shuffled on the ladder, the practice-test error goes from 39 to at least 148.
- The sealed score is mostly gap-filling among known elements. Without one partner element in the fit, the separate recheck got 52.5.
- Molecules missing from the ledger are weaker than the fit expects: the smoother runs high by 45 kJ/mol on average, and by 24 on the newer unlisted ones. The ledger holds what spectroscopy could observe.
- Worst case among those: a partner at a closed level (measured near 6 kJ/mol). The smoother is off by 174 on them. D10 gives them zero strength, but its fitted line still puts them at 101.
- Best predictor to use now: the smoother with the newer values added (892 molecules). On newer measurements left out a whole paper at a time, it misses by 38. Its answers for all 4,186 pairs are in `predictions_all_pairs_updated.csv`. Some (38 pairs) come out below zero, which is impossible; read those as very weak or unknown. None is precise enough for engineering or safety work.
- Data alone might reach the bar at about 1,348 fitted molecules of the ledger's kind (an extrapolation). The ledger offers 404 without hydrogen.

## Your mass-and-age premise, tested

`chem/ladder.py` says a species is only a mass number and an age, with level boundaries at noble-gas masses. The numbers actually fed to it run 1 to 118: an atom's place in the sequence, which chemists call atomic number (Ar is 18; its mass number is 40). So I fed it mass instead.

| Practice error on the 814 (10 random splits) | Smoother | D10 |
|---|---|---|
| Places as used now | 41 | 88 |
| Places ordered by average mass | 53 | 97 |
| Mass numbers, boundaries at noble-gas mass numbers | 62 | 126 |
| Places as now, plus an age stand-in | 44 | not run |

- Potassium shows it most. By mass (39.1) it falls before argon (39.9), so the model treats it like a halogen, and the miss on its 14 molecules goes from 15 to 164.
- Argon and calcium are both mostly mass number 40. With aluminium they give 5.7 and 52.7. With Ar, Ca, Kr and Xe they agree, but all of those bonds are weak. With F, Cl and O the ledger prints 395 to 529 for calcium and no bond energy at all for argon.
- The reverse case: H2, D2 and T2 go from mass number 1 to 3 per atom, and the bond goes 4.478, 4.556, 4.591 eV (the last printed in parentheses).

In these data an atom's place decides its bonding and its mass does not. If age is what separates argon-40 from calcium-40, you need a way to measure age that does not go through mass. My age stand-in, the shortfall of the mass from the mass number, was my reading of your rule, not yours.

## Every registered guess

| ID | Guess | Result | Verdict |
|---|---|---|---|
| P014 | Noble-gas ladder boundaries beat shifted and random ones | rank correlation 0.700, best shift 0.660, beats all 5,000 random | pass |
| P015 | D10 improves on D9 | +0.033 overall, +0.208 near the changed positions | pass |
| P016 | Nested-block rule beats D10 | 0.501 against 0.732 | fail |
| P017 | Depth factor at block ends beats D10 | 0.718 against 0.732 | fail |
| P018 | D10's hydrogen rule beats D5 | 0.870 against 0.714, only 6 molecules | pass |
| P019 | Ladder forest no worse than element table (sealed) | 56.1 against 92.5 | pass |
| P020 | Four-term ladder formula beats D10 by 10 (sealed) | by 5.8 | fail |
| P021 | Ladder smoother no worse than element table (sealed) | 38.9 against 92.5 | pass |
| P022 | On unseen elements the ladder beats the table by 10 | 45.3 against 119.9 | pass |
| P023 | Finer smoother settings help (sealed) | 1.9 worse | fail |
| P024 | Separate width per feature helps (sealed) | 0.8 worse | fail |
| P025 | A shuffled ladder is much worse | at least 148 against 39 | pass |
| P026 | Smoother carries over to molecules the ledger lacks | 79.6, table 88.4 | fail |
| P027 | Units one atom can hand the other improve the formula | no such term chosen | fail |
| P028 | Reaching the bar needs over 1,000 molecules | about 1,348 | pass |
| P029 | Refit on both compilations is within 60; a closed-level rule gains 5 | 41.3; gains 1.2 | pass, fail |
| P030 | On newer molecules the smoother is within 60 and under the element table; old values are within 23.2 of new ones | 49.3 against 70.6; off by 26.2 | pass, fail |
| P031 | Argon and calcium, both mass 40, bond alike | differ by 47 with aluminium, within 23.2 with 4 others | fail |
| P032 | Ordering places by mass does no harm | 53.4 against 41.3 | fail |
| P032b | Feeding real mass numbers does no harm | 62.3 against 41.3 | fail |
| P033 | An age stand-in helps | 43.9 against 41.3 | fail |
| P034 | Old values the smoother disputes most are off 1.5 times as often | 48% against 29% | pass, weakly |
| P035 | Newer values in the fit cut the miss by 3 or more | 45.2 to 34.7 | pass |
| P036 | The same with whole papers held out | 46.9 to 37.9 | pass |

## Lessons, one for each failed guess

- P016, nested blocks: inner block ends are not closed levels. Zeroing them removes real bonds.
- P017, depth factor: it helps atoms at block ends (0.949 against 0.849) but costs more elsewhere.
- P020, four-term formula: a short straight-line formula does not capture what the smoother does.
- P023 and P024, smoother settings: practice-set gains (46.3, 42.5, 39.2) became sealed losses (38.9, 40.8, 41.6). Repeated tuning on the same folds measures luck.
- P026, unlisted molecules: a random split of one compilation flatters a model, and a compilation of observed molecules leans toward the strongly bound.
- P027, units handed over: no such term was chosen. Counting them this way adds nothing.
- P029, closed-level rule: it fixes those 51 molecules (22.3 to 2.3), too few to move the total.
- P031: the compilations hold almost no argon bonds except weak ones, so this test was weaker than it looked.
- P032 and P032b: place is not mass. K moved below Ar by mass, and its molecules broke.
- P033: the mass shortfall carries no usable age. Adding it blurred the smoother.
- P030, old values: for molecules worth re-measuring, the old numbers are off by more than the bar. Check the data before tuning the model.
- Noble-gas partners (not a registered guess): the smoother has seen too few near-zero bonds. D10 gives them zero strength, but its straight-line fit turns zero into roughly 90 to 100 kJ/mol.
- Before any result: the scoring script treated deuterium printed as 2H as ordinary hydrogen. Fixed then.

## Data and checks

- Newer values came from PubMed, a biomedical index, so journals outside it are missed. Where a molecule had several values I kept the latest. I may have met some of them in my training; the predictors were fitted only on the two compilations. The DOI for every value is in the newer-measurements table. All 59 DOIs resolve, and Crossref shows none as retracted or corrected.
- Ledger: 932 molecule headers read from your scan, 451 exact neutral energies. Two independent readers differ on 2 of 1,302 strips and on no energy. The reduced-mass check passes on all 796 headers it applies to. I checked 48 random energies by eye; all matched.
- A separate agent with its own code reproduced the D10, element-table, picked-smoother and noise-floor numbers.
- Luo's Cl-Cl value (436) looks wrong against the ledger's 239. Leaving it out moves the bar from 23.2 to 22.0.
- Luo values are at 298 K and the ledger's at 0 K, a few kJ/mol apart.
- Many of these values had been seen in earlier sessions. The sealed molecules were unseen by this round's fitting, not unseen by me.
- P013, registered before the reset, was never run and is dropped. Your main branch has commits that call D10 validated; this evidence does not support that.
