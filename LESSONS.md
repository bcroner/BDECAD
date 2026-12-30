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
- Checks: age 0 equals D3 over all mass pairs; H at age 1, 2, 16 pairs with mass 9 at 0.412, 0.410, 0.219 versus 0.4375 at age 0.
- Open: the constant 32 is a guess; the right age scale is the user's to supply or a later fit to the user's own measurements.
