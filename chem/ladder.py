# SPDX-License-Identifier: AGPL-3.0-or-later
"""Core of the restarted chemistry language.

A species is only a mass number and an age. No other label is used.
The age ladder has boundaries at the noble-gas masses.
No experimental data is read anywhere in this module.
"""
from dataclasses import dataclass

LADDER = (0, 2, 10, 18, 36, 54, 86, 118)   # boundaries: He, Ne, Ar, Kr, Xe, Rn, next
MIN_MASS = 1                                  # hard floor: hydrogen, first fission level only


@dataclass(frozen=True)
class Species:
    mass: int   # whole-number mass number
    age: int    # whole steps only

    def __post_init__(self):
        if not isinstance(self.mass, int) or not isinstance(self.age, int):
            raise TypeError("mass and age are whole numbers")
        if self.mass < MIN_MASS:
            raise ValueError("mass below 1 is below the hard floor")
        if self.age < 0:
            raise ValueError("age is not negative")
        if self.mass > LADDER[-1]:
            raise ValueError("mass is beyond the ladder (118)")


def level(mass: int) -> int:
    """Index of the ladder level a mass sits in (1 = mass 1..2)."""
    for i in range(1, len(LADDER)):
        if mass <= LADDER[i]:
            return i
    raise ValueError("mass beyond ladder")


def completed_levels(mass: int) -> int:
    """Levels fully completed below this mass (a noble-gas mass completes its own level)."""
    return level(mass) - (0 if mass == LADDER[level(mass)] else 1)


def width(mass: int) -> int:
    i = level(mass)
    return LADDER[i] - LADDER[i - 1]


def position(mass: int) -> int:
    """Steps into the current level, 1..width (width means the level is complete)."""
    return mass - LADDER[level(mass) - 1]


def fraction(mass: int) -> float:
    """Position as a share of its level, in (0, 1]."""
    return position(mass) / width(mass)
