"""Tests for the pair-level hump + early-stage terms and the hydrogen core form.

The 12 held-out hydrides were measured before these terms existed in this form, so
the held-out checks are frozen-formula records, not blind tests.  ScH and TiH are the
blind targets: predictions are in data/predictions_registered_hydrides_round4f_*.csv.
Run:  python3 -B test_hydrogen_stage.py
"""
import sys, os, csv
sys.dont_write_bytecode = True
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import stage_position as sp
import hydrogen_stage as hs

U = 1.66053906660e-27; C = 2.99792458e10
miss = lambda e: float(np.exp(np.sqrt(np.mean(np.square(e)))))
results = []
def check(name, ok, note=""):
    results.append(bool(ok)); print(("PASS  " if ok else "FAIL  ") + name + (("  [" + note + "]") if note else ""))

def read(fn):
    out = []
    for x in csv.DictReader(open(os.path.join(HERE, "data", fn))):
        A = float(x["partner_mass_number"]); nu = float(x["nu_fundamental_cm1"])
        out.append((x["molecule"], float(x["partner_rank"]), float(x["r_pm"]), float(np.log(A / (A + 1) * U * (2 * np.pi * C * nu) ** 2))))
    return out

d = sp.load_diatomics(); names = np.array(d["names"]); ra = d["ra"]; rb = d["rb"]
isH = (ra == 1) | (rb == 1)
held = read("hydrides_out_of_sample.csv") + read("hydrides_round2_measured.csv") + read("hydrides_round3_measured.csv")
hn = np.array([x[0] for x in held]); hrk = np.array([x[1] for x in held]); hr = np.array([x[2] for x in held]); hy = np.array([x[3] for x in held])

# ---- features
check("hydrogen and stages narrower than 18 get no term", all(hs.hump(x) == 0 and hs.early(x) == 0 for x in (1, 2, 5, 10, 14)))
check("K, Rb, Cs (ranks 19, 37, 55) are early; Ca and Sr (20, 38) are not", all(hs.early(x) == 1 for x in (19, 37, 55)) and all(hs.early(x) == 0 for x in (20, 38)))
check("hump is largest at mid-stage and zero at a stage boundary", abs(hs.hump(27) - 1.0) < 1e-9 and hs.hump(36) == 0.0)

# ---- pair-level fit on all 123
b = hs.fit_pair(d); y = np.log(d["k"])
check("123 molecules, none of the 20 hydrides activates the early term", len(d["names"]) == 123 and isH.sum() == 20 and hs.pair_features(ra[isH], rb[isH])[1].sum() == 0)
act = sorted(set(names[hs.pair_features(ra, rb)[1] > 0]))
check("early term is activated by K2 KCl KBr KI only", act == ["K2", "KBr", "KCl", "KI"], ", ".join(act))
check("hump coefficient is negative and near -0.37", -0.50 < b[3] < -0.25, "%.3f" % b[3])
check("early coefficient is negative and near -0.28", -0.40 < b[4] < -0.15, "%.3f" % b[4])
Xp = sp.design("plain", d); Xn = hs.design_pair(d)
ep = sp.loo_errors(Xp, y); en = sp.loo_errors(Xn, y)
check("pair terms lower leave-one-out typical miss on all 123", miss(en) < miss(ep), "plain %.3f -> %.3f" % (miss(ep), miss(en)))
check("pair terms do not hurt the 103 non-hydrogen molecules", miss(en[~isH]) <= miss(ep[~isH]) + 1e-9, "plain %.3f -> %.3f" % (miss(ep[~isH]), miss(en[~isH])))

# ---- hydrogen core form on the 20 in-set hydrides, terms fixed from the 123 fit
rk_in = np.maximum(ra[isH], rb[isH]); r_in = d["r"][isH]; y_in = y[isH]
f_terms = hs.fit_hydrogen_core(r_in, rk_in, y_in, b[3], b[4])
f_core = hs.fit_hydrogen_core(r_in, rk_in, y_in, 0.0, 0.0)
eT = f_terms(hr, hrk) - hy; eC = f_core(hr, hrk) - hy
grp = np.isin(hn, ["ZnH", "CdH", "CuH", "AgH"]); alk = np.isin(hn, ["KH", "RbH", "CsH"])
check("12 held-out hydrides loaded", len(hn) == 12)
check("core + hump + early beats core alone on the held-out 12", miss(eT) < miss(eC) - 0.05, "%.3f vs %.3f" % (miss(eT), miss(eC)))
check("held-out typical miss is below 1.25x", miss(eT) < 1.25, "%.3f" % miss(eT))
check("K, Rb, Cs hydrides land within 15% as a group (transfer from non-hydrogen K molecules)", abs(np.log(np.exp(eT[alk]).prod() ** (1 / 3))) < np.log(1.15), "geo %.2f" % np.exp(eT[alk].mean()))
check("hydrides outside Zn/Cd/Cu/Ag/K/Rb/Cs stay within 1.3x", all(abs(v) < np.log(1.3) for v in eT[~grp & ~alk]), " ".join("%s %.2f" % (n, np.exp(v)) for n, v in zip(hn[~grp & ~alk], eT[~grp & ~alk])))
check("KNOWN MISMATCH: Zn, Cd, Cu, Ag still overpredicted on average by more than 1.15x", np.exp(eT[grp].mean()) > 1.15, "geo %.2f" % np.exp(eT[grp].mean()))
check("KNOWN MISMATCH: CdH still overpredicted by more than 1.3x", np.exp(eT[list(hn).index("CdH")]) > 1.3, "%.2f" % np.exp(eT[list(hn).index("CdH")]))

# ---- registered blind targets: module must reproduce the registered numbers
reg = list(csv.DictReader(open(os.path.join(HERE, "data", "predictions_registered_hydrides_round4f_core_hump_early_ScH_TiH.csv"))))
pr = [float(x["pred_k_N_per_m__core_hump_early"]) for x in reg]
mod = [float(np.exp(f_terms(float(x["r_pm"]), float(x["partner_rank"]))[0])) for x in reg]
check("module reproduces registered ScH and TiH predictions within 1%", all(abs(m / p - 1) < 0.01 for m, p in zip(mod, pr)), "registered %s, module %s" % (np.round(pr, 1), np.round(mod, 1)))
print("      pair coefs [c0 c1 c2 hump early] = " + " ".join("%.3f" % v for v in b) + " ; core params kappa %s gamma %s" % f_terms.params[:2])
sys.exit(0 if all(results) else 1)
