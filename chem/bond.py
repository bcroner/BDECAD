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


def is_subclosed(mass: int) -> bool:
    """True when an inner sub-level closes 6 steps before the level boundary (width >= 18):
    positions 30, 48, 80, 112 (Zn, Cd, Hg, Cn) in ladder terms, with no element labels."""
    from .ladder import width, position
    w = width(mass)
    return w >= 18 and position(mass) == w - 6


def effective_fill_d10(mass: int) -> float:
    """D10 effective fill:
    - Noble-gas closure (position == width): 0.0 (closed level).
    - Inner sub-closure (width >= 18 and position == width - 6): 0.0 (closed sub-level).
    - Outer 6-slot sub-level (width >= 18 and position > width - 6): (position - (width - 6)) / 6.
    - Otherwise: standard ladder fraction(mass)."""
    from .ladder import width, position, fraction
    w = width(mass)
    p = position(mass)
    if p == w:
        return 0.0
    if w >= 18:
        sub_cap = w - 6
        if p == sub_cap:
            return 0.0
        if p > sub_cap:
            return (p - sub_cap) / 6.0
    return fraction(mass)


def strength_d10_hydrogen(partner: Species) -> float:
    """D10 for hydrogen (mass 1) with partner: effective_fill_d10(partner) / level(partner)."""
    from .ladder import level
    return effective_fill_d10(partner.mass) / level(partner.mass)


def strength_d10(a: Species, b: Species) -> float:
    """D10 for non-hydrogen pairs:
    comp * (eff_f_a / level_a + eff_f_b / level_b), with comp = 1 - |eff_f_a + eff_f_b - 1|.
    Matches D9 on levels 1..3 and early levels 4..6, while zeroing closed levels and sub-closures."""
    from .ladder import level
    fa = effective_fill_d10(a.mass)
    fb = effective_fill_d10(b.mass)
    if fa == 0.0 or fb == 0.0:
        return 0.0
    comp = 1.0 - abs(fa + fb - 1.0)
    return comp * (fa / level(a.mass) + fb / level(b.mass))


def mult_cap_d11(mass: int) -> float:
    """D11 parameter-free half-shell multiple-bond capacity factor:
    1.0 + max(0.0, 1.0 - 2.0 * |eff_f - 0.5|), peaking at 2.0 at half-fill (0.5) and 1.0 at shell edges."""
    ef = effective_fill_d10(mass)
    if ef == 0.0:
        return 1.0
    dist_mid = abs(ef - 0.5)
    return 1.0 + max(0.0, 1.0 - 2.0 * dist_mid)


def strength_d11(a: Species, b: Species) -> float:
    """D11: strength_d10 scaled by geometric mean of half-shell multiple-bond capacity."""
    from math import sqrt
    base = strength_d10(a, b)
    if base == 0.0:
        return 0.0
    return base * sqrt(mult_cap_d11(a.mass) * mult_cap_d11(b.mass))
