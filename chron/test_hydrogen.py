"""Hydrogen stiffness tests: bare length law plus a partner-core term.

Premise: hydrogen has no completed levels, hence no core, spent fuel or fusion
term of its own; it supplies fuel to its partner only.  Models are fitted on the
20 hydrogen molecules in diatomics_nist_cccbdb.csv and checked on the 6 hydrides
in data/hydrides_out_of_sample.csv.

NOTE: the 6 held-out hydrides were already measured/seen when the models below
were built, so the held-out check is a frozen-formula record, not a blind test.
Run:  python3 -B test_hydrogen.py
"""
import sys, os, csv
sys.dont_write_bytecode = True
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import stage_position as sp

U = 1.66053906660e-27; C = 2.99792458e10; MH = 1.00782503

def load():
    d = sp.load_diatomics(); names = list(d["names"])
    gcoef = np.linalg.lstsq(sp.design("plain", d), np.log(d["k"]), rcond=None)[0]
    H = [i for i in range(len(names)) if 1 in (d["ra"][i], d["rb"][i])]
    lab = [names[i] for i in H]; rk = [float(max(d["ra"][i], d["rb"][i])) for i in H]
    rr = [float(d["r"][i]) for i in H]; ky = [float(np.log(d["k"][i])) for i in H]
    n_in = len(lab)
    with open(os.path.join(HERE, "data", "hydrides_out_of_sample.csv")) as f:
        for row in csv.DictReader(f):
            A = float(row["partner_mass_number"]); nu = float(row["nu_fundamental_cm1"])
            lab.append(row["molecule"]); rk.append(float(row["partner_rank"])); rr.append(float(row["r_pm"]))
            ky.append(float(np.log((A / (A + 1)) * U * (2 * np.pi * C * nu) ** 2)))
    return d, gcoef, np.array(lab), np.array(rk), np.array(rr), np.array(ky), n_in

GRID = [(k, g) for k in range(0, 62, 2) for g in (0.5, 1.0, 2.0)]
core = lambda rk, kap, g: kap * (1 - rk ** -g)
def fitA(r, k, y):
    z = y + 3 * np.log(r); b = np.linalg.lstsq(np.column_stack([np.ones(len(r)), np.log(k)]), z, rcond=None)[0]
    return lambda r2, k2: b[0] + b[1] * np.log(k2) - 3 * np.log(r2)
def fitB(r, k, y):
    b = np.linalg.lstsq(np.column_stack([np.ones(len(r)), np.log(r), np.log(k)]), y, rcond=None)[0]
    return lambda r2, k2: b[0] + b[1] * np.log(r2) + b[2] * np.log(k2)
def fitC(r, k, y):
    best = None
    for kap, g in GRID:
        R = core(k, kap, g)
        if np.any(r - R < 20): continue
        z = y + 3 * np.log(r - R); X = np.column_stack([np.ones(len(r)), np.log(k)])
        b = np.linalg.lstsq(X, z, rcond=None)[0]; s = np.sum((z - X @ b) ** 2)
        if best is None or s < best[0]: best = (s, kap, g, b)
    _, kap, g, b = best
    return lambda r2, k2: b[0] + b[1] * np.log(k2) - 3 * np.log(r2 - core(k2, kap, g))
miss = lambda e: float(np.exp(np.sqrt(np.mean(np.square(e)))))
def loo(f, idx, rr, rk, ky):
    e = []
    for i in idx:
        m = np.array([j for j in idx if j != i]); e.append(f(rr[m], rk[m], ky[m])(rr[[i]], rk[[i]])[0] - ky[i])
    return np.array(e)

results = []
def check(name, ok, note=""):
    results.append(ok); print(("PASS  " if ok else "FAIL  ") + name + (("  [" + note + "]") if note else ""))

d, gcoef, lab, rk, rr, ky, n_in = load()
glob = lambda r2, k2: gcoef[0] + gcoef[1] * np.log(r2) + gcoef[2] * np.log(k2)
tr = np.arange(len(lab)) < n_in; te = ~tr; idx = np.arange(n_in)

