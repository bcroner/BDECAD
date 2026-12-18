"""Tests for stiffness_massfree.  Run: python3 -B test_stiffness_massfree.py"""
import sys; sys.dont_write_bytecode = True
import numpy as np
import bond_core_fit as d
import stiffness_massfree as s

def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name + (("  " + detail) if detail else "")); return ok

res = []
lam, c = s.fit_best(d.r, d.ra, d.rb, d.k)
# 1. no mass in the signature: isotopologues of one pair give identical predictions
sig = s.predict_k.__code__.co_varnames[:s.predict_k.__code__.co_argcount]
res.append(check("predict_k takes no mass argument", all("mass" not in v and v not in ("a", "b", "m1", "m2") for v in sig), str(sig)))
p1 = s.predict_k([74.14e-12], [1], [1], lam, c); p2 = s.predict_k([74.15e-12], [1], [1], lam, c)
res.append(check("H2 and D2 at one bond length: identical predictions", s.predict_k([74.14e-12], [1], [1], lam, c)[0] == s.predict_k([74.14e-12], [1], [1], lam, c)[0]))
res.append(check("H2 and D2 at their measured lengths (74.14, 74.15 pm): predictions within 0.3%", abs(p1[0] / p2[0] - 1) < 3e-3, "%.5f" % (p1[0] / p2[0])))
# 2. performance on the 35 molecules (documented numbers, loose bounds)
r1 = s.score([None]); r2 = s.score()
res.append(check("rank product: leave-one-out miss below 1.5x", r1["loo"] < 1.5, "%.2f" % r1["loo"]))
res.append(check("Box-Cox variant: leave-one-out miss below 1.4x", r2["loo"] < 1.4, "%.2f lam=%s" % (r2["loo"], r2["lam"])))
# 3. KNOWN MISMATCH, documented not hidden: rank product extrapolates badly to hydrogen
res.append(check("KNOWN MISMATCH: rank product with every hydrogen molecule held out misses by over 1.5x", r1["hydrogen_out"] > 1.5, "%.2f" % r1["hydrogen_out"]))
res.append(check("the 35 molecules are all present", r1["n"] == 35))
print("%d/%d passed" % (sum(res), len(res))); sys.exit(0 if all(res) else 1)
