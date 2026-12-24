"""Mass-free bond stiffness: ln k = c0 + c1 ln r + c2 * [f(rank_a) + f(rank_b)].

Inputs are bond length and the two ladder ranks only.  No mass number enters,
so isotopologues of one pair (H2/D2, 12CO/13CO) get identical predictions, as
measured (D2/H2 stiffness 1.035x, 13CO/12CO 0.99998x).  f is a Box-Cox
transform of the rank, f(x) = (x**lam - 1)/lam, lam = 0 meaning ln x (the plain
rank product).  Coefficients are fitted from data/diatomics_nist_cccbdb.csv at
import time, nothing is hard-coded.  Descriptive fit, not a force law.
"""
import math
import numpy as np
import bond_core_fit as _d

LAMBDAS = [None] + [x for x in np.arange(-3.0, 1.01, 0.25)]   # None = fixed lam 0 (rank product)

def f_age(rank, lam):
    rank = np.asarray(rank, float)
    return np.log(rank) if (lam is None or abs(lam) < 1e-9) else (rank ** lam - 1.0) / lam

def _design(r_m, ra, rb, lam):
    r_m, ra, rb = (np.asarray(x, float) for x in (r_m, ra, rb))
    return np.column_stack([np.ones(r_m.shape), np.log(r_m * 1e12), f_age(ra, lam) + f_age(rb, lam)])

def fit(r_m, ra, rb, k, lam):
    X = _design(r_m, ra, rb, lam); y = np.log(k)
    c = np.linalg.lstsq(X, y, rcond=None)[0]
    return c, float(np.sqrt(np.mean((y - X @ c) ** 2)))

def fit_best(r_m, ra, rb, k, lams=LAMBDAS):
    best = None
    for lam in lams:
        c, e = fit(r_m, ra, rb, k, lam)
        if best is None or e < best[0]: best = (e, lam, c)
    return best[1], best[2]

def predict_k(r_m, ra, rb, lam, c):
    """Stiffness in N/m from bond length (m) and the two ladder ranks only."""
    return np.exp(_design(r_m, ra, rb, lam) @ c)

def _miss(e): return math.exp(float(np.sqrt(np.mean(np.square(e)))))

def score(lams=LAMBDAS):
    """Typical miss factor: fit, leave-one-out, and leave-all-hydrogen-molecules-out."""
    r, ra, rb, k = _d.r, _d.ra, _d.rb, _d.k; n = len(r); idx = np.arange(n)
    lam, c = fit_best(r, ra, rb, k, lams)
    fit_x = _miss(np.log(k) - np.log(predict_k(r, ra, rb, lam, c)))
    loo = []
    for t in idx:
        tr = idx != t; l2, c2 = fit_best(r[tr], ra[tr], rb[tr], k[tr], lams)
        loo.append(math.log(k[t]) - math.log(predict_k(r[t:t+1], ra[t:t+1], rb[t:t+1], l2, c2)[0]))
    h = (ra == 1) | (rb == 1); l3, c3 = fit_best(r[~h], ra[~h], rb[~h], k[~h], lams)
    hx = _miss(np.log(k[h]) - np.log(predict_k(r[h], ra[h], rb[h], l3, c3)))
    return dict(lam=lam, coef=c, fit=fit_x, loo=_miss(loo), hydrogen_out=hx, n=n)

if __name__ == "__main__":
    for lab, lams in (("rank product (lam 0)", [None]), ("Box-Cox, lam fitted", LAMBDAS)):
        s = score(lams); print("%-24s lam=%s coef=%s fit %.2fx  LOO %.2fx  hydrogen-out %.2fx  (n=%d)" % (lab, s["lam"], np.round(s["coef"], 2), s["fit"], s["loo"], s["hydrogen_out"], s["n"]))
