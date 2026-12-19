"""Stage-position terms for the mass-free diatomic fits. No masses appear anywhere here.

Every element sits on the periodic-order age ladder. The noble-gas rungs NOB divide the ladder into
stages. Three quantities describe an atom's place on it:

  levels(rank)  completed noble-gas rungs behind the atom: fission levels already spent in its core.
                Hydrogen has none. It only carries out the first level and has no surface fusion,
                so it carries no spent fuel and no fusion term anywhere in this module.
  phi(rank)     fraction of the way through the atom's current stage (H 0.5, Al 0.375 ... S 0.75).
  mid(rank)     4*phi*(1-phi): 1 in mid-stage, 0 at either end of a stage.

pair_term couples two atoms that both carry spent fuel and both sit mid-stage.
score/gap give the position-and-levels score used for the exchange-gap tests.
Findings recorded in test_stage_position.py (several of them documented failures).
"""
import csv
import os
import numpy as np

NOB = [0, 2, 10, 18, 36, 54, 86, 118]
DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data")
C_GAP = -0.10          # levels weight, fitted on the dipole data, reused unchanged on dissociation energy
N_A = 6.02214076e23


def levels(rank):
    return max(i for i in range(len(NOB) - 1) if NOB[i] < rank)


def phi(rank):
    s = levels(rank)
    return (rank - NOB[s]) / (NOB[s + 1] - NOB[s])


def mid(rank):
    p = phi(rank)
    return 4.0 * p * (1.0 - p)


def _v(f, x):
    return np.array([f(float(a)) for a in np.atleast_1d(x)])


def pair_term(ra, rb):
    return _v(levels, ra) * _v(mid, ra) * _v(levels, rb) * _v(mid, rb)


def score(rank, c=C_GAP):
    return phi(rank) + c * levels(rank)


def gap(ra, rb, c=C_GAP):
    return np.abs(_v(lambda x: score(x, c), ra) - _v(lambda x: score(x, c), rb))


def load_diatomics(path=None):
    rows = list(csv.DictReader(open(path or os.path.join(DATA, "diatomics_nist_cccbdb.csv"))))
    return dict(names=[x["molecule"] for x in rows],
                ra=np.array([float(x["age_rank_1"]) for x in rows]),
                rb=np.array([float(x["age_rank_2"]) for x in rows]),
                r=np.array([float(x["bond_length_pm"]) for x in rows]),
                k=np.array([float(x["stiffness_N_per_m"]) for x in rows]))


def load_observables(path=None):
    out = {}
    for x in csv.DictReader(open(path or os.path.join(DATA, "diatomics_dipole_dissociation.csv"))):
        out[x["molecule"]] = (float(x["dipole_D"]) if x["dipole_D"] != "" else None,
                              float(x["D298_kJ_per_mol"]) if x["D298_kJ_per_mol"] != "" else None)
    return out


def design(kind, d):
    o = np.ones(len(d["r"]))
    lr = np.log(d["r"])
    rp = np.log(d["ra"]) + np.log(d["rb"])
    if kind == "plain":
        return np.column_stack([o, lr, rp])
    if kind == "pair":
        return np.column_stack([o, lr, rp, pair_term(d["ra"], d["rb"])])
    raise ValueError(kind)


def miss(e):
    return float(np.exp(np.sqrt(np.mean(np.square(e)))))


def loo_errors(X, y):
    n = len(y)
    idx = np.arange(n)
    return np.array([y[i] - X[i] @ np.linalg.lstsq(X[idx != i], y[idx != i], rcond=None)[0] for i in range(n)])


def dipole_gap_fit(r, ra, rb, dip, power=1):
    """mu = A * r * gap(c)^power ; c on a grid, A in closed form. Returns (c, A)."""
    best = None
    for c in np.round(np.arange(-1.0, 1.0001, 0.05), 2):
        z = r * gap(ra, rb, c) ** power
        A = float(z @ dip / (z @ z))
        s = float(np.sum((dip - A * z) ** 2))
        if best is None or s < best[0]:
            best = (s, float(c), A)
    return best[1], best[2]
