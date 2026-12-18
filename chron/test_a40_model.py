"""Plain-assert checks for a40_model.py. Run: python3 test_a40_model.py"""
import math

import numpy as np

import a40_model as m

rng = np.random.default_rng(7)
u = m.draw_distances(300000, rng)
edges = [0.0, m.HALF_LIFE_GYR, 3 * m.HALF_LIFE_GYR, 6 * m.HALF_LIFE_GYR]


def check(name, ok):
    print(("[ok]   " if ok else "[FAIL] ") + name)
    assert ok, name


t0 = m.transmute_times(u, 0.0)
check("no coupling reproduces the K-40 half-life within 1%",
      abs(float(np.median(t0)) - m.HALF_LIFE_GYR) / m.HALF_LIFE_GYR < 0.01)

# Destination rules
far = m.argon_share_by_window(t0, m.goes_to_argon(u, "far_end"), edges)
near = m.argon_share_by_window(t0, m.goes_to_argon(u, "near_end"), edges)
check("contiguous sub-band (far end) fails: argon share is 0 in the first window", far[0] == 0.0)
check("contiguous sub-band (near end) fails: argon share is far above 0.1072 early", near[0] > 0.2)
for comb, tol in ((10.0, 0.01), (1000.0, 0.005)):
    s = m.argon_share_by_window(t0, m.goes_to_argon(u, "comb", comb), edges)
    check("comb x%g holds the argon share near %.4f in every window" % (comb, m.BRANCH_AR),
          all(abs(x - m.BRANCH_AR) < tol for x in s))
s1 = m.argon_share_by_window(t0, m.goes_to_argon(u, "comb", 1.0), edges)
check("comb x1 is too coarse: some window is off by more than 0.01",
      any(abs(x - m.BRANCH_AR) > 0.01 for x in s1))

# Coupling
check("c=0 closed form half-life matches ln2/lam", abs(m.half_life(0.0) - m.HALF_LIFE_GYR) < 1e-9)
for c in (0.1, 1.0, 10.0):
    sim = float(np.median(m.transmute_times(u, c)))
    check("simulated half-life matches closed form at c=%g" % c,
          abs(sim - m.half_life(c)) / m.half_life(c) < 0.01)
check("coupling shortens the half-life", m.half_life(1.0) < m.half_life(0.1) < m.half_life(0.0))
late = [float(m.surviving_fraction(t, 1.0)) for t in (15.0, 16.0)]
slope = math.log(late[0] / late[1])
check("late-time slope is unchanged (still lam)", abs(slope - m.LAM) / m.LAM < 0.01)
check("bound: a 1% null over a 200x density change allows kappa <= 5e-5",
      abs(m.max_kappa(200.0) - 5e-5) < 1e-12)
print("ALL PASSED")
