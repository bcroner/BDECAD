"""
Scale constants for the stars-as-atoms mapping: Sun <-> carbon-12 atom.

The model keeps only dimensionless ratios between the two scales. SI numbers are read once
below to form the ratios and are not used afterwards.

    MASS_RATIO    Sun's mass over a carbon-12 atom's mass
    LENGTH_RATIO  Sun's radius over a carbon atom's radius
    time ratio    free: fixed later by one measured atomic time, then tested on others

Mapping: small-scale quantity = large-scale quantity / ratio. For Newtonian gravity to keep
its form across the mapping, the gravitational constant at the small scale must be

    G_small = G * MASS_RATIO * TIME_RATIO**2 / LENGTH_RATIO**3

Choices that matter:
* No tabulated atomic radius is used. Atomic size comes from a measured spacing: the nearest
  carbon-to-carbon distance in diamond (X-ray diffraction, lattice constant 356.683 pm,
  spacing = a * sqrt(3) / 4). Atoms are taken as touching spheres, so radius = spacing / 2.
* The Sun's mass in kg is only as good as G (about 5 digits), so quote at most 4 digits.
"""

M_SUN_KG = 1.98847e30                      # solar mass
R_SUN_M = 6.957e8                          # IAU nominal solar radius
M_C12_KG = 12 * 1.66053906660e-27          # carbon-12: 12 atomic mass units
DIAMOND_LATTICE_M = 356.683e-12            # measured, X-ray diffraction
R_C_M = DIAMOND_LATTICE_M * 3 ** 0.5 / 4 / 2   # half the nearest-neighbor spacing
G_SI = 6.67430e-11

MASS_RATIO = M_SUN_KG / M_C12_KG
LENGTH_RATIO = R_SUN_M / R_C_M


def g_small(time_ratio, g_large=G_SI):
    """Gravitational constant at the small scale for a given time ratio."""
    return g_large * MASS_RATIO * time_ratio ** 2 / LENGTH_RATIO ** 3


def kepler_period(a, m, g):
    """Orbital period of a small body around mass m at distance a."""
    return 6.283185307179586 * (a ** 3 / (g * m)) ** 0.5


# ---- Time ratio, fixed by ONE measured atomic time -------------------------------------------
# Measured fundamental vibration wavenumbers (cm^-1) and bond lengths (pm) of diatomic molecules,
# and the mass numbers of their two atoms. Standard spectroscopy values, rounded.
MOLECULES = {
    #       wavenumber, bond pm, mass numbers
    "H2": (4161.1, 74.14, (1, 1)),
    "HF": (3961.4, 91.68, (1, 19)),
    "N2": (2330.0, 109.77, (14, 14)),
    "CO": (2143.3, 112.83, (12, 16)),
    "O2": (1556.4, 120.75, (16, 16)),
    "F2": (891.8, 141.19, (19, 19)),
}
C_CM_PER_S = 2.99792458e10
PI2 = 6.283185307179586


def measured_period_s(name):
    return 1.0 / (C_CM_PER_S * MOLECULES[name][0])


def big_scale_period_s(name):
    """Large-scale time paired with a bond: the Keplerian orbital period of the two matching
    stars, each of mass (mass number / 12) solar masses, at the scaled bond length.
    (An assumption of this module: one vibration corresponds to one orbit.)"""
    _, bond_pm, (m1, m2) = MOLECULES[name]
    a = bond_pm * 1e-12 * LENGTH_RATIO
    m = (m1 + m2) * M_SUN_KG / 12.0
    return PI2 * (a ** 3 / (G_SI * m)) ** 0.5


def fix_time_ratio(reference="H2"):
    """Time ratio that makes the reference molecule reproduce its measured vibration period."""
    return big_scale_period_s(reference) / measured_period_s(reference)


def predicted_period_s(name, time_ratio):
    return big_scale_period_s(name) / time_ratio


if __name__ == "__main__":
    print("MASS_RATIO   %.4g" % MASS_RATIO)
    print("LENGTH_RATIO %.4g" % LENGTH_RATIO)
    tau = fix_time_ratio("H2")
    print("time ratio fixed by H2 vibration (%.4g fs): %.4g" % (measured_period_s("H2") * 1e15, tau))
    print("G_small at that time ratio: %.4g (SI units)" % g_small(tau))
    print("\n%-4s %12s %12s %8s" % ("", "measured fs", "predicted fs", "ratio"))
    for name in MOLECULES:
        meas, pred = measured_period_s(name) * 1e15, predicted_period_s(name, tau) * 1e15
        print("%-4s %12.3f %12.3f %8.2f" % (name, meas, pred, pred / meas))


# ---- Bond stiffness ---------------------------------------------------------------------------
# Two bodies held at rest separation r0 by gravity (inward) against an outward push that falls
# off as r**-n:   F(r) = -G*m1*m2/r**2 + A*r**-n,   zero at r0.
# Pure gravity alone has NEGATIVE curvature (V'' = -2*G*m1*m2/r**3): it cannot hold a bond. The
# restoring stiffness comes from the balance:
#       k = dF/dr evaluated at r0, with sign flipped = (n - 2) * G*m1*m2 / r0**3
# Measured stiffness is k = mu * omega**2 (reduced mass times angular frequency squared), which
# uses only the measured vibration wavenumber and the mass numbers.
U_KG = 1.66053906660e-27


def measured_stiffness(name):
    """k = mu * omega^2, in N/m, from the measured vibration."""
    wn, _, (a, b) = MOLECULES[name]
    mu = a * b / (a + b) * U_KG
    return mu * (PI2 * C_CM_PER_S * wn) ** 2


def gravity_gradient(name, g):
    """G*m1*m2/r0^3, the gravitational stiffness scale, in N/m."""
    _, bond_pm, (a, b) = MOLECULES[name]
    return g * a * b * U_KG ** 2 / (bond_pm * 1e-12) ** 3


def balance_exponent_offset(name, g):
    """q = k / (G*m1*m2/r0^3) = n - 2. One power-law outward push for all bonds needs one q."""
    return measured_stiffness(name) / gravity_gradient(name, g)


if __name__ == "__main__":
    g = g_small(fix_time_ratio("H2"))
    print("\n%-4s %10s %10s %8s" % ("", "k (N/m)", "G m1m2/r3", "q=n-2"))
    for name in MOLECULES:
        print("%-4s %10.1f %10.1f %8.4f" % (name, measured_stiffness(name),
                                           gravity_gradient(name, g),
                                           balance_exponent_offset(name, g)))
