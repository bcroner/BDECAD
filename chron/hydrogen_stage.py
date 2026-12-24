"""Stage-position terms for bond stiffness, with a hydrogen core form.

Everything is built from the age ladder alone (see stage_position.py): a partner's
position in its stage, phi, and the stage width.  No tabulated element properties.

Two pair-level terms, each summed over BOTH partners and zero for stages narrower
than WIDE (so zero for hydrogen):
  hump(x)  = 4 phi (1 - phi)          misses peak mid-stage in wide stages
  early(x) = 1 if phi < EARLY_CUT     the first tenth of a wide stage (K, Rb, Cs ...)
They are fitted on all 123 diatomics together with the plain law
  ln k = c0 + c1 ln r(pm) + c2 (ln ra + ln rb)
and then reused unchanged inside the hydrogen core form
  ln[k (r - Rc)^3] = a + b ln(partner rank) + BETA_HUMP g_hump + BETA_EARLY g_early
  Rc = kappa (1 - rank^-gamma),  kappa, gamma from a grid, a and b fitted on hydrides.

Choices made after looking at data (be honest about them): the width-18 gate and the
hump shape came from the 20 in-set hydrides; EARLY_CUT was picked by leave-one-out
among six variants on the 123 molecules, where only four molecules (K2, KCl, KBr,
KI) activate it.  No hydride is in that fit, so K/Rb/Cs hydrides are a transfer test.
"""
import os
import numpy as np
import stage_position as sp

WIDE = 18
EARLY_CUT = 0.10
GRID = [(k, g) for k in range(0, 62, 2) for g in (0.5, 1.0, 2.0)]


def width(rank):
    s = sp.levels(rank)
    return sp.NOB[s + 1] - sp.NOB[s]


def hump(rank):
    return sp.mid(rank) if width(rank) >= WIDE else 0.0


def early(rank, cut=EARLY_CUT):
    return 1.0 if (width(rank) >= WIDE and sp.phi(rank) < cut) else 0.0


def pair_features(ra, rb):
    ra = np.atleast_1d(ra); rb = np.atleast_1d(rb)
    h = np.array([hump(a) + hump(b) for a, b in zip(ra, rb)])
    e = np.array([early(a) + early(b) for a, b in zip(ra, rb)])
    return h, e


def fit_pair(d=None):
    """Plain law plus hump and early terms on all diatomics. Returns coef [c0,c1,c2,b_hump,b_early]."""
    d = d or sp.load_diatomics()
    X = design_pair(d)
    return np.linalg.lstsq(X, np.log(d["k"]), rcond=None)[0]


def design_pair(d):
    h, e = pair_features(d["ra"], d["rb"])
    return np.column_stack([sp.design("plain", d), h, e])


def core_radius(rank, kappa, gamma):
    return kappa * (1.0 - rank ** -gamma)


def fit_hydrogen_core(r_pm, partner_rank, ln_k, beta_hump, beta_early):
    """Grid over (kappa, gamma); a, b by least squares; terms fixed at the pair-level values."""
    r = np.asarray(r_pm, float); rk = np.asarray(partner_rank, float); y = np.asarray(ln_k, float)
    gh = np.array([hump(x) for x in rk]); ge = np.array([early(x) for x in rk])
    best = None
    for kap, gm in GRID:
        R = core_radius(rk, kap, gm)
        if np.any(r - R < 20):
            continue
        z = y + 3 * np.log(r - R) - beta_hump * gh - beta_early * ge
        X = np.column_stack([np.ones(len(r)), np.log(rk)])
        b = np.linalg.lstsq(X, z, rcond=None)[0]; s = np.sum((z - X @ b) ** 2)
        if best is None or s < best[0]:
            best = (s, kap, gm, b)
    _, kap, gm, b = best

    def predict(r2, rk2):
        r2 = np.atleast_1d(np.asarray(r2, float)); rk2 = np.atleast_1d(np.asarray(rk2, float))
        g1 = np.array([hump(x) for x in rk2]); g2 = np.array([early(x) for x in rk2])
        return b[0] + b[1] * np.log(rk2) + beta_hump * g1 + beta_early * g2 - 3 * np.log(r2 - core_radius(rk2, kap, gm))
    predict.params = (kap, gm, b)
    return predict
