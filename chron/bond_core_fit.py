"""Age-dependent core model for bond stiffness (read data/diatomics_nist_cccbdb.csv).

MASS-FREE: the fitted target is ln(k * r^3), with no mass number anywhere in the model. Measured
isotopologues of one pair (H2/D2, 12CO/13CO) have the same stiffness at the same age and bond length,
so mass number is inertia only (it turns frequency into stiffness in the measurement) and age plus
separation set the spring. The mass-normalised target and the mass13 core variant were removed.


Source of the data: NIST CCCBDB experimental diatomic constants (ref 2007Iri:389), fundamental
= we - 2 wexe + 3.25 weye; bond length from the rotational constant Be (the conversion constant
carries Planck's h, a spectroscopy measurement); stiffness k = mu * omega^2 with mu from MASS
NUMBERS only. Br2 is not in that table and is left out.

Model: two cores that cannot merge, radius R_i = kappa / rank_i**gamma (rank = age ladder position,
age_ladder.py). Fuel trapped in the gap pushes outward as 1/gap**p, gravity pulls inward as 1/r**2.
Balance at the bond length gives a stiffness k = q * G'/r^3 with q = p*r/(r - Rc) - 2 (G' is one fitted constant, no mass).
G is free (it is the time ratio). Fit p, kappa, gamma; compare with models that have no age term.
Run:  python3 -B bond_core_fit.py
"""
import csv, math, os
import numpy as np
U = 1.66053906660e-27
here = os.path.dirname(os.path.abspath(__file__))
rows = list(csv.DictReader(open(os.path.join(here, "data", "diatomics_nist_cccbdb.csv"))))
names = [q["molecule"] for q in rows]
ra = np.array([float(q["age_rank_1"]) for q in rows]); rb = np.array([float(q["age_rank_2"]) for q in rows])
r = np.array([float(q["bond_length_pm"]) for q in rows]) * 1e-12
k = np.array([float(q["stiffness_N_per_m"]) for q in rows])
logbase = np.log(k * r**3)   # no mass; ln G is absorbed in the fitted constant
P = np.linspace(1.5, 14, 126); K = np.linspace(0, 80, 161) * 1e-12

def core(model, g):
    return {"fixed": 2 * np.ones(len(r)), "age": ra**(-g) + rb**(-g)}[model]

def fit(idx, model, gams):
    best = (1e9, None, None)
    for g in gams:
        c = core(model, g)[idx]; ri = r[idx]
        Rc = K[None, :, None] * c[None, None, :]
        with np.errstate(all="ignore"):
            q = P[:, None, None] * ri / (ri - Rc) - 2
        ok = np.all((Rc < 0.98 * ri) & (q > 0), axis=2)
        res = logbase[idx] - np.log(np.where(q > 0, q, 1))
        lg = res.mean(axis=2, keepdims=True)
        rms = np.sqrt(((res - lg) ** 2).mean(axis=2)); rms[~ok] = 1e9
        i, j = np.unravel_index(np.argmin(rms), rms.shape)
        if rms[i, j] < best[0]: best = (rms[i, j], (P[i], K[j] * 1e12, g), float(lg[i, j, 0]))
    return best

def loo_error(model, gams):
    n = len(r); errs = []
    for t in range(n):
        tr = np.array([i for i in range(n) if i != t]); f = fit(tr, model, gams)
        p, kap, g = f[1]; Rc = kap * 1e-12 * core(model, g)[t]
        q = p * r[t] / (r[t] - Rc) - 2
        errs.append(logbase[t] - f[2] - math.log(q) if q > 0 and Rc < r[t] else float("nan"))
    return np.array(errs)

if __name__ == "__main__":
    lg = logbase.mean(); print("no-fuel null (one exponent): fit factor x%.2f" % math.exp(np.sqrt(((logbase - lg) ** 2).mean())))
    for model, gams in (("fixed", [0]), ("age", list(np.linspace(-1, 3, 41)))):
        f = fit(np.arange(len(r)), model, gams); e = loo_error(model, gams)
        print("%-7s fit factor x%.2f  leave-one-out factor x%.2f (n_valid=%d)  p=%.2f kappa=%.1f pm gamma=%.2f" %
              (model, math.exp(f[0]), math.exp(np.sqrt(np.nanmean(e**2))), int(np.sum(~np.isnan(e))), *f[1]))
