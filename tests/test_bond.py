# SPDX-License-Identifier: AGPL-3.0-or-later
import sys, os, itertools
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from chem.ladder import Species
from chem.bond import pairing, pairing_d2, pairing_d3, pairing_aged_a2, can_fuse, shared_point_mass
S = [Species(m, 0) for m in range(1, 119)]
ok = True
def chk(c, m):
    global ok; ok &= bool(c); print(("PASS " if c else "FAIL ") + m)
chk(all(abs(pairing(a, b) - pairing(b, a)) < 1e-12 for a, b in itertools.product(S, S)), "symmetric")
chk(all(0 <= pairing(a, b) <= 1 for a, b in itertools.product(S, S)), "within [0,1]")
chk(all(pairing(Species(m, 0), Species(m, 0)) == 0 for m in (2, 10, 18, 36, 54, 86, 118)), "two closed levels pair at 0")
chk(pairing(Species(1, 0), Species(1, 0)) == 1.0, "H with H pairs at 1")
chk(pairing(Species(1, 0), Species(2, 0)) == 0.5, "H with He (closed level) pairs at 0.5")
chk(shared_point_mass(Species(1, 0), Species(12, 0)) == 13, "shared point mass is the sum")
chk(all(pairing_d2(Species(m, 0), Species(k, 0)) == 0 for m in (2, 10, 18, 36, 54, 86, 118) for k in range(1, 119)), "D2: closed levels pair at 0 with everything")
chk(all(abs(pairing_d2(a, b) - pairing_d2(b, a)) < 1e-12 for a, b in itertools.product(S, S)), "D2 symmetric")
chk(pairing_d2(Species(1, 0), Species(1, 0)) == 1.0 and pairing_d2(Species(1, 0), Species(2, 0)) == 0.0, "D2: H-H 1, H-He 0")
chk(all(abs(pairing_d3(a, b) - pairing_d3(b, a)) < 1e-12 for a, b in itertools.product(S, S)), "D3 symmetric")
chk(pairing_d3(Species(1, 0), Species(3, 0)) == 0.4375 and pairing_d3(Species(1, 0), Species(1, 0)) == 0.25, "D3 values: H-Li 0.4375, H-H 0.25")
chk(all(pairing_aged_a2(a, b) == pairing_d3(a, b) for a, b in itertools.product(S, S)), "A2 at age 0 equals D3")
chk(pairing_aged_a2(Species(1, 32), Species(9, 0)) == 0.0, "A2: spent species pairs at 0")
chk([m for m in range(1, 119) if not can_fuse(Species(m, 0))] == [1], "only mass 1 cannot fuse")
sys.exit(0 if ok else 1)
