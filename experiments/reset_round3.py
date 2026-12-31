#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Reset round 3 (P023) and the single SEALED run.

usage: python experiments/reset_round3.py dev
       python experiments/reset_round3.py final luo_rows.csv      (run once)
"""
import json
import pathlib
import sys
import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R
import reset_round2 as R2


class Kernel2(R2.Kernel):
    def __init__(self, width, ridge, single=0.0, shape="gauss"):
        super().__init__(width, ridge)
        self.single, self.shape = single, shape

    def _k(self, U, V):
        d2 = (((U[:, None, :] - V[None, :, :]) / self.scale) ** 2).sum(-1)
        if self.shape == "exp":
            return np.exp(-np.sqrt(d2 / len(R2.SPECIES)) / self.width)
        return np.exp(-d2 / (2 * self.width ** 2 * len(R2.SPECIES)))

    def gram(self, P, Q):
        a, b = R2.zmatrix(P.pa), R2.zmatrix(P.pb)
        c, d = R2.zmatrix(Q.pa), R2.zmatrix(Q.pb)
        ac, bd, ad, bc = self._k(a, c), self._k(b, d), self._k(a, d), self._k(b, c)
        return 0.5 * (ac * bd + ad * bc) + self.single * 0.25 * (ac + bd + ad + bc)


def cv(tr, run):
    return R2.cv_mae(lambda i, j: run(tr.iloc[i], tr.iloc[j]), len(tr), tr.D.values)


def best_of(tr, settings):
    scored = [(cv(tr, lambda a, b, s=s: Kernel2(**s).fit_predict(a, b)), s) for s in settings]
    return min(scored, key=lambda t: t[0])


def dev(d):
    tr = d[~d.sealed & d.nonH].reset_index(drop=True)
    base = json.loads((R.ROOT / "results" / "round2_dev.json").read_text())["kernel"]
    current = {"width": base["width"], "ridge": base["ridge"], "single": 0.0, "shape": "gauss"}
    score, log = base["cv_mae"], []

    def consider(name, candidates):
        nonlocal current, score
        new_score, new = best_of(tr, candidates)
        kept = bool(score - new_score >= 2.0)
        log.append({"guess": name, "cv_mae": new_score, "setting": new, "kept": kept})
        if kept:
            current, score = new, new_score

    consider("a grids", [dict(current, width=w, ridge=r) for w in (0.75, 1.0, 1.5) for r in (0.003, 0.01, 0.03)])
    consider("b single-species", [dict(current, single=m) for m in (0.1, 0.3, 1.0)])
    consider("c exponential", [dict(current, shape="exp", width=w, ridge=r)
                               for w in (0.5, 1.0, 2.0, 4.0) for r in (0.003, 0.01, 0.03, 0.1)])
    mixed = cv(tr, lambda a, b: 0.5 * (Kernel2(**current).fit_predict(a, b) + R.forest(a, b)))
    mix = bool(score - mixed >= 2.0)
    log.append({"guess": "d average with forest", "cv_mae": mixed, "kept": mix})
    return {"log": log, "final_setting": current, "average_with_forest": mix, "cv_mae": mixed if mix else score}


def final(d, luo_path):
    settings = json.loads((R.ROOT / "results" / "round2_dev.json").read_text())
    third = json.loads((R.ROOT / "results" / "round3_dev.json").read_text())
    previous = R2.models

    def models(chosen, width, ridge):
        out = previous(chosen, width, ridge)

        def v2(tr, te):
            p = Kernel2(**third["final_setting"]).fit_predict(tr, te)
            return 0.5 * (p + R.forest(tr, te)) if third["average_with_forest"] else p

        out["kernel_v2"] = v2
        return out

    R2.models = models
    out = R2.final(d, luo_path, settings)
    gain = out["sealed"]["kernel"]["mae"] - out["sealed"]["kernel_v2"]["mae"]
    out["P023"] = {"gain_over_round2_kernel": gain, "pass": bool(gain >= 2.0)}
    return out


if __name__ == "__main__":
    data = R.load(R.ROOT / "data" / "hh_ledger.csv")
    if sys.argv[1] == "dev":
        res = dev(data)
        (R.ROOT / "results" / "round3_dev.json").write_text(json.dumps(res, indent=1))
    else:
        target = R.ROOT / "results" / "final_sealed.json"
        if target.exists():
            raise SystemExit("SEALED has already been scored; refusing to run twice")
        res = final(data, sys.argv[2])
        target.write_text(json.dumps(res, indent=1))
        res = {k: v for k, v in res.items() if k != "predictions"}
    print(json.dumps(res, indent=1))
