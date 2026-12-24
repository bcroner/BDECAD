# Results, v15 (third field per part, rational coefficients, larger order wins)

Run 2026-12-24 on the linked computer's compute VM, in four stages. Rules and predictions: rules_registered_v15_third_field_order_and_dominance.md (with supplement v15a registered before its run). The reference model is mine, so a pass means the circuit matches the registered rules, not that the rules are the intended mathematics.

## Stage 1, part adder (143,702 NANDs)
- P1.1 gate count: predicted 300,000 to 900,000; got 143,702. MISSED on the low side (the adder is smaller than I estimated).
- P1.2: 307 cases (zero + x, equal order, cancellation, larger order wins at all 72 order pairs, numerator and denominator overflow, invalid y of 0 and 2^64-1, invalid o), 0 mismatches. Coverage gap: with magnitudes up to 10^18, only 6 of 30 equal-order sums and 18 of 30 cancellations succeeded (the rest overflowed by rule). Supplement v15a (registered before running): 60 equal-order sums and 30 cancellations at magnitude at most 10^6: 90 of 90 succeeded, 0 mismatches.
- P1.3 hand-expected: 3H + 2H = 5H, H + 3 = H, 3 + e = 3, e + e^2 = e, (1/2)H + (1/3)H = (5/6)H, 1/2 - 1/2 = canonical zero, H^2 + H^2 = 2H^2: 7 of 7.

## Stage 2, multiply (650,085 NANDs)
- P2.1 gate count within the predicted 0.4M to 1.5M. P2.2: 300 cases, 0 mismatches; 284 successes, 240 with a nonzero result order (target 60). P2.3 hand-expected: (1/2)H times (1/3)e = 1/6 finite; H times H = H^2; (3 + e i) times 2 = 6 real and 2e imaginary: 3 of 3.

## Stage 3, reciprocal (1,039,051 NANDs including the 855,625-gate RECIPX core)
- P3.1 gate count within 1.0M to 2.5M. FIRST RUN FAILED: 119 of 360 cases mismatched and one hand check failed (1/(H + 5i)). Two causes, both found by the registered tests: (1) a circuit bug, the dominance comparison had the wrong polarity (a > b was read as a < b); fixed in the circuit; (2) a bug in my reference, which let a zero part count as the dominant one (10 of the mismatches). After both fixes: 360 cases, 0 mismatches (218 successes: unequal orders 75, equal orders 57, b zero 32, a zero 31, both zero 5), 6 of 6 hand-expected (1/(2H) = (1/2)e; 1/(H + 5i) = e - 5 e^2 i; 1/((1/2)H) = 2e; 1/(3i) = -(1/3) i; the 1/0 rule for +0 and -0). The post-fix run is the one counted.

## Stage 4, full instruction (1,984,013 NANDs)
- P4.1 gate count: predicted 2.0M to 4.5M; got 1,984,013. MISSED by 0.8 percent on the low side.
- P4.2: 420 instruction cases (registered 400): add 100, multiply 120, reciprocal 120, mixed-sign 40, large magnitudes 40; 0 mismatches. Outcomes: add 100 successes, multiply 125 successes and 30 FAILs, reciprocal 78 successes and 21 FAILs, mixed-sign 65 FAILs, 1 add FAIL.
- P4.3 machine: 30 programs, 538 cycles, 0 mismatches; successes: 42 add, 28 multiply, 16 reciprocal (targets 5, 5, 3 met); 285 mixed-sign FAILs, 135 multiply FAILs, 23 reciprocal FAILs. Coverage is now adequate for the three paths.
- P4.4 addresses 0 and 1 intact in every run: yes.
- P4.5 comparison with v14 on 500 old-style words translated into the new format (band codes become orders, integers become x/1): both fail 268; v14 fail and v15 success 213 (mixed-order sums, rational reciprocal outcomes, same-order sums of unlike denominators, per-term multiply, and so on); both succeed with identical value 18; both succeed and differ 1, where both results are exact zero and v14 kept a -0 pattern with denominator 28561 while v15 writes the canonical zero (0, 1, 0); v14 success and v15 FAIL 0. The same 500 translated cases against my v15 reference: 0 mismatches. This is stricter than P4.5 as registered (which allowed overflow differences): none occurred.

## What changed in the mathematics
- The band encoding is gone: y = 0 and y = 2^64-1 are reserved invalid denominators, orders live in a third field, any rational x/y coefficient is allowed at any order.
- A sum of different orders keeps the larger order and drops the smaller (H + 3 = H, 3 + e = 3, H + e = H): information is dropped on purpose.
- Multiply: four term products, each with its own overflow and order check (also for terms that are then dropped), combined by the part addition rule.
- Reciprocal: leading order in each part for unequal orders; equal orders use the finite RECIPX core; zero parts handled; 1/0 gives +-1 at order +1.

## Not done or limited
- Everything is leading order per part; nothing is exact beyond that.
- Orders beyond +-4, products or reciprocals that leave that range FAIL.
- The generator code is only in the compute VM's scratch folder (not in the repo); the circuits are rebuilt from it.
- Reference model is mine; long successful programs are untested beyond 6 instructions.
