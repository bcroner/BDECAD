import sys
sys.dont_write_bytecode = True
import numpy as np
import stage_position as sp

res = []


def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name + ("  " + str(detail) if detail != "" else ""))
    return bool(ok)


d = sp.load_diatomics()
names = d["names"]
n = len(names)
y = np.log(d["k"])

# --- the hydrogen premise, as checks ---------------------------------------------------------
res.append(check("hydrogen has no completed levels", sp.levels(1) == 0))
res.append(check("pair term is exactly zero for every bond containing hydrogen",
                 all(sp.pair_term([a], [b])[0] == 0 for a, b in zip(d["ra"], d["rb"]) if 1 in (a, b))))
res.append(check("hydrogen has no spent-fuel or surface-fusion term (levels=0 gives zero in the product)",
                 sp.levels(1) * sp.mid(1) == 0))
res.append(check("positions: H 0.5, Al 0.375, Si 0.5, P 0.625, S 0.75 and Al-S each have 2 completed levels",
                 [round(sp.phi(x), 3) for x in (1, 13, 14, 15, 16)] == [0.5, 0.375, 0.5, 0.625, 0.75]
                 and all(sp.levels(x) == 2 for x in (13, 14, 15, 16))))
res.append(check("score gap is zero for every homonuclear bond",
                 all(sp.gap([a], [b])[0] == 0 for a, b in zip(d["ra"], d["rb"]) if a == b)))

# --- stiffness: plain law and pair term -------------------------------------------------------
res.append(check("123 molecules are present", n == 123, n))
Xp, Xq = sp.design("plain", d), sp.design("pair", d)
ep, eq = sp.loo_errors(Xp, y), sp.loo_errors(Xq, y)
res.append(check("plain power law: leave-one-out miss below 1.40x", sp.miss(ep) < 1.40, "%.3f" % sp.miss(ep)))
res.append(check("plain power law plus pair term: leave-one-out miss below the plain law and below 1.32x",
                 sp.miss(eq) < sp.miss(ep) and sp.miss(eq) < 1.32, "%.3f vs %.3f" % (sp.miss(eq), sp.miss(ep))))

# pair term frozen on the first 82 molecules, predicted on the last 41 (a registered out-of-sample test)
tr, te = np.arange(n) < 82, np.arange(n) >= 82
cp = np.linalg.lstsq(Xp[tr], y[tr], rcond=None)[0]
cq = np.linalg.lstsq(Xq[tr], y[tr], rcond=None)[0]
mp, mq = sp.miss(y[te] - Xp[te] @ cp), sp.miss(y[te] - Xq[te] @ cq)
res.append(check("KNOWN MISMATCH: the pair term frozen on the first 82 is worse than the plain law on the last 41",
                 mq > mp, "pair %.3fx vs plain %.3fx" % (mq, mp)))

# leave-one-element-out: every molecule containing an element is withheld
els = sorted(set(d["ra"]) | set(d["rb"]))
lp, lq = [], []
for e in els:
    te_ = np.array([e in (a, b) for a, b in zip(d["ra"], d["rb"])])
    for X, store in ((Xp, lp), (Xq, lq)):
        c = np.linalg.lstsq(X[~te_], y[~te_], rcond=None)[0]
        store += list(y[te_] - X[te_] @ c)
res.append(check("leave-one-element-out: pair term beats the plain law", sp.miss(np.array(lq)) < sp.miss(np.array(lp)),
                 "pair %.3fx vs plain %.3fx" % (sp.miss(np.array(lq)), sp.miss(np.array(lp)))))

# --- dipole: registered alphabetical split, form fixed in advance ----------------------------
obs = sp.load_observables()
dn = sorted(m for m, (u, D) in obs.items() if u is not None and m in names and d["ra"][names.index(m)] != d["rb"][names.index(m)])
ix = np.array([names.index(m) for m in dn])
r_, a_, b_ = d["r"][ix], d["ra"][ix], d["rb"][ix]
mu = np.array([obs[m][0] for m in dn])
res.append(check("51 heteronuclear molecules have a tabulated dipole", len(dn) == 51, len(dn)))
for lab, fit_i, test_i in (("A", np.arange(0, 51, 2), np.arange(1, 51, 2)), ("B", np.arange(1, 51, 2), np.arange(0, 51, 2))):
    c, A = sp.dipole_gap_fit(r_[fit_i], a_[fit_i], b_[fit_i], mu[fit_i])
    p = A * r_[test_i] * sp.gap(a_[test_i], b_[test_i], c)
    r2 = 1 - np.sum((mu[test_i] - p) ** 2) / np.sum((mu[test_i] - mu[test_i].mean()) ** 2)
    res.append(check("dipole split %s: held-out R^2 above 0.75 and levels weight negative" % lab, r2 > 0.75 and c < 0, "R2 %.2f c %+.2f" % (r2, c)))

# --- dissociation energy: gap adds binding beyond stiffness*length^2, c frozen from the dipole fit ---
dd = [m for m, (u, D) in obs.items() if D is not None and m in names]
jx = np.array([names.index(m) for m in dd])
yd = np.log([obs[m][1] for m in dd])
Es = d["k"][jx] * (d["r"][jx] * 1e-12) ** 2 * sp.N_A / 1000.0
g = sp.gap(d["ra"][jx], d["rb"][jx])
X0 = np.column_stack([np.ones(len(dd)), np.log(Es)])
X1 = np.column_stack([X0, g])
e0, e1 = sp.loo_errors(X0, yd), sp.loo_errors(X1, yd)
gc = np.linalg.lstsq(X1, yd, rcond=None)[0][-1]
res.append(check("dissociation energy: 116 molecules, gap coefficient positive (0.5 to 1.0), and gap lowers the leave-one-out miss",
                 len(dd) == 116 and 0.5 < gc < 1.0 and sp.miss(e1) < sp.miss(e0), "n %d coef %+.2f miss %.3f vs %.3f" % (len(dd), gc, sp.miss(e1), sp.miss(e0))))

print("%d/%d passed" % (sum(res), len(res)))
sys.exit(0 if all(res) else 1)
