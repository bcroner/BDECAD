#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Reset round 2 (P020-P022). Ladder-only models.

usage: python experiments/reset_round2.py dev
       python experiments/reset_round2.py final luo_rows.csv      (run once; also runs round 1 final)
"""
import json
import pathlib
import sys
import numpy as np
import pandas as pd

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R

SPECIES = ["level", "fill", "pull", "bindex", "bfill", "cap", "outer", "end"]
WIDTHS = [0.5, 1.0, 2.0, 4.0]
RIDGES = [0.03, 0.1, 0.3, 1.0]


def species(p):
    x = R.block(p)
    first = R.BLOCKS[x["l"] - 1][0]
    return {
        "level": x["l"], "fill": x["f"], "pull": x["f"] / x["l"], "bindex": x["index"],
        "bfill": x["pos"] / x["size"], "cap": min(x["pos"], x["size"] - x["pos"]),
        "outer": (first if x["index"] > 0 else 0) + x["pos"], "end": float(x["end"]),
    }


def pair_library(df):
    cols = {}
    A = [species(p) for p in df.pa]
    B = [species(p) for p in df.pb]
    for z in SPECIES:
        a = np.array([s[z] for s in A], float)
        b = np.array([s[z] for s in B], float)
        cols[f"{z}_sum"] = a + b
        cols[f"{z}_diff"] = np.abs(a - b)
        cols[f"{z}_prod"] = a * b
        cols[f"{z}_min"] = np.minimum(a, b)
        cols[f"{z}_max"] = np.maximum(a, b)
    for name, rule in R.RULES.items():
        cols[f"rule_{name}"] = R.score(rule, df)
    la = np.array([s["level"] for s in A], float)
    lb = np.array([s["level"] for s in B], float)
    fa = np.array([s["fill"] for s in A])
    fb = np.array([s["fill"] for s in B])
    cap = np.minimum([s["cap"] for s in A], [s["cap"] for s in B])
    cols["inv_root_levels"] = 1 / np.sqrt(la * lb)
    cols["off_complement"] = np.abs(fa + fb - 1)
    cols["capmin_over_levels"] = cap / np.sqrt(la * lb)
    cols["pull_diff_sq"] = cols["pull_diff"] ** 2
    return pd.DataFrame(cols)


def folds(n, k=10):
    return np.array_split(np.random.default_rng(0).permutation(n), k)


def ols(Xtr, ytr, Xte):
    A = np.column_stack([np.ones(len(Xtr)), Xtr])
    w = np.linalg.lstsq(A, ytr, rcond=None)[0]
    return np.column_stack([np.ones(len(Xte)), Xte]) @ w


def cv_mae(predict, n, y):
    err = np.empty(n)
    for test in folds(n):
        train = np.setdiff1d(np.arange(n), test)
        err[test] = np.abs(predict(train, test) - y[test])
    return float(err.mean())


def forward_select(X, y):
    n = len(y)
    chosen, trail = [], []
    best = cv_mae(lambda tr, te: np.full(len(te), y[tr].mean()), n, y)
    trail.append({"term": "constant", "cv_mae": best})
    while len(chosen) < 8:
        scores = {}
        for c in X.columns:
            if c in chosen:
                continue
            M = X[chosen + [c]].to_numpy()
            scores[c] = cv_mae(lambda tr, te: ols(M[tr], y[tr], M[te]), n, y)
        c = min(scores, key=scores.get)
        gain = best - scores[c]
        trail.append({"term": c, "cv_mae": scores[c], "kept": bool(gain >= 2.0)})
        if gain < 2.0:
            break
        chosen.append(c)
        best = scores[c]
    return chosen, trail


def zmatrix(positions):
    return np.array([[species(p)[z] for z in SPECIES] for p in positions], float)


class Kernel:
    def __init__(self, width, ridge):
        self.width, self.ridge = width, ridge

    def _k(self, U, V):
        d2 = (((U[:, None, :] - V[None, :, :]) / self.scale) ** 2).sum(-1)
        return np.exp(-d2 / (2 * self.width ** 2 * len(SPECIES)))

    def gram(self, P, Q):
        a, b = zmatrix(P.pa), zmatrix(P.pb)
        c, d = zmatrix(Q.pa), zmatrix(Q.pb)
        return 0.5 * (self._k(a, c) * self._k(b, d) + self._k(a, d) * self._k(b, c))

    def fit_predict(self, train, test):
        Z = zmatrix(np.concatenate([train.pa.values, train.pb.values]))
        self.scale = np.where(Z.std(0) > 0, Z.std(0), 1.0)
        mu = train.D.mean()
        K = self.gram(train, train)
        scale = np.mean(np.diag(K))
        alpha = np.linalg.solve(K + self.ridge * scale * np.eye(len(train)), train.D.values - mu)
        return mu + self.gram(test, train) @ alpha


def tune_kernel(tr):
    y = tr.D.values
    scores = {}
    for w in WIDTHS:
        for r in RIDGES:
            scores[(w, r)] = cv_mae(lambda i, j: Kernel(w, r).fit_predict(tr.iloc[i], tr.iloc[j]), len(tr), y)
    best = min(scores, key=scores.get)
    return best, scores[best]


def dev(d):
    tr = d[~d.sealed & d.nonH].reset_index(drop=True)
    y = tr.D.values
    X = pair_library(tr)
    chosen, trail = forward_select(X, y)
    (w, r), kcv = tune_kernel(tr)
    d10 = X[["rule_D10"]].to_numpy()

    def forest_cv(i, j):
        return R.forest(tr.iloc[i], tr.iloc[j])

    return {
        "n": len(tr), "library_size": X.shape[1], "trail": trail, "chosen": chosen,
        "kernel": {"width": w, "ridge": r, "cv_mae": kcv},
        "cv_mae": {
            "mean": trail[0]["cv_mae"],
            "D10": cv_mae(lambda i, j: ols(d10[i], y[i], d10[j]), len(tr), y),
            "element_table": cv_mae(lambda i, j: R.additive(tr.iloc[i], tr.iloc[j]), len(tr), y),
            "ladder_forest": cv_mae(forest_cv, len(tr), y),
        },
    }


def models(chosen, width, ridge):
    def linear(cols):
        def run(tr, te):
            return ols(pair_library(tr)[cols].to_numpy(), tr.D.values, pair_library(te)[cols].to_numpy())
        return run
    return {
        "dev_mean": lambda tr, te: np.full(len(te), tr.D.mean()),
        "element_table": R.additive,
        "D10": linear(["rule_D10"]),
        "selected_terms": linear(chosen),
        "kernel": lambda tr, te: Kernel(width, ridge).fit_predict(tr, te),
        "ladder_forest": R.forest,
    }


def final(d, luo_path, settings):
    tr = d[~d.sealed & d.nonH].reset_index(drop=True)
    te = d[d.sealed & d.nonH].reset_index(drop=True)
    M = models(settings["chosen"], settings["kernel"]["width"], settings["kernel"]["ridge"])
    out = {"round1": R.final(d, luo_path), "n_dev": len(tr), "n_sealed": len(te), "sealed": {}, "predictions": {}}
    for name, run in M.items():
        p = run(tr, te)
        out["predictions"][name] = [float(v) for v in p]
        out["sealed"][name] = {"mae": float(np.mean(np.abs(p - te.D.values))),
                               "median_abs": float(np.median(np.abs(p - te.D.values))),
                               "rho": None if name == "dev_mean" else R.rho(p, te.D)}
    s = out["sealed"]
    out["P020"] = {"gain_over_D10": s["D10"]["mae"] - s["selected_terms"]["mae"],
                   "pass": bool(s["D10"]["mae"] - s["selected_terms"]["mae"] >= 10)}
    out["P021"] = {"pass": bool(s["kernel"]["mae"] <= s["element_table"]["mae"])}

    everything = d[d.nonH].reset_index(drop=True)
    elements = pd.Series(np.concatenate([everything.pa, everything.pb])).value_counts()
    errors = {name: [] for name in M}
    held = 0
    for e, count in elements.items():
        mask = (everything.pa == e) | (everything.pb == e)
        if mask.sum() < 3:
            continue
        held += 1
        a, b = everything[~mask].reset_index(drop=True), everything[mask].reset_index(drop=True)
        for name, run in M.items():
            errors[name].extend(np.abs(run(a, b) - b.D.values))
    mae = {k: float(np.mean(v)) for k, v in errors.items()}
    ladder = min((k for k in M if k not in ("dev_mean", "element_table")), key=mae.get)
    out["P022"] = {"elements_held_out": held, "mae": mae, "best_ladder": ladder,
                   "pass": bool(mae["element_table"] - mae[ladder] >= 10)}
    bar = out["round1"]["goal"]["bar"]
    best = min((k for k in M if k not in ("dev_mean", "element_table")), key=lambda k: s[k]["mae"])
    out["goal"] = {"bar": bar, "best_position_only": best, "best_mae": s[best]["mae"],
                   "got_it": bool(s[best]["mae"] <= bar)}
    return out


if __name__ == "__main__":
    here = R.ROOT
    data = R.load(here / "data" / "hh_ledger.csv")
    if sys.argv[1] == "dev":
        res = dev(data)
        (here / "results" / "round2_dev.json").write_text(json.dumps(res, indent=1))
    else:
        settings = json.loads((here / "results" / "round2_dev.json").read_text())
        res = final(data, sys.argv[2], settings)
        (here / "results" / "final_sealed.json").write_text(json.dumps(res, indent=1))
        res = {k: v for k, v in res.items() if k != "predictions"}
    print(json.dumps(res, indent=1))
