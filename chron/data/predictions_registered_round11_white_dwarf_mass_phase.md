# Registered prediction, round 11: white-dwarf masses against the whole-unit ladder
Written BEFORE any white-dwarf mass catalog was read. Not a ladder-rank test; mass only.

## Premise (the user's)
Stars are atoms for very large people. The Sun is a C-12 atom, so 1 unit = 1/12 solar mass.
Stable masses sit at whole numbers of units (exceptions are the column-B masses; none are assumed here).

## Frozen prediction
For white dwarfs with a measured mass M (solar masses) and quoted 1-sigma error s, the phase
f = frac(12*M) clusters near 0, i.e. masses sit near whole multiples of 1/12 solar mass.

## Frozen statistic
Rayleigh test on angle t = 2*pi*12*M (uniform phase is the null). Report R (mean resultant length),
Rayleigh p, and the mean phase in turns. The prediction PASSES only if p < 0.05 AND the mean phase lies within 0.10 turn of 0.
It FAILS if p >= 0.05 with N >= the N-needed value below, or if p < 0.05 with the mean phase outside 0.10 turn.
Below the N-needed value the result is called UNINFORMATIVE, not failed.

## Primary sample (the only confirmatory test)
Dynamical masses only (orbit or eclipse measurements, no atmosphere or mass-radius model), one mass per star,
quoted s <= 0.02 solar mass. Masses inferred from model atmospheres, photometry or cooling tracks are excluded
from the primary test because they rest on the old model.
Exploratory only (not confirmatory): all masses with quoted s <= 0.04; model-inferred masses shown separately.

## Power (mass error smears the phase)
amplitude kept = exp(-(2*pi*12*s)^2/2); N needed = ceil(6/kept^2)
- s = 0.006 solar mass (0.072 units): amplitude kept 0.903, N needed about 8
- s = 0.010 solar mass (0.120 units): amplitude kept 0.753, N needed about 11
- s = 0.020 solar mass (0.240 units): amplitude kept 0.321, N needed about 59
- s = 0.040 solar mass (0.480 units): amplitude kept 0.011, N needed about 53509

## Disclosure
While planning, the author recalled approximate dynamical masses of a couple of well-known white dwarfs
(Sirius B, Procyon B) from memory. They are not a catalog, were not phase-tested, and set no rule above.

## Not claimed
Mapping a white dwarf to hydrogen. A white dwarf of about 0.6 solar mass is about 7 units, not 1.
