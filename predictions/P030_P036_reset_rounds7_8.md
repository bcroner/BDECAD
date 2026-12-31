# Registrations P030 to P033 (2026-12-31), written before any of these tests was run

Frozen models, fitted on the 814 non-hydrogen molecules of both compilations: smoother (width 1.0, ridge 0.03), element table, D10 with a straight-line fit, forest.
Their predictions for every pair are in frozen_predictions_all_pairs.csv, SHA-256 2b710dedd01d81ca731c241908e6440e8c70887d963de9e321afbdef4292fd40.

- P030, new measurements. Test set: measured D0 of neutral non-hydrogen diatomics published in 2008 or later, found by a search run after this file was written, latest value per molecule, every hit counted. Guess: on pairs in neither compilation the smoother misses by 60 kJ/mol or less on average, and by less than the element table. On pairs already in a compilation, the old value and the new one differ by 23.2 or less on average.
- P031, mass identifies the atom. Ar and Ca are both mostly mass number 40. Guess under that premise: with the same partner, Ar and Ca bond energies agree within 23.2. I expect this to fail.
- P032, mass orders the ladder. Order the positions by average atomic mass; the noble gases stay the level boundaries wherever they land. Guess under that premise: practice error (10 random splits of the 814) rises by 1 kJ/mol or less. I expect this to fail, because K then sits where a halogen sits.
- P033, mass drops as age rises. Age stand-in (my reading of your rule): (mass number - mass)/mass number of the element's main isotope, added as one more smoother feature. Guess: practice error falls by 1 kJ/mol or more. I expect no change.

Disclosure: I may have met some newer values in general training reading. The models are fitted only on the two compilations, so nothing I remember can enter them.

- P032b (added after reading chem/ladder.py, before computing anything): that file says a species is a mass number and the ladder boundaries are noble-gas masses, but the numbers fed to it are positions 1 to 118. Feed it the main isotope's mass number, with boundaries at 4, 20, 40, 84, 132, 222, 294. Guess under the premise: smoother and D10 practice errors rise by 1 kJ/mol or less. I expect this to fail.

- P034 (written after P030's two summary numbers, before any per-molecule old-against-new difference was looked at): the model can flag doubtful compiled values. Use the round-6 predictions, each made by a fit that left that molecule out and computed before any new value was collected. Of the 107 molecules with a new measurement, take the quarter where that prediction and the compiled value disagree most. Guess: the share whose compiled value is off the new measurement by more than 23.2 is at least 1.5 times the share among the other three quarters.

- P035 (written after P030 and P034 were scored): better data makes a better model. Split the new-measurement molecules into 10 folds (3 random splits). Fit A on the compilations without the test fold. Fit B the same, but with the other folds' new values replacing the old ones and their new molecules added. Guess: on the left-out new values, B misses by at least 3 kJ/mol less than A.

- P036 (written after P035 passed, before this run): the P035 gain is not mainly molecules from one paper helping each other. Repeat P035 with folds made of whole papers (a molecule's paper is the one its kept value came from), so no paper is in training and test at once. Guess: B still misses by at least 3 kJ/mol less than A.
