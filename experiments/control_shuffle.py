#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""P025: the round 4 kernel with elements reassigned at random to ladder positions (DEV only)."""
import json
import pathlib
import sys

import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import reset_round1 as R
import reset_round3 as R3
import reset_round4 as R4


def main():
    d = R.load(R.ROOT / "data" / "hh_ledger.csv")
    tr = d[~d.sealed & d.nonH].reset_index(drop=True)
    setting = json.loads((R.ROOT / "results" / "round4_dev.json").read_text())["final_setting"]

    def err(frame):
        return R3.cv(frame, lambda a, b: R4.Kernel3(**setting).fit_predict(a, b))

    present = np.array(sorted(set(tr.pa) | set(tr.pb)))
    rng = np.random.default_rng(1)
    shuffled = []
    for _ in range(20):
        new = dict(zip(present, rng.permutation(present)))
        s = tr.copy()
        s["pa"] = [int(new[p]) for p in tr.pa]
        s["pb"] = [int(new[p]) for p in tr.pb]
        shuffled.append(err(s))
    real = err(tr)
    res = {"real": real, "shuffled": shuffled, "shuffled_min": min(shuffled), "shuffled_median": float(np.median(shuffled)),
           "pass": bool(min(shuffled) >= real + 20)}
    (R.ROOT / "results" / "control_shuffle.json").write_text(json.dumps(res, indent=1))
    print(json.dumps({k: v for k, v in res.items() if k != "shuffled"}, indent=1))


if __name__ == "__main__":
    main()
