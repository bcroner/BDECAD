#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Newer measurements: P030 (blind test), P034 (doubtful old values), P035 and P036 (better data).

Run from anywhere: python experiments/reset_round8.py
Needs numpy, pandas, scipy, scikit-learn.
data/newer_D0_pubmed.csv holds measured values published 2009-2026, found through PubMed,
one row per reported value, with its DOI. Writes results/p030_p036.json,
results/newer_measurements_vs_predictions.csv and results/predictions_all_pairs_updated.csv.
"""
import json
import pathlib
import sys

import numpy as np
import pandas as pd
from scipy.stats import fisher_exact

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R1
import reset_round2 as R2

OUT = R1.ROOT / "results"
TO_KJ = {"eV": 96.485332, "kJ/mol": 1.0, "cm-1": 0.0119626566, "kcal/mol": 4.184,
         "GHz": 3.9903127e-4, "neV": 96.485332e-9}
MODELS = ["smoother", "element_table", "D10", "forest"]
NOBLE = {2, 10, 18, 36, 54, 86}
number = lambda s: float(str(s).replace(",", ""))
fit = lambda train, test: R2.Kernel(1.0, 0.03).fit_predict(train, test)


def newest_values():
    rows = pd.read_csv(R1.ROOT / "data" / "newer_D0_pubmed.csv", dtype={"D0": str, "unc": str, "pmid": str})
    rows["kJ"] = [number(v) * TO_KJ[u] for v, u in zip(rows.D0, rows.unit)]
    rows["unc_kJ"] = [number(v) * TO_KJ[u] if isinstance(v, str) and v.strip() else np.inf
                      for v, u in zip(rows.unc, rows.unit)]
    rows["pair"] = ["-".join(sorted((a, b))) for a, b in zip(rows.a, rows.b)]
    # Fixed before any comparison: latest year per molecule, then smallest uncertainty; for Au-Xe the
    # paper's own refined value (607 cm-1) replaces its first one (636).
    kept = rows[~((rows.pair == "Au-Xe") & rows.D0.str.startswith("636"))]
    return (kept.sort_values(["year", "unc_kJ"], ascending=[False, True], kind="stable")
            .drop_duplicates("pair").reset_index(drop=True))


def main():
    pool = pd.read_csv(OUT / "round6_cv_predictions.csv")
    frozen = pd.read_csv(OUT / "frozen_predictions_all_pairs.csv")
    best = newest_values()
    S = best.merge(frozen.drop(columns=["pa", "pb", "in_training"]), on="pair", how="left")
    S = S.merge(pool[["pair", "D"]].rename(columns={"D": "old"}), on="pair", how="left")
    S = S[S.smoother.notna()].reset_index(drop=True)
    S["is_new"] = S.old.isna()
    new, seen = S[S.is_new], S[~S.is_new]
    out = {"n_molecules": len(S), "n_new": len(new), "n_seen": len(seen)}

    # P030
    rng = np.random.default_rng(0)
    boot = lambda v: np.percentile([rng.choice(v, len(v)).mean() for _ in range(4000)], [2.5, 97.5]).tolist()
    out["P030_table"] = {m: {"mae": float(np.abs(new[m] - new.kJ).mean()), "ci95": boot(np.abs(new[m] - new.kJ).values),
                             "median": float(np.abs(new[m] - new.kJ).median()),
                             "mean_signed": float((new[m] - new.kJ).mean())} for m in MODELS}
    diff = np.abs(seen.old - seen.kJ)
    gain = (np.abs(new.element_table - new.kJ) - np.abs(new.smoother - new.kJ)).values
    mae = {m: out["P030_table"][m]["mae"] for m in MODELS}
    out["P030_new"] = {"pass": bool(mae["smoother"] <= 60 and mae["smoother"] < mae["element_table"]),
                       "table_minus_smoother": float(gain.mean()), "ci95": boot(gain)}
    out["P030_old_vs_new"] = {"mean": float(diff.mean()), "median": float(diff.median()),
                              "share_over_23.2": float(np.mean(diff > 23.2)), "pass": bool(diff.mean() <= 23.2)}
    weak = S.is_new & S.pair.map(lambda p: any(R1.POS[x] in NOBLE for x in p.split("-")))
    for label, sel in (("new_with_noble_gas", weak), ("new_other", S.is_new & ~weak)):
        out[label] = {"n": int(sel.sum()), "mean_measured": float(S.kJ[sel].mean()),
                      **{m: float(np.abs(S[m][sel] - S.kJ[sel]).mean()) for m in MODELS}}

    # P034
    V = seen.merge(pool[["pair", "predicted"]], on="pair")
    V = V.assign(gap=np.abs(V.predicted - V.old), off=np.abs(V.old - V.kJ) > 23.2)
    V = V.sort_values("gap", ascending=False).reset_index(drop=True)
    q = round(len(V) / 4)
    top, rest = V.off[:q].mean(), V.off[q:].mean()
    pval = fisher_exact([[V.off[:q].sum(), q - V.off[:q].sum()],
                         [V.off[q:].sum(), len(V) - q - V.off[q:].sum()]])[1]
    out["P034"] = {"share_off_top_quarter": float(top), "share_off_rest": float(rest),
                   "fisher_p": float(pval), "pass": bool(top >= 1.5 * rest)}

    # P035 and P036
    m = S[["pair", "a", "b", "kJ", "old", "is_new"]].copy()
    m["pa"] = [min(R1.POS[a], R1.POS[b]) for a, b in zip(m.a, m.b)]
    m["pb"] = [max(R1.POS[a], R1.POS[b]) for a, b in zip(m.a, m.b)]
    pool4 = pool[["pair", "pa", "pb", "D"]]

    def refit(fold, others):
        te = m.iloc[fold].rename(columns={"kJ": "D"})
        base = pool4[~pool4.pair.isin(te.pair)]
        rep = dict(zip(others.pair, others.kJ))
        upd = base.assign(D=[rep.get(p, d) for p, d in zip(base.pair, base.D)])
        add = others[others.is_new].rename(columns={"kJ": "D"})[["pair", "pa", "pb", "D"]]
        return te, base, upd, pd.concat([upd, add], ignore_index=True)

    E = {k: np.zeros((3, len(m))) for k in ("A", "B1", "B2")}
    for s in range(3):
        for fold in np.array_split(np.random.default_rng(s).permutation(len(m)), 10):
            te, base, upd, more = refit(fold, m.drop(m.index[fold]))
            for k, train in (("A", base), ("B1", upd), ("B2", more)):
                E[k][s, fold] = np.abs(fit(train, te) - te.D.values)
    out["P035"] = {k: float(v.mean()) for k, v in E.items()}
    out["P035"]["pass"] = bool(out["P035"]["A"] - out["P035"]["B2"] >= 3)
    paper = S.pmid.values
    papers = np.unique(paper)
    G = {k: np.zeros((3, len(m))) for k in ("A", "B2")}
    for s in range(3):
        for group in np.array_split(np.random.default_rng(100 + s).permutation(papers), 10):
            fold = np.flatnonzero(np.isin(paper, group))
            te, base, upd, more = refit(fold, m.drop(m.index[fold]))
            G["A"][s, fold] = np.abs(fit(base, te) - te.D.values)
            G["B2"][s, fold] = np.abs(fit(more, te) - te.D.values)
    out["P036"] = {k: float(v.mean()) for k, v in G.items()}
    out["P036"]["pass"] = bool(out["P036"]["A"] - out["P036"]["B2"] >= 3)
    out["P036"]["n_papers"] = len(papers)

    # Table of measurements against predictions, and predictions refit with the newer values
    left_out = pool.set_index("pair").predicted
    T = pd.DataFrame({"molecule": S.pair, "measured_D0": S.D0, "uncertainty": S.unc, "unit": S.unit,
                      "measured_kJ_per_mol": S.kJ.round(4), "year": S.year, "doi": S.doi, "pubmed_id": S.pmid,
                      "read": S.read, "method": S.method, "in_old_compilations": ~S.is_new,
                      "old_compiled_kJ_per_mol": S.old.round(1), "smoother": S.smoother.round(1),
                      "element_table": S.element_table.round(1), "D10": S.D10.round(1), "forest": S.forest.round(1),
                      "smoother_left_out_on_old_data": S.pair.map(left_out).round(1)})
    T.sort_values("molecule").to_csv(OUT / "newer_measurements_vs_predictions.csv", index=False)
    _, _, _, train = refit(np.array([], int), m)
    all_pairs = frozen[["pair", "pa", "pb"]].assign(D=0.0)
    pd.DataFrame({"molecule": frozen.pair, "ladder_position_a": frozen.pa, "ladder_position_b": frozen.pb,
                  "predicted_D0_kJ_per_mol": fit(train, all_pairs).round(2),
                  "measured_value_in_training": frozen.pair.isin(train.pair)}
                 ).to_csv(OUT / "predictions_all_pairs_updated.csv", index=False)
    (OUT / "p030_p036.json").write_text(json.dumps(out, indent=1))
    print(json.dumps(out, indent=1))


if __name__ == "__main__":
    main()
