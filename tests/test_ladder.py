# SPDX-License-Identifier: AGPL-3.0-or-later
import sys, os
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from chem.ladder import Species, level, completed_levels, width, position, fraction, LADDER

def check(c, m):
    print(("PASS " if c else "FAIL ") + m); return c

def raises(f):
    try: f()
    except (ValueError, TypeError): return True
    return False

r = [
 check(level(1) == 1 and level(2) == 1 and level(3) == 2 and level(10) == 2, "level edges at 2 and 10"),
 check(level(86) == 6 and level(87) == 7 and level(118) == 7, "level edges at 86 and 118"),
 check([width(m) for m in (1, 3, 11, 19, 37, 55, 87)] == [2, 8, 8, 18, 18, 32, 32], "level widths"),
 check(completed_levels(2) == 1 and completed_levels(1) == 0 and completed_levels(10) == 2 and completed_levels(11) == 2, "completed levels"),
 check(position(1) == 1 and position(2) == 2 and position(3) == 1 and position(18) == 8, "positions"),
 check(all(0 < fraction(m) <= 1 for m in range(1, 119)), "fraction in (0,1]"),
 check(raises(lambda: Species(0, 0)), "mass 0 refused (hard floor)"),
 check(raises(lambda: Species(1.5, 0)), "fractional mass refused"),
 check(raises(lambda: Species(1, -1)), "negative age refused"),
 check(raises(lambda: Species(119, 0)), "mass beyond ladder refused"),
 check(Species(12, 3) == Species(12, 3) and Species(12, 3) != Species(12, 4), "identity is mass and age only"),
 check(sum(width(LADDER[i]) for i in range(1, 8)) == 118, "widths sum to 118"),
]
print("%d/%d passed" % (sum(r), len(r)))
sys.exit(0 if all(r) else 1)
