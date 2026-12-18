"""
Age ladder: the second coordinate of an atom, in whole steps.

Every atom is a mass number plus a position on the age ladder. The ladder is taken from the
periodic order of the elements (the ordering from chemical behavior); it uses no particle
counts. Positions are whole steps at a granularity g: position = rank * g, with g a whole
number chosen as fine as needed. Granularity changes the labels, not the order or the
relative spacing.

Observed regularity checked here: stable atoms that share a mass number sit at least two
rungs apart on the ladder (about 2 * g fine steps).
"""
import csv
import re

ELEMENT_ORDER = (
    "H He Li Be B C N O F Ne Na Mg Al Si P S Cl Ar K Ca Sc Ti V Cr Mn Fe Co Ni Cu Zn Ga Ge As Se Br Kr "
    "Rb Sr Y Zr Nb Mo Tc Ru Rh Pd Ag Cd In Sn Sb Te I Xe Cs Ba La Ce Pr Nd Pm Sm Eu Gd Tb Dy Ho Er Tm Yb "
    "Lu Hf Ta W Re Os Ir Pt Au Hg Tl Pb Bi"
).split()
RANK = {sym: i + 1 for i, sym in enumerate(ELEMENT_ORDER)}


def position(symbol, g=1):
    """Ladder position of an element's atoms, in fine steps of granularity g."""
    return RANK[symbol] * g


def neighbors(symbol, g=1):
    """(one step younger, one step older) element positions on the ladder."""
    p = position(symbol, g)
    return p - g, p + g


def load_shared(path):
    """{mass number: [element symbols]} for mass numbers shared by more than one stable element."""
    out = {}
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            a = int(row["mass_number"])
            out[a] = re.findall(r"([A-Z][a-z]?)-%d " % a, row["isotopes_and_within_element_abundance"])
    return out


def spacing_report(shared, g=1):
    """Spacings (in fine steps) between neighboring stable atoms at each shared mass number."""
    steps = []
    for a, syms in sorted(shared.items()):
        pos = sorted(position(s, g) for s in syms)
        for lo, hi in zip(pos, pos[1:]):
            steps.append((a, hi - lo))
    return steps


if __name__ == "__main__":
    shared = load_shared("data/shared_mass_number_abundances.csv")
    for g in (1, 10, 1000):
        steps = spacing_report(shared, g)
        short = [(a, s) for a, s in steps if s < 2 * g]
        print("granularity %-5d pairs %d  at least 2 rungs apart: %d  closer: %s"
              % (g, len(steps), len(steps) - len(short), short))
    print("A=40 on the ladder: argon %d, potassium %d, calcium %d; potassium's neighbors are %s"
          % (position("Ar"), position("K"), position("Ca"), neighbors("K")))
