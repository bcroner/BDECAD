#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Reset round 4 (P024) and the single SEALED run, which scores rounds 1-4 together.

usage: python experiments/reset_round4.py dev
       python experiments/reset_round4.py final luo_rows.csv      (run once)
"""
import json
import pathlib
import sys

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R
import reset_round2 as R2
import reset_round3 as R3


class Kernel3(R3.Kernel2):
    def __init__(self, width, ridge, single=0.0, shape="gauss", mult=None, prior=None):
        super().__init__(width, ridge, single, shape)
        self.mult = np.ones(len(R2.SPECIES)) if mult is None else np.array(mult, float)
        self.prior = prior

    def fit_predict(self, train, test):
        Z = R2.zmatrix(np.concatenate([train.pa.values, train.pb.values]))
        self.scale = np.where(Z.std(0) > 0, Z.std(0), 1.0) * self.mult
        if self.prior:
            rule = R.RULES[self.prior]
            s = R.score(rule, train)
            slope, icpt = np.polyfit(s, train.D.values, 1)
            base_tr, base_te = icpt + slope * s, icpt + slope * R.score(rule, test)
        else:
            base_tr = np.full(len(train), train.D.mean())
            base_te = np.full(len(test), train.D.mean())
        K = self.gram(train, train)
        K[np.diag_indices_from(K)] += self.ridge * np.mean(np.diag(K))
        alpha = np.linalg.solve(K, train.D.values - base_tr)
        return base_te + self.gram(test, train) @ alpha


def dev(d):
    tr = d[~d.sealed & d.nonH].reset_index(drop=True)
    setting = dict(json.loads((R.ROOT / "results" / "round3_dev.json").read_text())["final_setting"])

    def err(**kw):
        return R3.cv(tr, lambda a, b: Kernel3(**kw).fit_predict(a, b))

    start = err(**setting)
    mult, current, wide, log = [1.0] * len(R2.SPECIES), start, dict(setting), []
    for i, name in enumerate(R2.SPECIES):
        trials = []
        for m in (0.5, 2.0, 4.0):
            cand = list(mult)
            cand[i] = m
            trials.append((err(mult=cand, **wide), m))
        best, m = min(trials)
        if current - best >= 0.5:
            mult[i], current = m, best
        log.append({"feature": name, "multiplier": mult[i], "cv_mae": current})
    for r in (0.003, 0.01, 0.03):
        s = err(mult=mult, **dict(setting, ridge=r))
        if s < current:
            current, wide = s, dict(setting, ridge=r)

    kept, chosen, score = [], dict(setting), start
    if start - current >= 2.0:
        chosen, score = dict(wide, mult=mult), current
        kept.append("e per-feature widths")
    priors = {p: err(prior=p, **chosen) for p in ("D10", "DEPTH")}
    best_prior = min(priors, key=priors.get)
    if score - priors[best_prior] >= 2.0:
        chosen, score = dict(chosen, prior=best_prior), priors[best_prior]
        kept.append("f rule prior " + best_prior)

    return {"start_cv_mae": start, "widths_log": log, "widths_cv_mae": current, "prior_cv_mae": priors,
            "kept": kept, "final_setting": chosen, "cv_mae": score}


def final(d, luo_path):
    fourth = json.loads((R.ROOT / "results" / "round4_dev.json").read_text())
    previous = R2.models

    def models(chosen, width, ridge):
        out = previous(chosen, width, ridge)
        out["kernel_v3"] = lambda tr, te: Kernel3(**fourth["final_setting"]).fit_predict(tr, te)
        return out

    R2.models = models
    out = R3.final(d, luo_path)
    gain = out["sealed"]["kernel_v2"]["mae"] - out["sealed"]["kernel_v3"]["mae"]
    out["P024"] = {"gain_over_round3_kernel": gain, "pass": bool(gain >= 2.0), "kept_on_dev": fourth["kept"]}
    pick = "kernel_v3" if fourth["kept"] else "kernel_v2"
    mae, bar = out["sealed"][pick]["mae"], out["goal"]["bar"]
    out["dev_pick"] = {"model": pick, "sealed_mae": mae, "bar": bar, "got_it": bool(mae <= bar)}
    return out


if __name__ == "__main__":
    data = R.load(R.ROOT / "data" / "hh_ledger.csv")
    if sys.argv[1] == "dev":
        res = dev(data)
        (R.ROOT / "results" / "round4_dev.json").write_text(json.dumps(res, indent=1))
    else:
        target = R.ROOT / "results" / "final_sealed.json"
        if target.exists():
            raise SystemExit("SEALED has already been scored; refusing to run twice")
        res = final(data, sys.argv[2])
        target.write_text(json.dumps(res, indent=1))
        res = {k: v for k, v in res.items() if k != "predictions"}
    print(json.dumps(res, indent=1))
