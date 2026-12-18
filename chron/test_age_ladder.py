"""Plain-assert checks for age_ladder.py. Run from this folder: python3 test_age_ladder.py"""
import age_ladder as L

shared = L.load_shared("data/shared_mass_number_abundances.csv")


def check(name, ok):
    print(("[ok]   " if ok else "[FAIL] ") + name)
    assert ok, name


check("48 shared mass numbers loaded", len(shared) == 48)
check("every symbol has a ladder rank", all(s in L.RANK for v in shared.values() for s in v))
check("ladder order matches the periodic sequence at A=40 (Ar < K < Ca)",
      L.position("Ar") < L.position("K") < L.position("Ca"))
check("potassium sits exactly between argon and calcium",
      L.neighbors("K") == (L.position("Ar"), L.position("Ca")))
for g in (1, 10, 1000):
    steps = L.spacing_report(shared, g)
    closer = [(a, s) for a, s in steps if s < 2 * g]
    check("g=%d: 49 neighboring pairs" % g, len(steps) == 49)
    check("g=%d: all pairs at least 2 rungs apart except A=123" % g, closer == [(123, g)])
print("ALL PASSED")
