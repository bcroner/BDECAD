#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Frozen scoring for P014-P019 and the goal. Written before the ledger was read.

usage: python experiments/reset_round1.py dev|final [ledger.csv] [luo_rows.csv]
dev   : P014-P018 on DEV pairs only.
final : P019, the goal, and the finalists on SEALED pairs (run once).
"""
import hashlib, json, pathlib, sys
import numpy as np
import pandas as pd
from scipy.stats import spearmanr

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from chem import bond as B, ladder as L

SYM = ("H He Li Be B C N O F Ne Na Mg Al Si P S Cl Ar K Ca Sc Ti V Cr Mn Fe Co Ni Cu Zn Ga Ge As Se Br Kr "
       "Rb Sr Y Zr Nb Mo Tc Ru Rh Pd Ag Cd In Sn Sb Te I Xe Cs Ba La Ce Pr Nd Pm Sm Eu Gd Tb Dy Ho Er Tm Yb "
       "Lu Hf Ta W Re Os Ir Pt Au Hg Tl Pb Bi Po At Rn Fr Ra Ac Th Pa U Np Pu").split()
POS = {s: i + 1 for i, s in enumerate(SYM)}
POS["D"] = POS["T"] = 1


def norm(sym):
    return "H" if sym in ("D", "T") else sym


def pair_key(a, b):
    return "-".join(sorted([norm(a), norm(b)]))


def heavy(sym, mass):
    """Deuterium or tritium, printed as D, T or as H with mass number 2 or 3."""
    return sym in ("D", "T") or (sym == "H" and str(mass).split(".")[0] in ("2", "3"))


def is_sealed(key):
    return int(hashlib.sha256(key.encode()).hexdigest(), 16) % 5 in (0, 1)


def load(path):
    d = pd.read_csv(path, keep_default_na=False)
    d = d[(d.charge.astype(int) == 0) & (d.d0.astype(str) != "") & (d.qual == "") & (d.unit == "eV")].copy()
    d["pair"] = [pair_key(a, b) for a, b in zip(d.el1, d.el2)]
    d["heavy_iso"] = [heavy(a, m) or heavy(b, n) for a, m, b, n in zip(d.el1, d.a1, d.el2, d.a2)]
    d = d.sort_values(["heavy_iso", "crop"]).drop_duplicates("pair")
    d["D"] = d.d0.astype(float) * 96.485
    d["pa"] = [POS[norm(s)] for s in d.el1]
    d["pb"] = [POS[norm(s)] for s in d.el2]
    d["sealed"] = [is_sealed(k) for k in d.pair]
    d["hyd"] = [(x == 1) != (y == 1) for x, y in zip(d.pa, d.pb)]
    d["nonH"] = (d.pa > 1) & (d.pb > 1)
    return d.reset_index(drop=True)


# ---------- rules ----------
def lfp(p, ladder=L.LADDER):
    for i in range(1, len(ladder)):
        if p <= ladder[i]:
            w, q = ladder[i] - ladder[i - 1], p - ladder[i - 1]
            return i, w, q, q / w
    raise ValueError(p)


def d9_ladder(a, b, ladder):
    (la, _, _, fa), (lb, _, _, fb) = lfp(a, ladder), lfp(b, ladder)
    return (1 - abs(fa + fb - 1)) * (fa / la + fb / lb)


def nested_blocks():
    widths = [L.LADDER[i] - L.LADDER[i - 1] for i in range(1, len(L.LADDER))]
    out = [[widths[0]]]
    for k in range(1, len(widths)):
        prev, d = list(out[-1]), widths[k] - widths[k - 1]
        if d > 0:
            prev = prev[:1] + [d] + prev[1:]
        out.append(prev)
    return out


BLOCKS = nested_blocks()


def block(p):
    l, w, q, f = lfp(p)
    start = 0
    for j, n in enumerate(BLOCKS[l - 1]):
        if start < q <= start + n:
            return dict(l=l, w=w, q=q, f=f, index=j, size=n, pos=q - start, end=q == start + n)
        start += n
    raise ValueError(p)


def d9(a, b):
    return B.strength_d9(L.Species(a, 0), L.Species(b, 0))


def d10(a, b):
    return B.strength_d10(L.Species(a, 0), L.Species(b, 0))


def nest(a, b):
    x, y = block(a), block(b)
    ea = 0.0 if x["end"] else x["pos"] / x["size"]
    eb = 0.0 if y["end"] else y["pos"] / y["size"]
    if ea == 0 or eb == 0:
        return 0.0
    return (1 - abs(ea + eb - 1)) * (ea / x["l"] + eb / y["l"])


def depth_factor(p):
    x = block(p)
    return 1 - x["q"] / x["w"] if x["end"] else 1.0


def depth(a, b):
    return d9(a, b) * depth_factor(a) * depth_factor(b)


def h_d5(p):
    l, _, _, f = lfp(p)
    return f / l


def h_d10(p):
    return B.strength_d10_hydrogen(L.Species(p, 0))


RULES = {"D9": d9, "D10": d10, "NEST": nest, "DEPTH": depth}


def rho(score, value):
    return float(spearmanr(score, value)[0])


def score(rule, df):
    return np.array([rule(a, b) for a, b in zip(df.pa, df.pb)])


# ---------- stages ----------
def dev(d):
    x = d[~d.sealed & d.nonH]
    out = {"n_dev_nonH": len(x), "rho": {k: rho(score(r, x), x.D) for k, r in RULES.items()}}

    base = (2, 10, 18, 36, 54, 86)
    shifts = {}
    for k in (-4, -3, -2, -1, 1, 2, 3, 4):
        lad = (0,) + tuple(sorted({b + k for b in base if b + k >= 1})) + (118,)
        shifts[k] = rho([d9_ladder(a, b, lad) for a, b in zip(x.pa, x.pb)], x.D)
    rng = np.random.default_rng(0)
    rand = np.array([
        rho([d9_ladder(a, b, lad) for a, b in zip(x.pa, x.pb)], x.D)
        for lad in ((0,) + tuple(sorted(int(v) for v in rng.choice(np.arange(1, 118), 6, replace=False))) + (118,)
                    for _ in range(5000))
    ])
    real = out["rho"]["D9"]
    out["P014"] = {"noble": real, "best_shift": max(shifts.values()), "shifts": shifts,
                   "random_beaten": float(np.mean(real > rand)), "random_max": float(np.nanmax(rand)),
                   "random_median": float(np.nanmedian(rand)),
                   "pass": bool(real > max(shifts.values()) and np.mean(real > rand) > 0.99)}

    region = set(range(30, 36)) | set(range(48, 54)) | set(range(80, 86))
    t = x[x.pa.isin(region) | x.pb.isin(region)]
    gain_all = out["rho"]["D10"] - out["rho"]["D9"]
    gain_sub = rho(score(d10, t), t.D) - rho(score(d9, t), t.D)
    out["P015"] = {"gain_all": gain_all, "n_region": len(t), "gain_region": gain_sub,
                   "pass": bool(gain_all >= 0.03 and gain_sub >= 0.10)}
    out["P016"] = {"nest": out["rho"]["NEST"], "d10": out["rho"]["D10"],
                   "pass": bool(out["rho"]["NEST"] >= out["rho"]["D10"] + 0.02)}

    ends = x[[block(a)["end"] or block(b)["end"] for a, b in zip(x.pa, x.pb)]]
    r_dep, r_ten = rho(score(depth, ends), ends.D), rho(score(d10, ends), ends.D)
    out["P017"] = {"depth": out["rho"]["DEPTH"], "d10": out["rho"]["D10"], "n_block_end": len(ends),
                   "depth_block_end": r_dep, "d10_block_end": r_ten,
                   "pass": bool(out["rho"]["DEPTH"] >= out["rho"]["D10"] + 0.01 and r_dep >= r_ten)}

    h = d[~d.sealed & d.hyd]
    partner = [a if a > 1 else b for a, b in zip(h.pa, h.pb)]
    r5, r10 = rho([h_d5(p) for p in partner], h.D), rho([h_d10(p) for p in partner], h.D)
    out["P018"] = {"n": len(h), "d5": r5, "d10_h": r10, "pass": bool(r10 >= r5 + 0.02)}
    return out


def features(p):
    x = block(p)
    return [x["l"], x["w"], x["q"], x["f"], x["index"], x["size"], x["pos"]]


def additive(train, test):
    elements = sorted(set(train.pa) | set(train.pb) | set(test.pa) | set(test.pb))
    col = {e: i + 1 for i, e in enumerate(elements)}

    def design(df):
        m = np.zeros((len(df), len(elements) + 1))
        m[:, 0] = 1
        for i, (a, b) in enumerate(zip(df.pa, df.pb)):
            m[i, col[a]] += 1
            m[i, col[b]] += 1
        return m

    A = design(train)
    pen = np.eye(A.shape[1])
    pen[0, 0] = 0
    w = np.linalg.solve(A.T @ A + pen, A.T @ train.D.values)
    return design(test) @ w


def forest(train, test):
    from sklearn.ensemble import RandomForestRegressor
    Xab = np.array([features(a) + features(b) for a, b in zip(train.pa, train.pb)])
    Xba = np.array([features(b) + features(a) for a, b in zip(train.pa, train.pb)])
    model = RandomForestRegressor(n_estimators=500, random_state=0)
    model.fit(np.vstack([Xab, Xba]), np.concatenate([train.D.values, train.D.values]))
    Tab = np.array([features(a) + features(b) for a, b in zip(test.pa, test.pb)])
    Tba = np.array([features(b) + features(a) for a, b in zip(test.pa, test.pb)])
    return (model.predict(Tab) + model.predict(Tba)) / 2


def noise_floor(d, luo_path):
    luo = pd.read_csv(luo_path)
    ref = {}
    for a, b, v in zip(luo.a, luo.b, luo.D):
        ref[pair_key(a, b)] = float(v)
    diff = [abs(v - ref[k]) for k, v in zip(d.pair, d.D) if k in ref]
    return float(np.mean(diff)), float(np.median(diff)), len(diff)


def final(d, luo_path):
    tr, te = d[~d.sealed & d.nonH], d[d.sealed & d.nonH]
    pred = {"dev_mean": np.full(len(te), tr.D.mean()), "element_table": additive(tr, te),
            "ladder_forest": forest(tr, te)}
    for name, rule in RULES.items():
        s = score(rule, tr)
        slope, icpt = np.polyfit(s, tr.D.values, 1)
        pred[name] = icpt + slope * score(rule, te)
    out = {"n_dev": len(tr), "n_sealed": len(te),
           "sealed": {k: {"mae": float(np.mean(np.abs(v - te.D.values))),
                          "rho": None if k == "dev_mean" else rho(v, te.D)} for k, v in pred.items()}}
    mean_diff, median_diff, n = noise_floor(d, luo_path)
    out["experiment_noise"] = {"mean_abs_diff": mean_diff, "median_abs_diff": median_diff, "n_shared": n}
    best = min((k for k in pred if k != "element_table" and k != "dev_mean"), key=lambda k: out["sealed"][k]["mae"])
    out["P019"] = {"pass": bool(out["sealed"]["ladder_forest"]["mae"] <= out["sealed"]["element_table"]["mae"])}
    out["goal"] = {"bar": 2 * mean_diff, "best_position_only": best,
                   "best_mae": out["sealed"][best]["mae"],
                   "got_it": bool(out["sealed"][best]["mae"] <= 2 * mean_diff)}
    return out


if __name__ == "__main__":
    stage = sys.argv[1]
    ledger = sys.argv[2] if len(sys.argv) > 2 else ROOT / "data" / "hh_ledger.csv"
    data = load(ledger)
    result = dev(data) if stage == "dev" else final(data, sys.argv[3])
    print(json.dumps(result, indent=1))
