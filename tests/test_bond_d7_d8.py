import os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from chem.ladder import Species
from chem.bond import strength_d7, strength_d8
from math import isclose

li, o = Species(3, 0), Species(8, 0)       # ladder positions 3 and 8
assert isclose(strength_d7(li, o), 0.875 / 4), strength_d7(li, o)   # fills 1/8, 6/8; levels 2 and 2
assert isclose(strength_d7(li, o), strength_d7(o, li))
assert isclose(strength_d8(li, o), 0.875 * 0.875 / 2), strength_d8(li, o)
assert strength_d7(Species(2, 0), Species(10, 0)) >= 0.0
from chem.bond import strength_d9
assert isclose(strength_d9(li, o), 0.875 * (0.125 / 2 + 0.75 / 2)), strength_d9(li, o)
assert isclose(strength_d9(li, o), strength_d9(o, li))
print("test_bond_d7_d8 OK")
