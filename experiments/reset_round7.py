#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Frozen all-pair predictions (the file P030 is scored on) and the premise tests P031-P033.

Run from anywhere: python experiments/reset_round7.py
Needs numpy, pandas, scipy, scikit-learn and periodictable.
Writes results/round7_premise.json and the three p031-p033 CSV files. It does not
overwrite results/frozen_predictions_all_pairs.csv; it regenerates it and reports
the largest difference (the forest can differ slightly on another scikit-learn version).
"""
import json
import pathlib
import sys

import numpy as np
import pandas as pd
import periodictable

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R1
import reset_round2 as R2
from chem import ladder as CL

OUT = R1.ROOT / "results"
el = periodictable.elements
NOBLE = (2, 10, 18, 36, 54, 86, 118)


def pooled():
    """The 814 molecules as used for the frozen file: ledger values plus the Luo-only values that round 5 stored."""
    data = R1.load(R1.ROOT / "data" / "hh_ledger.csv")
    fresh = pd.DataFrame(json.loads((OUT / "round5.json").read_text())["fresh_predictions"])
    cols = ["pair", "pa", "pb", "D"]
    return pd.concat([data[data.nonH][cols], fresh[cols]], ignore_index=True)


def all_pair_predictions(pool):
    name = lambda a, b: "-".join(sorted((el[int(a)].symbol, el[int(b)].symbol)))
    allp = pd.DataFrame([(name(a, b), a, b) for a in range(2, 93) for b in range(a, 93)],
                        columns=["pair", "pa", "pb"])
    allp["D"] = 0.0
    slope, icpt = np.polyfit(R1.score(R1.d10, pool), pool.D, 1)
    allp["smoother"] = R2.Kernel(1.0, 0.03).fit_predict(pool, allp)
    allp["element_table"] = R1.additive(pool, allp)
    allp["D10"] = slope * R1.score(R1.d10, allp) + icpt
    allp["forest"] = R1.forest(pool, allp)
    allp["in_training"] = allp.pair.isin(pool.pair)
    return allp.drop(columns="D").round(2)


def p031():
    data = R1.load(R1.ROOT / "data" / "hh_ledger.csv")
    luo = pd.read_csv(R1.ROOT / "data" / "luo_reference.csv")
    val = {p: ("ledger", d) for p, d in zip(data.pair, data.D)}
    for r in luo.itertuples():
        val.setdefault("-".join(sorted((r.a, r.b))), ("Luo", r.D))
    rows = []
    for x in sorted({s for k in val for s in k.split("-")}):
        a, c = "-".join(sorted(("Ar", x))), "-".join(sorted(("Ca", x)))
        if a in val and c in val:
            rows.append((x, val[a][1], val[a][0], val[c][1], val[c][0], abs(val[a][1] - val[c][1])))
    out = pd.DataFrame(rows, columns=["partner", "D_with_Ar", "source_Ar", "D_with_Ca", "source_Ca", "difference"])
    out.to_csv(OUT / "p031_argon_vs_calcium.csv", index=False)
    print(out.round(1).to_string(index=False))
    print("P031: within 23.2 for", int((out.difference <= 23.2).sum()), "of", len(out))


def main_isotope(z):
    iso = el[z].isotopes
    ab = [(el[z][m].abundance or 0, m) for m in iso]
    return max(ab)[1] if max(ab)[0] > 0 else min(iso, key=lambda m: abs(m - el[z].mass))


def blocks_for(lad):
    w = [lad[i] - lad[i - 1] for i in range(1, len(lad))]
    out = [[w[0]]]
    for k in range(1, len(w)):
        prev, d = list(out[-1]), w[k] - w[k - 1]
        out.append(prev[:1] + [d] + prev[1:] if d > 0 else prev)
    return out


def features(m, lad, blk):
    lev = next(i for i in range(1, len(lad)) if m <= lad[i])
    w, q, start = lad[lev] - lad[lev - 1], m - lad[lev - 1], 0
    for j, n in enumerate(blk[lev - 1]):
        if start < q <= start + n:
            break
        start += n
    pos = q - start
    return [lev, q / w, q / w / lev, j, pos / n, min(pos, n - pos),
            (blk[lev - 1][0] if j > 0 else 0) + pos, float(q == start + n)]


def table(coord, lad):
    blk = blocks_for(lad)
    t = np.zeros((119, 8))
    for z in range(1, 119):
        t[z] = features(coord[z], lad, blk)
    return t


def premise(pool):
    a_main = {z: main_isotope(z) for z in range(1, 119)}
    current = {z: z for z in range(1, 119)}
    t_now = table(current, CL.LADDER)
    rank = {z: i + 1 for i, z in enumerate(sorted(range(1, 119), key=lambda z: el[z].mass))}
    lad_rank = (0,) + tuple(rank[z] for z in NOBLE)
    lad_num = (0,) + tuple(a_main[z] for z in NOBLE)
    t_rank, t_num = table(rank, lad_rank), table(a_main, lad_num)
    defect = np.array([0] + [(a_main[z] - el[z][a_main[z]].mass) / a_main[z] for z in range(1, 119)])
    t_age = np.column_stack([t_now, defect])

    a, b, y = pool.pa.values.astype(int), pool.pb.values.astype(int), pool.D.values

    def folds(seed):
        return np.array_split(np.random.default_rng(seed).permutation(len(y)), 10)

    def smoother_cv(t):
        x, z = t[a], t[b]
        err = np.empty((10, len(y)))
        for seed in range(10):
            for test in folds(seed):
                tr = np.setdiff1d(np.arange(len(y)), test)
                sc = np.concatenate([x[tr], z[tr]]).std(0)
                sc = np.where(sc > 0, sc, 1.0)
                k = lambda u, v: np.exp(-(((u[:, None, :] - v[None, :, :]) / sc) ** 2).sum(-1) / (2 * u.shape[1]))
                gram = lambda i, j: 0.5 * (k(x[i], x[j]) * k(z[i], z[j]) + k(x[i], z[j]) * k(z[i], x[j]))
                K = gram(tr, tr)
                al = np.linalg.solve(K + 0.03 * np.mean(np.diag(K)) * np.eye(len(tr)), y[tr] - y[tr].mean())
                err[seed, test] = np.abs(y[tr].mean() + gram(test, tr) @ al - y[test])
        return err

    def d10_cv(coord, lad):
        keep = CL.LADDER
        CL.LADDER = lad
        try:
            s = R1.score(R1.d10, pd.DataFrame({"pa": [coord[v] for v in a], "pb": [coord[v] for v in b]}))
        finally:
            CL.LADDER = keep
        s = np.asarray(s, float)
        err = np.empty((10, len(y)))
        for seed in range(10):
            for test in folds(seed):
                tr = np.setdiff1d(np.arange(len(y)), test)
                err[seed, test] = np.abs(np.polyval(np.polyfit(s[tr], y[tr], 1), s[test]) - y[test])
        return err

    runs = {"smoother, current order": smoother_cv(t_now), "smoother, mass order": smoother_cv(t_rank),
            "smoother, mass numbers": smoother_cv(t_num), "smoother, plus age stand-in": smoother_cv(t_age),
            "D10, current order": d10_cv(current, CL.LADDER), "D10, mass order": d10_cv(rank, lad_rank),
            "D10, mass numbers": d10_cv(a_main, lad_num)}
    summ = pd.DataFrame({k: [v.mean(), v.mean(1).min(), v.mean(1).max()] for k, v in runs.items()},
                        index=["mean miss", "lowest split", "highest split"]).T
    print(summ.round(2).to_string())
    per = []
    for s in ["K", "Te", "I", "Ni", "Co", "Th", "Pa", "U", "Ar", "Ca"]:
        z = el.symbol(s).number
        m = (a == z) | (b == z)
        miss = lambda k: runs[k].mean(0)[m].mean() if m.any() else np.nan
        per.append((s, int(m.sum()), miss("smoother, current order"), miss("smoother, mass order"),
                    miss("smoother, mass numbers")))
    per = pd.DataFrame(per, columns=["element", "molecules", "current order", "mass order", "mass numbers"])
    summ.to_csv(OUT / "p032_p033_practice_errors.csv")
    per.to_csv(OUT / "p032_errors_by_element.csv", index=False)
    (OUT / "round7_premise.json").write_text(json.dumps(
        {"summary": summ.to_dict("index"), "lad_rank": lad_rank, "lad_num": lad_num}, default=float, indent=1))


def main():
    pool = pooled()
    assert pool.pair.is_unique and len(pool) == 814
    again = all_pair_predictions(pool)
    frozen = pd.read_csv(OUT / "frozen_predictions_all_pairs.csv")
    assert list(again.pair) == list(frozen.pair)
    for col in ["smoother", "element_table", "D10", "forest"]:
        print(f"frozen {col}: largest difference on regeneration {np.abs(again[col] - frozen[col]).max():.3f}")
    p031()
    premise(pool)


if __name__ == "__main__":
    main()
