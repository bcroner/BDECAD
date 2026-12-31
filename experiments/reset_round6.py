#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""P029: round 2 kernel fitted on ledger + fresh Luo pairs, 10-fold error."""
import json
import pathlib
import sys

import numpy as np
import pandas as pd

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R
import reset_round2 as R2
import reset_round5 as R5

CLOSED = set(R.L.LADDER[1:-1])


def main():
    data = R.load(R.ROOT / "data" / "hh_ledger.csv")
    fresh = R5.luo_only(data)
    pool = pd.concat([data[data.nonH][["pair", "pa", "pb", "D"]], fresh[["pair", "pa", "pb", "D"]]], ignore_index=True)
    assert pool.pair.is_unique
    closed = np.array([a in CLOSED or b in CLOSED for a, b in zip(pool.pa, pool.pb)])
    y = pool.D.values
    plain, ruled = np.empty(len(pool)), np.empty(len(pool))
    for test in R2.folds(len(pool)):
        train = np.setdiff1d(np.arange(len(pool)), test)
        p = R2.Kernel(1.0, 0.03).fit_predict(pool.iloc[train], pool.iloc[test])
        plain[test] = p
        ruled[test] = np.where(closed[test], np.median(y[train][closed[train]]), p)
    err = lambda p, m=slice(None): float(np.mean(np.abs(p[m] - y[m])))
    out = {"n": len(pool), "n_closed": int(closed.sum()), "cv_mae": err(plain), "cv_median_abs": float(np.median(np.abs(plain - y))),
           "cv_mae_with_rule": err(ruled), "closed_mae": err(plain, closed), "closed_mae_with_rule": err(ruled, closed),
           "open_mae": err(plain, ~closed), "share_within_25": float(np.mean(np.abs(plain - y) <= 25))}
    out["P029_i"] = {"pass": bool(out["cv_mae"] <= 60)}
    out["P029_ii"] = {"gain": out["cv_mae"] - out["cv_mae_with_rule"], "pass": bool(out["cv_mae"] - out["cv_mae_with_rule"] >= 5)}
    pool.assign(predicted=plain.round(1), closed=closed).to_csv(R.ROOT / "results" / "round6_cv_predictions.csv", index=False)
    (R.ROOT / "results" / "round6.json").write_text(json.dumps(out, indent=1))
    print(json.dumps(out, indent=1))


if __name__ == "__main__":
    main()
