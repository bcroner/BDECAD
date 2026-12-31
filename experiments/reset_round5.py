#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Reset round 5 (P026-P028): fresh Luo-only test, shared-units terms, learning curve."""
import json
import pathlib
import sys

import numpy as np
import pandas as pd

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R
import reset_round2 as R2

BAR = None  # read from the sealed result


def luo_only(data):
    luo = pd.read_csv(R.ROOT / "data" / "luo_reference.csv")
    have = set(data.pair)
    rows = []
    for a, b, v in zip(luo.a, luo.b, luo.D):
        key = R.pair_key(a, b)
        pa, pb = R.POS[R.norm(a)], R.POS[R.norm(b)]
        if key not in have and pa > 1 and pb > 1:
            rows.append({"pair": key, "el1": a, "el2": b, "pa": pa, "pb": pb, "D": float(v)})
    return pd.DataFrame(rows)


def units_columns(df):
    def parts(p):
        x = R.block(p)
        return x["l"], x["q"], x["w"] - x["q"], x["pos"], x["size"] - x["pos"]

    A = np.array([parts(p) for p in df.pa], float)
    B = np.array([parts(p) for p in df.pb], float)
    roots = np.sqrt(A[:, 0] * B[:, 0])
    out = {}
    for name, has, lacks in (("units", 1, 2), ("block_units", 3, 4)):
        ab = np.minimum(A[:, has], B[:, lacks])
        ba = np.minimum(B[:, has], A[:, lacks])
        out[name] = np.maximum(ab, ba)
        out[name + "_both"] = ab + ba
        out[name + "_over_levels"] = np.maximum(ab, ba) / roots
    return pd.DataFrame(out)


def library(df):
    return pd.concat([R2.pair_library(df), units_columns(df)], axis=1)


def mae(p, y):
    return float(np.mean(np.abs(p - y)))


def main():
    data = R.load(R.ROOT / "data" / "hh_ledger.csv")
    nonh = data[data.nonH].reset_index(drop=True)
    fresh = luo_only(data)
    dev = data[~data.sealed & data.nonH].reset_index(drop=True)
    sealed = json.loads((R.ROOT / "results" / "final_sealed.json").read_text())
    bar = sealed["goal"]["bar"]
    kernel = lambda tr, te: R2.Kernel(1.0, 0.03).fit_predict(tr, te)
    out = {"n_fit": len(nonh), "n_fresh": len(fresh)}

    preds = {"kernel": kernel(nonh, fresh), "element_table": R.additive(nonh, fresh), "forest": R.forest(nonh, fresh)}
    s = R.score(R.d10, nonh)
    slope, icpt = np.polyfit(s, nonh.D.values, 1)
    preds["D10"] = icpt + slope * R.score(R.d10, fresh)
    out["fresh"] = {k: {"mae": mae(v, fresh.D.values), "median_abs": float(np.median(np.abs(v - fresh.D.values))),
                        "rho": R.rho(v, fresh.D)} for k, v in preds.items()}
    k, e = out["fresh"]["kernel"]["mae"], out["fresh"]["element_table"]["mae"]
    out["P026"] = {"kernel": k, "element_table": e, "pass": bool(k <= 55 and e - k >= 25)}

    X = library(dev)
    chosen, trail = R2.forward_select(X, dev.D.values)
    Xn, Xf = library(nonh), library(fresh)
    formula_dev = next(t["cv_mae"] for t in reversed(trail) if t.get("kept", True))
    formula = R2.ols(Xn[chosen].to_numpy(), nonh.D.values, Xf[chosen].to_numpy())
    coef = np.linalg.lstsq(np.column_stack([np.ones(len(Xn)), Xn[chosen]]), nonh.D.values, rcond=None)[0]
    used_units = [c for c in chosen if "units" in c]
    out["P027"] = {"chosen": chosen, "trail": trail, "coefficients": [float(c) for c in coef], "dev_cv_mae": formula_dev,
                   "fresh_mae": mae(formula, fresh.D.values), "fresh_D10": out["fresh"]["D10"]["mae"],
                   "pass": bool(used_units and formula_dev <= 84.9 - 5
                                and out["fresh"]["D10"]["mae"] - mae(formula, fresh.D.values) >= 10)}

    rng = np.random.default_rng(2)
    sizes, curve = [50, 100, 150, 200, 250, 300, 350], []
    for n in sizes:
        errs = []
        for _ in range(30):
            order = rng.permutation(len(nonh))
            errs.append(mae(kernel(nonh.iloc[order[:n]], nonh.iloc[order[n:]]), nonh.D.values[order[n:]]))
        curve.append(float(np.mean(errs)))
    b, c = np.polyfit(np.log(sizes), np.log(curve), 1)
    needed = float(np.exp((np.log(bar) - c) / b))
    out["P028"] = {"sizes": sizes, "curve": curve, "exponent": float(b), "pairs_needed_for_bar": needed,
                   "bar": bar, "pass": bool(needed > 1000)}

    out["fresh_predictions"] = fresh.assign(**preds).round(1).to_dict(orient="records")
    (R.ROOT / "results" / "round5.json").write_text(json.dumps(out, indent=1))
    print(json.dumps({k: v for k, v in out.items() if k != "fresh_predictions"}, indent=1))


if __name__ == "__main__":
    main()
