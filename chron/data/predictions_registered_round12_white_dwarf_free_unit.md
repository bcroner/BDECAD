# Registered prediction, round 12: white-dwarf masses on a ladder of unknown unit size
Written BEFORE the free-spacing statistic was computed. NOT a blind test: the same 16 masses
(results_round11_white_dwarf_mass_phase.csv, primary sample) were already seen, and their phases at the
Sun/12 unit were printed in round 11. So this round cannot confirm anything; it can only show whether a
different unit size would have rescued the idea. A real confirmation needs stars not yet used.

## Premise
Stable masses sit at whole numbers of one unit d (solar masses), with phase offset exactly 0.
The unit is not assumed to be Sun/12 here; it is searched.

## Frozen statistic
Search N = 1/d from 6.5 to 20.0 units per solar mass in steps of 0.02 (step chosen so the phase moves
by no more than 0.02 turn per step at 1 solar mass). At each N, take t = 2*pi*N*M over the 16 primary
stars and compute the Rayleigh mean resultant length R(N). Statistic: Rmax = max over the grid.
Null: add uniform jitter of plus or minus 0.10 solar mass to every mass (this randomizes the phase at
every spacing on the grid, keeps the coarse mass distribution), recompute Rmax, 20000 draws, fixed seed 20261221.
p = fraction of null Rmax at or above the observed Rmax. This p already pays for the search.

## Frozen verdict
PASS needs p < 0.05 AND the best N has mean phase within 0.10 turn of 0 AND the same N lies within 5 per cent
of one value that is also named in advance as a reading of the premise: N = 12 (Sun/12).
If p < 0.05 but best N is not within 5 per cent of 12, the result is called a NEW UNIT CANDIDATE and
must be registered again on new stars before it is believed.
If p >= 0.05, the verdict is NO EVIDENCE for any whole-number unit in this sample.
Power note: with 16 stars and a search over about 675 spacings, only a strong signal can show.