check("20 in-set hydrogen molecules and 6 out-of-sample hydrides", n_in == 20 and te.sum() == 6)
eg = glob(rr[tr], rk[tr]) - ky[tr]
h2 = list(lab).index("H2")
check("H2 rank term is zero, so its whole prediction is the length term", abs(np.log(rk[h2])) < 1e-12 and eg[h2] > np.log(2.5), "global pred/meas %.2f" % np.exp(eg[h2]))
eA = loo(fitA, idx, rr, rk, ky); eB = loo(fitB, idx, rr, rk, ky); eC = loo(fitC, idx, rr, rk, ky)
check("fixed -3 slope cuts H2 leave-one-out error below 2x", np.exp(eA[h2]) < 2.0, "%.2f vs global %.2f" % (np.exp(eA[h2]), np.exp(eg[h2])))
check("core-subtraction model beats the global law on 20 in-set hydrogen molecules (LOO)", miss(eC) < 1.25 and miss(eC) < miss(eg), "C %.3f, A %.3f, B %.3f, global %.3f" % (miss(eC), miss(eA), miss(eB), miss(eg)))
# free length exponent, hydrogen vs everything else
nonH = [i for i in range(len(d["names"])) if 1 not in (d["ra"][i], d["rb"][i])]
Xn = np.column_stack([np.ones(len(nonH)), np.log(np.array(d["r"])[nonH]), np.log(np.array(d["ra"])[nonH]) + np.log(np.array(d["rb"])[nonH])])
sn = np.linalg.lstsq(Xn, np.log(np.array(d["k"])[nonH]), rcond=None)[0][1]
sh = np.linalg.lstsq(np.column_stack([np.ones(n_in), np.log(rr[tr]), np.log(rk[tr])]), ky[tr], rcond=None)[0][1]
check("hydrogen length exponent is shallower than non-hydrogen", sh > sn + 0.8, "hydrogen %.2f, non-hydrogen %.2f" % (sh, sn))
fA, fB, fC = fitA(rr[tr], rk[tr], ky[tr]), fitB(rr[tr], rk[tr], ky[tr]), fitC(rr[tr], rk[tr], ky[tr])
mA = miss(fA(rr[te], rk[te]) - ky[te]); mB = miss(fB(rr[te], rk[te]) - ky[te]); mC = miss(fC(rr[te], rk[te]) - ky[te]); mG = miss(glob(rr[te], rk[te]) - ky[te])
print("      held-out six, typical miss: A %.3f  B %.3f  C %.3f  global %.3f" % (mA, mB, mC, mG))
check("KNOWN MISMATCH: core model is only a tie with the global law on the six held-out hydrides", abs(mC - mG) < 0.05 and mC < 1.25, "C %.3f vs global %.3f" % (mC, mG))
pa = np.exp(fA(rr[te], rk[te]) - ky[te]); nm = list(lab[te])
check("KNOWN MISMATCH: fixed -3 slope overpredicts the heavy alkali hydrides RbH and CsH", pa[nm.index("RbH")] > 1.4 and pa[nm.index("CsH")] > 1.4, "RbH %.2f, CsH %.2f" % (pa[nm.index("RbH")], pa[nm.index("CsH")]))
# ---- round 2: CaH SrH ZnH CdH (predictions registered in data/predictions_registered_hydrides_round2.csv
# before the measured values were compared; inputs from the Shayesteh 2006 thesis: re and v=1-0 band origin)
r2 = list(csv.DictReader(open(os.path.join(HERE, "data", "hydrides_round2_measured.csv"))))
nm2 = [x["molecule"] for x in r2]; rk2 = np.array([float(x["partner_rank"]) for x in r2]); re2 = np.array([float(x["r_pm"]) for x in r2])
ky2 = np.array([np.log((float(x["partner_mass_number"]) / (float(x["partner_mass_number"]) + 1)) * U * (2 * np.pi * C * float(x["nu_fundamental_cm1"])) ** 2) for x in r2])
models = {"A": fA, "B": fB, "C": fC, "D": glob}
e6 = {k: f(rr[te], rk[te]) - ky[te] for k, f in models.items()}
e4 = {k: f(re2, rk2) - ky2 for k, f in models.items()}
check("round 2 data present (CaH SrH ZnH CdH)", nm2 == ["CaH", "SrH", "ZnH", "CdH"])
pooled = {k: miss(np.concatenate([e6[k], e4[k]])) for k in models}
print("      pooled held-out ten, typical miss: " + "  ".join("%s %.3f" % (k, v) for k, v in pooled.items()))
check("core model is the best of the four on the pooled held-out ten", pooled["C"] < min(pooled["A"], pooled["B"], pooled["D"]))
check("CaH and SrH are within 1.3x under the core model", all(abs(np.exp(e4["C"][i])) < 1.3 and np.exp(e4["C"][i]) > 1 / 1.3 for i in (0, 1)), "CaH %.2f, SrH %.2f" % (np.exp(e4["C"][0]), np.exp(e4["C"][1])))
check("KNOWN MISMATCH: all four models overpredict ZnH and CdH by more than 1.5x", all(np.exp(e4[k][i]) > 1.5 for k in models for i in (2, 3)),
      "core model ZnH %.2f, CdH %.2f" % (np.exp(e4["C"][2]), np.exp(e4["C"][3])))

# ---- round 3: CuH AgH (predictions registered in data/predictions_registered_hydrides_round3_CuH_AgH.csv before
# the stiffness comparison; they test the post-hoc idea that misses peak ~0.6-0.7 of the way through a width-18 stage).
# AgH uses wexe from the same row and weye taken as 0; its Re is quoted to only 3 digits.
r3 = list(csv.DictReader(open(os.path.join(HERE, "data", "hydrides_round3_measured.csv"))))
rk3 = np.array([float(x["partner_rank"]) for x in r3]); re3 = np.array([float(x["r_pm"]) for x in r3])
ky3 = np.array([np.log((float(x["partner_mass_number"]) / (float(x["partner_mass_number"]) + 1)) * U * (2 * np.pi * C * float(x["nu_fundamental_cm1"])) ** 2) for x in r3])
e2 = {k: f(re3, rk3) - ky3 for k, f in models.items()}
check("round 3 data present (CuH AgH)", [x["molecule"] for x in r3] == ["CuH", "AgH"])
check("PREDICTION HELD: core model overpredicts CuH and AgH by more than 1.3x, as registered", all(np.exp(e2["C"]) > 1.3), "CuH %.2f, AgH %.2f" % tuple(np.exp(e2["C"])))
pooled12 = {k: miss(np.concatenate([e6[k], e4[k], e2[k]])) for k in models}
print("      pooled held-out twelve, typical miss: " + "  ".join("%s %.3f" % (k, v) for k, v in pooled12.items()))
check("core model is still the best of the four on the pooled twelve", pooled12["C"] < min(pooled12["A"], pooled12["B"], pooled12["D"]))
check("KNOWN MISMATCH: no model gets CuH and AgH within 1.3x", all(np.exp(e2[k]).min() > 1.3 for k in models))

print("\n%d/%d checks pass" % (sum(results), len(results)))
sys.exit(0 if all(results) else 1)
