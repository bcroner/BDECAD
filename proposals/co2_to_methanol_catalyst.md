# Proposal: a copper-promoted zinc–zirconium oxide catalyst for turning air-captured CO2 into methanol

Status: proposal. Nothing here has been made or tested by us. Written 2 January 2027.

## Credit

The catalyst is not ours. It was designed, made and tested by Pinheiro Araújo and co-workers ([Nature Communications, 2024](https://doi.org/10.1038/s41467-024-47447-6)). The copper-free parent oxide comes from Wang and co-workers ([Science Advances, 2017](https://doi.org/10.1126/sciadv.1701290)).

What this note adds: the choice of that catalyst for an air-to-fuel plant, an operating window with its equilibrium limits, a list of what has not been shown, and a test plan.

## Summary

- Reaction: CO2 + 3 H2 → CH3OH + H2O.
- Precursor: methanol, which is already converted to gasoline and is now accepted as a feedstock for jet fuel.
- Catalyst: zirconia carrying 5 mol% zinc and 0.5 mol% copper, made by flame spray pyrolysis.
- Published lab result: 0.55 g of methanol per gram of catalyst per hour at 300 °C and 50 bar, with about 9% of the CO2 converted per pass at about 90% selectivity.
- Main unknowns: life beyond 100 hours, zinc loss, stop-start running, methane, and behaviour as pellets on real air-captured CO2.

## Why methanol

- Gasoline: CO2-derived methanol is already turned into gasoline at the Haru Oni demonstration plant in Chile ([MAN Energy Solutions](https://man-es.com/discover/haru-oni-e-fuels)).
- Jet fuel: a revision of ASTM D7566 Annex 5, published 30 July 2026, admits methanol as a feedstock for the alcohol-to-jet route. The product may be blended with at least 50% conventional kerosene ([Fraunhofer ISE](https://www.ise.fraunhofer.de/en/press-media/press-releases/2026/methanol-qualified-as-a-feedstock-for-sustainable-aviation-fuel.html)).

## The catalyst

| Part | Amount | Job |
|---|---|---|
| Zirconia | balance | Host. Holds the structure and binds CO2. |
| Zinc | 5 mol% | Forms the active sites with copper on the zirconia surface. |
| Copper | 0.5 mol% | Splits hydrogen. |

- Preparation: one step, flame spray pyrolysis, used without washing or calcination.
- Working sites, according to the paper: small zinc-rich copper–zinc clusters next to oxygen gaps on the zirconia. In the paper's computer model, copper splits hydrogen with no energy barrier.
- Why so little copper: copper on zirconia without zinc gave about 70% selectivity against about 90% with zinc.

## Published evidence

| Finding | Conditions | Source |
|---|---|---|
| Rate 0.55 g methanol per g catalyst per hour (0.25 without copper) | 300 °C, 50 bar, H2:CO2 = 4, 24,000 cm³ per hour per g | Pinheiro Araújo 2024 |
| About 9% CO2 converted per pass, about 90% selectivity | same | Pinheiro Araújo 2024 |
| Rate steady after a 50-hour settling period, in a 100-hour run | same | Pinheiro Araújo 2024 |
| Copper-free oxide: no decay in more than 500 hours | 320 °C, 50 bar | Wang 2017 |
| Copper-free oxide: unaffected by 50 ppm H2S or SO2, or by 24 hours at 400 °C | as above | Wang 2017 |
| Cu/ZnO/Al2O3 lost 25% of its activity in 500 hours | same study | Wang 2017 |
| Commercial Cu/ZnO/Al2O3 lost 14% in 120 hours | 240 °C, 50 bar | [Prašnikar 2022](https://doi.org/10.1039/D1RE00486G) |

## Operating window

- Reactor: cooled fixed bed, 300 °C, 50 to 80 bar. Unreacted gas is recycled after methanol and water are condensed out.
- Feed clean-up: remove oxygen before the reactor. Air-captured CO2 can carry up to 10% oxygen ([University of Amsterdam, HIMS](https://hims.uva.nl/content/news/2026/01/performance-of-an-electrocatalyst-for-converting-co2-captured-from-air.html)).
- The published tests were at 50 bar only. The 80 bar end of the window is our suggestion from the equilibrium numbers below.

Equilibrium methanol yield per pass, as % of the CO2 fed. Each cell shows two values: with the CO side reaction at equilibrium, then with it shut off.

| Temperature | 3:1, 50 bar | 3:1, 80 bar | 4:1, 50 bar | 4:1, 80 bar |
|---|---|---|---|---|
| 250 °C | 17.2 / 21.2 | 26.1 / 28.9 | 21.6 / 26.1 | 32.4 / 35.5 |
| 280 °C | 9.6 / 16.1 | 17.2 / 22.7 | 12.4 / 19.9 | 21.8 / 27.9 |
| 300 °C | 6.0 / 13.5 | 12.0 / 19.4 | 7.8 / 16.6 | 15.4 / 23.8 |
| 320 °C | 3.6 / 11.3 | 7.9 / 16.5 | 4.7 / 13.9 | 10.2 / 20.3 |

- At 300 °C, 50 bar and 4:1, the published test point makes 8.1% methanol per pass. That is 49% of the 16.6% ceiling with the CO route shut.
- The same point makes 0.9% CO, which is 4% of the 21.3% CO that full equilibrium would give. The catalyst works because it makes methanol much faster than CO.
- If methane were allowed to form, equilibrium at the same conditions would send 98.9% of the CO2 to methane. The catalyst has to be blind to that route.

Quantities:

- Per tonne of methanol: 1.373 t CO2 and 0.189 t hydrogen.
- Methanol is 43.8% hydrocarbon (CH2) by weight, so one tonne of hydrocarbon fuel needs at best 2.28 t methanol, which is 3.14 t CO2 and 0.431 t hydrogen.
- Catalyst at 0.55 g per g per hour: 75.8 kg per tonne a day of methanol, or 22.7 t for 100,000 t a year at 8,000 hours a year.

## What has not been shown

1. Life beyond 100 hours for the copper version.
2. Zinc staying in place. In a similar zinc–zirconium oxide, ZnO clusters grew from 250 °C under hydrogen, and zinc slowly left the catalyst during a run of more than 35 hours at 350 °C and 30 bar, with no loss of performance in that time ([Redekop 2023](https://doi.org/10.1021/acs.chemmater.3c01632)).
3. Stop-start running and oxygen slip. The 50-hour settling period may repeat after a shutdown or exposure to air.
4. Methane. The paper's text does not mention it as a product.
5. Pellets, and real air-captured CO2. Only 0.1 g of sieved powder has been tested.

## Test plan

The pass marks are our suggestions. Fix them before running.

| Test | Suggested pass mark |
|---|---|
| 1,000 hours at 300 °C, 50 bar | Rate at hour 1,000 is at least 90% of the settled rate |
| Zinc content before and after the 1,000 hours | At least 95% of the zinc remains |
| Restart after a 24-hour shutdown, and after exposure to air | Back to 90% of the settled rate within 10 hours |
| Methane in the product gas | No more than 0.5% of the converted carbon |
| Pellets against powder | At least 80% of the powder's rate per gram |
| Side by side with a commercial Cu/ZnO/Al2O3 on the same feed | Higher methanol output per gram at hour 1,000 |

## What the BDECAD bond-energy table contributed

Source: `results/predictions_all_pairs_updated.csv` and `results/round6_cv_predictions.csv`, main at commit `1784efe`.

The table was used for one thing: each element's bond energy with oxygen (ladder position 8). Two bands were fixed before any number was read: loose, 150 to 400 kJ/mol, and tight, 650 kJ/mol and above.

| Element (ladder position) | Table, kJ/mol | Measured, kJ/mol |
|---|---|---|
| Zirconium (40) | 709.5 | 757.4 |
| Copper (29) | 289.8 | 269.2 compiled, 293.4 newer |
| Zinc (30), not in the fit | 258.8 | 155.3 |

- It fits the design: the host keeps its oxygen (tight band) and zinc and copper give it up (loose band). All six known hosts (Zr, Ce, Ti, Hf, Y, La) fall in the tight band.
- It could not choose the catalyst. 28 of 90 elements fall in the loose band, including halogens and alkali metals.
- It misplaces two of the four oxides known to make methanol in zirconia: gallium (499.4 against 377.3 measured) and indium (460.0 against 346.0).
- Its mean miss on the 76 oxygen pairs, predicted with each left out of the fit, is 65.8 kJ/mol (median 58.1).
- Zinc–oxygen was a blind check. The measured value is 1.61 ± 0.04 eV, which is 155.3 kJ/mol ([Clemmer 1991](https://doi.org/10.1063/1.461403)). The table missed by 103.5.
- It has no hydrogen pairs, no surfaces and no reactions, so it says nothing about splitting hydrogen or about the reaction path. The design above rests on published experiments in standard chemistry.

### Lesson (for LESSONS.md)

- Tried: picking a catalyst for CO2 to methanol from the all-pairs table, by each element's bond energy with position 8. Bands fixed before reading the numbers: loose 150 to 400 kJ/mol, tight 650 and above.
- Result: hosts 6 of 6 in the tight band. Known methanol-making oxides 2 of 4 in the loose band (Ga and In missed). 28 of 90 elements in the loose band. Mean miss on 76 oxygen pairs 65.8 kJ/mol. Zn–O, not in the fit: 258.8 against 155.3 measured.
- Learned: one two-atom bond energy can sort hosts from active sites, but it cannot pick a catalyst. Choosing one needs hydrogen pairs, surfaces and reactions, which the table does not have.

## How the numbers were obtained

- Literature numbers were read from automatic summaries of each paper's full text, except Clemmer 1991 (abstract only). Check an exact number against the paper before reusing it.
- Equilibrium: ideal-gas calculation with Cantera 3.2.0 and the GRI-Mech 3.0 thermodynamic data, species CO2, H2, CH3OH, H2O and CO (plus CH4 for the methane line). Real-gas effects at these pressures are not included.
- All five DOIs were checked against Crossref on 2 January 2027. None is marked retracted.
- Drafted with Claude (Anthropic).

## Safety

This is a design note, not an operating procedure. Hydrogen at 50 to 80 bar and 300 °C, carbon monoxide and methanol are all hazardous, and any test needs a lab equipped for high-pressure hydrogen.

## Sources

- Pinheiro Araújo et al., Nature Communications, 2024. https://doi.org/10.1038/s41467-024-47447-6
- Wang et al., Science Advances, 2017. https://doi.org/10.1126/sciadv.1701290
- Prašnikar and Likozar, Reaction Chemistry & Engineering, 2022. https://doi.org/10.1039/D1RE00486G
- Redekop et al., Chemistry of Materials, 2023. https://doi.org/10.1021/acs.chemmater.3c01632
- Clemmer, Dalleska and Armentrout, The Journal of Chemical Physics, 1991. https://doi.org/10.1063/1.461403
- Fraunhofer ISE, press release, 3 September 2026. https://www.ise.fraunhofer.de/en/press-media/press-releases/2026/methanol-qualified-as-a-feedstock-for-sustainable-aviation-fuel.html
- MAN Energy Solutions, Haru Oni. https://man-es.com/discover/haru-oni-e-fuels
- University of Amsterdam, HIMS, January 2026. https://hims.uva.nl/content/news/2026/01/performance-of-an-electrocatalyst-for-converting-co2-captured-from-air.html
