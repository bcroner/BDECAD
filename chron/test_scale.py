"""Plain-assert checks for scale.py. Run from this folder: python3 test_scale.py"""
import scale as s


def check(name, ok):
    print(("[ok]   " if ok else "[FAIL] ") + name)
    assert ok, name


check("mass ratio is about 1.0e56", abs(s.MASS_RATIO / 1e56 - 1) < 0.01)
check("length ratio is about 9.0e18 (from the measured diamond spacing)", abs(s.LENGTH_RATIO / 9.01e18 - 1) < 0.01)
# A Kepler orbit mapped across the scales must have its period divided by the time ratio.
a, m = 1.496e11, s.M_SUN_KG
for tau in (1.0, 1e10, 1e20):
    big = s.kepler_period(a, m, s.G_SI)
    small = s.kepler_period(a / s.LENGTH_RATIO, m / s.MASS_RATIO, s.g_small(tau))
    check("mapped orbit period scales by 1/time ratio at %g" % tau, abs(small * tau / big - 1) < 1e-9)

# Time ratio fixed by one measured vibration period (H2), then tested on the others.
tau = s.fix_time_ratio("H2")
check("H2 reproduces its own measured period", abs(s.predicted_period_s("H2", tau) / s.measured_period_s("H2") - 1) < 1e-9)
others = [n for n in s.MOLECULES if n != "H2"]
ratios = {n: s.predicted_period_s(n, tau) / s.measured_period_s(n) for n in others}
check("KNOWN MISMATCH: orbit pairing predicts every other molecule's period at under half the measured one",
      all(r < 0.5 for r in ratios.values()))
check("KNOWN MISMATCH: measured periods rise with mass but predicted periods stay near 3.5-5 fs",
      max(s.predicted_period_s(n, tau) for n in others) < 5e-15 < 2 * s.measured_period_s("N2"))
# Bond stiffness: k = mu*omega^2 (measured) against the gravity-balance form k = (n-2)*G*m1*m2/r^3.
g = s.g_small(tau)
qs = {n: s.balance_exponent_offset(n, g) for n in s.MOLECULES}
check("H2 gives q = 1 (n = 3), as fixed by the time ratio", abs(qs["H2"] - 1) < 1e-6)
check("measured stiffness of H2 is about 510 N/m", abs(s.measured_stiffness("H2") / 510 - 1) < 0.01)
check("KNOWN MISMATCH: one outward power law needs one q, but q spans over 50x across the six molecules",
      max(qs.values()) / min(qs.values()) > 50)
check("KNOWN MISMATCH: q falls steadily with bond length (no single exponent)",
      all(qs[a] > qs[b] for a, b in [("HF", "N2"), ("N2", "O2"), ("O2", "F2")]))
print("ALL PASSED")
