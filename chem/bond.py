# SPDX-License-Identifier: AGPL-3.0-or-later
"""DRAFT bond rule D1 (ladder only, no data). Expect to revise; see LESSONS.md."""
from .ladder import Species, fraction


def shared_point_mass(a: Species, b: Species) -> int:
    """Mass the outside observer sees at the shared point (apparent only; neither core gets heavier)."""
    return a.mass + b.mass


def pairing(a: Species, b: Species) -> float:
    """D1: 1 when the two level-fills complement each other, 0 when both are empty-ish or both closed."""
    return 1.0 - abs(fraction(a.mass) + fraction(b.mass) - 1.0)


def pairing_d2(a: Species, b: Species) -> float:
    """D2: D1, but a species whose level is closed (noble-gas mass) pairs at 0 with anything."""
    if fraction(a.mass) == 1.0 or fraction(b.mass) == 1.0:
        return 0.0
    return pairing(a, b)


def pairing_d3(a: Species, b: Species) -> float:
    """D3: an empty side meets a full side, whichever way round; closed levels still pair at 0.
    Does not require the two fills to sum to one (fixes S1)."""
    if fraction(a.mass) == 1.0 or fraction(b.mass) == 1.0:
        return 0.0
    fa, fb = fraction(a.mass), fraction(b.mass)
    return max((1 - fa) * fb, fa * (1 - fb))


def fuel_left(s: Species) -> float:
    """DRAFT A1: share of fission fuel left. Age is whole steps; a species is spent after one level-width of steps."""
    from .ladder import width
    return max(0.0, 1.0 - s.age / width(s.mass))


def pairing_aged(a: Species, b: Species) -> float:
    """D3 scaled by the fuel left in both cores (age 0 gives plain D3)."""
    return pairing_d3(a, b) * fuel_left(a) * fuel_left(b)


def can_fuse(s: Species) -> bool:
    """Surface fusion with hydrogen fuel. Only mass 1 cannot: it does only the first level of fission."""
    return s.mass > 1


AGE_SCALE = 32  # DRAFT constant: one step of age means the same for every species (widest level)


def fuel_left_a2(s: Species) -> float:
    """A2: same age scale for all species, so hydrogen no longer ages fastest (fixes S2)."""
    return max(0.0, 1.0 - s.age / AGE_SCALE)


def pairing_aged_a2(a: Species, b: Species) -> float:
    return pairing_d3(a, b) * fuel_left_a2(a) * fuel_left_a2(b)


def strength_d6(a: Species, b: Species) -> float:
    """D6: general pair rule that reduces to D5's ordering for hydrogen:
    (fill_a * fill_b) / (level_a * level_b). Age 0 only; closed levels give strength by the same formula (no zeroing)."""
    from .ladder import level
    return (fraction(a.mass) * fraction(b.mass)) / (level(a.mass) * level(b.mass))


def strength_d7(a: Species, b: Species) -> float:
    """D7 (non-hydrogen pairs): fills that complement each other (sum to one), divided by the product of levels."""
    from .ladder import level
    comp = 1.0 - abs(fraction(a.mass) + fraction(b.mass) - 1.0)
    return comp / (level(a.mass) * level(b.mass))


def strength_d8(a: Species, b: Species) -> float:
    """D8: D7 times the fill sum, with the level product under a square root.
    comp * (f_a + f_b) / sqrt(level_a * level_b), comp = 1 - |f_a + f_b - 1|."""
    from math import sqrt
    from .ladder import level
    fa, fb = fraction(a.mass), fraction(b.mass)
    comp = 1.0 - abs(fa + fb - 1.0)
    return comp * (fa + fb) / sqrt(level(a.mass) * level(b.mass))


def strength_d9(a: Species, b: Species) -> float:
    """D9: complement x (fill/level of A + fill/level of B).
    comp * (f_a / level_a + f_b / level_b), comp = 1 - |f_a + f_b - 1|.
    The fill-over-level form is the one first seen for hydrogen (D5)."""
    from .ladder import level
    fa, fb = fraction(a.mass), fraction(b.mass)
    comp = 1.0 - abs(fa + fb - 1.0)
    return comp * (fa / level(a.mass) + fb / level(b.mass))
