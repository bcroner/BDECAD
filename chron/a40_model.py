"""
A=40 prototype for the mass-number-plus-age model.

Question tested: can mass number 40 plus an age coordinate stand in for the three
chemical identities found at mass 40 (potassium, argon, calcium)?

Setup
-----
* Argon-like and calcium-like atoms are terminal: they do not transmute again.
* A potassium-like atom ages along a band and transmutes when it reaches the band's end.
  Its remaining distance u (in Gyr of aging at unit speed) is exponentially distributed,
  because measured K-40 decay is exponential. This is an INPUT to the model, not a result.
* Destination (argon or calcium) is a function of the atom's age position only, since
  mass number and age are the only coordinates. Three rules are provided.

Neighbor coupling
-----------------
Every aging potassium atom speeds up in proportion to the density of aging neighbors:

    speed = 1 + kappa * rho * f(t)

kappa  fractional speed-up at natural density when every atom is still aging
rho    neighbor density relative to natural (natural = 1)
f(t)   fraction of potassium atoms still aging (mean-field: every atom feels the average)

With c = kappa * rho the equations have a closed form:

    f(t)       = 1 / ((1 + c) * exp(lam * t) - c)
    transmute  : t_i = ln((exp(lam * u_i) + c) / (1 + c)) / lam
    half-life  : t_half = ln((2 + c) / (1 + c)) / lam

Fingerprint: the early decay is faster, but the late-time slope is unchanged (still lam).

This file does not yet use the engine's lifespan formula (10 / mass ** 2.5); it works in
Gyr directly. The constants below are standard K-40 values, not outputs of the model.
"""
import math

import numpy as np

HALF_LIFE_GYR = 1.248            # K-40 total half-life, standard value
BRANCH_AR = 0.1072               # fraction of K-40 decays that end as Ar-40, standard value
LAM = math.log(2) / HALF_LIFE_GYR
ENGINE_LIFESPAN_A40 = 10.0 / 40 ** 2.5   # engine.MicroStar rule, engine units (unused below)


def draw_distances(n, rng):
    """Remaining aging distance to the end of the potassium band for n atoms."""
    return rng.exponential(1.0 / LAM, n)


def goes_to_argon(u, rule, comb=1000.0):
    """True where the atom ends as argon. Depends only on the age position u.

    far_end   argon is a contiguous sub-band at the far end of the potassium band
    near_end  argon is a contiguous sub-band at the near end
    comb      argon where frac(u * comb) < BRANCH_AR; a fine-grained alternation
    """
    if rule == "far_end":
        return u > -math.log(BRANCH_AR) / LAM
    if rule == "near_end":
        return u < -math.log(1.0 - BRANCH_AR) / LAM
    if rule == "comb":
        return (u * comb) % 1.0 < BRANCH_AR
    raise ValueError("unknown rule: " + rule)


def transmute_times(u, c):
    """Time at which each atom transmutes, given coupling strength c = kappa * rho."""
    return np.log((np.exp(LAM * u) + c) / (1.0 + c)) / LAM


def surviving_fraction(t, c):
    return 1.0 / ((1.0 + c) * np.exp(LAM * t) - c)


def half_life(c):
    return math.log((2.0 + c) / (1.0 + c)) / LAM


def argon_share_by_window(t, ar, edges):
    """Share of decays that end as argon within each time window."""
    out = []
    for lo, hi in zip(edges[:-1], edges[1:]):
        m = (t >= lo) & (t < hi)
        out.append(float(ar[m].mean()) if m.any() else float("nan"))
    return out


def max_kappa(delta_rho, limit=0.01):
    """Largest kappa allowed if two samples differing in neighbor density by delta_rho
    showed no change in initial decay rate beyond `limit` (the initial rate changes by
    kappa * delta_rho)."""
    return limit / delta_rho


if __name__ == "__main__":
    rng = np.random.default_rng(40)
    n = 400000
    u = draw_distances(n, rng)
    edges = [0.0, HALF_LIFE_GYR, 3 * HALF_LIFE_GYR, 6 * HALF_LIFE_GYR]

    print("Argon share of decays by time window (standard value %.4f, taken as constant)" % BRANCH_AR)
    print("windows (Gyr): " + ", ".join("%.2f-%.2f" % (a, b) for a, b in zip(edges[:-1], edges[1:])))
    t0 = transmute_times(u, 0.0)
    for rule, comb in (("far_end", 0), ("near_end", 0), ("comb", 1.0), ("comb", 10.0), ("comb", 1000.0)):
        shares = argon_share_by_window(t0, goes_to_argon(u, rule, comb or 1000.0), edges)
        label = rule if rule != "comb" else "comb x%g" % comb
        print("  %-11s" % label + "  ".join("%.3f" % s for s in shares))

    print("\nNeighbor coupling (c = kappa * rho):  half-life and fraction left after one natural half-life")
    for c in (0.0, 0.01, 0.1, 1.0, 10.0):
        print("  c=%-5g half-life %.4f Gyr  fraction left at 1.248 Gyr: %.4f"
              % (c, half_life(c), float(surviving_fraction(HALF_LIFE_GYR, c))))

    print("\nSimulated half-life check (c=1): %.4f Gyr vs closed form %.4f Gyr"
          % (float(np.median(transmute_times(u, 1.0))), half_life(1.0)))
