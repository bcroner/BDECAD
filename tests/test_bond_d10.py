# SPDX-License-Identifier: AGPL-3.0-or-later
import os, sys, itertools
from math import isclose
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from chem.ladder import Species
from chem.bond import (
    is_subclosed,
    effective_fill_d10,
    strength_d10_hydrogen,
    strength_d10,
    strength_d9,
)

# Sub-closures occur exclusively at 30, 48, 80, 112 (width - 6 for width >= 18)
subclosed = [m for m in range(1, 119) if is_subclosed(m)]
assert subclosed == list((30, 48, 80, 112)), subclosed

# Closed noble-gas boundaries and sub-closures have 0 effective fill
for m in (2, 10, 18, 36, 54, 86, 118, 30, 48, 80, 112):
    assert effective_fill_d10(m) == 0.0, m
    assert strength_d10_hydrogen(Species(m, 0)) == 0.0, m

# Outer 6-slot sub-level restarts after sub-closure (e.g., 31..35 -> 1/6..5/6)
assert isclose(effective_fill_d10(31), 1.0 / 6.0)
assert isclose(effective_fill_d10(35), 5.0 / 6.0)
assert isclose(effective_fill_d10(85), 5.0 / 6.0)

# D10 matches D9 on open (non-closed) pairs in levels 1..3
for a in range(2, 18):
    if a in (2, 10):
        continue
    for b in range(2, 18):
        if b in (2, 10):
            continue
        sa, sb = Species(a, 0), Species(b, 0)
        assert isclose(strength_d10(sa, sb), strength_d9(sa, sb)), (a, b)

# Symmetry across all 118x118 pairs
S = [Species(m, 0) for m in range(1, 119)]
assert all(isclose(strength_d10(a, b), strength_d10(b, a)) for a, b in itertools.product(S, S))
from chem.bond import strength_d11
assert strength_d11(Species(6, 0), Species(8, 0)) > strength_d10(Species(6, 0), Species(8, 0))
print("test_bond_d10 OK")
