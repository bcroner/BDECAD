# BDECAD

**Logic-Verified C++20 Computer-Aided Design & Scientific Simulation Kernel**

`BDECAD` combines 3SAT/logic design verification with integrated **Mathematics**, **Physics**, and **Chemistry & Materials** solvers and direct [BriansDB](https://github.com) (`.bdb` / `BDB1`) manifold export.

---

## Best fit so far: diatomic bond energies (31 December 2026)

**Author's note:** This is the best fit I could find, but I feel that it is most likely that we are working with mostly falsified data.

That is the author's view. The tests in this repository did not check for falsified data, and none of them showed it.

**The model** is a similarity smoother. It predicts the bond energy of a two-atom molecule without hydrogen from measured molecules whose atoms sit at similar places on the author's age ladder. It is fitted on 892 molecules: the Huber-Herzberg and Luo compilations, plus newer values found through PubMed, mostly read from abstracts (DOIs in [`data/newer_D0_pubmed.csv`](data/newer_D0_pubmed.csv)).

| Tested on | Average miss (kJ/mol) |
|---|---|
| 78 molecules in neither compilation, predicted before they were looked up | 49 |
| 140 molecules held back from the fit | 39 (the version picked in advance: 42) |
| 185 newer measurements, with whole papers held out | 38 |
| Target | 23 or less: **not met** |

The first two rows were scored before the newer values were added to the fit.

- The ladder positions it uses are the numbers chemists call atomic numbers, so these tests cannot tell it apart from the ordinary periodic table.
- For comparison, the D10 rule (labelled validated in the C++ code in `include/`) misses by 85 on the 140 held-back molecules.
- Its predictions for all 4,186 pairs are in [`results/predictions_all_pairs_updated.csv`](results/predictions_all_pairs_updated.csv). 38 come out below zero, which is impossible. None is precise enough for engineering or safety work.
- Every test, passed or failed: [`results/REPORT.md`](results/REPORT.md) and [`LESSONS.md`](LESSONS.md). The step-by-step history is on the branch `reset-2026-12-31`.
- To rebuild the predictions: `pip install numpy pandas scipy scikit-learn`, then `python experiments/reset_round8.py`.

---

## Integrated Scientific Tracks (`include/`)

1. **Track 1 — Mathematics (`include/cad_ddg_math.hpp`):**
   * Discrete Differential Geometry (DEC) cotangent Laplace–Beltrami curvature and Gauss–Bonnet Euler characteristic verification (`\chi = 2` for closed genus-0 manifolds).
   * Iterative Gauss-Newton / position-based geometric sketch constraint solver.
2. **Track 2 — Physics (`include/cad_physics_fea.hpp`):**
   * 3D linear tetrahedral Finite Element Analysis (FEA) computing Hooke's isotropic elasticity stress tensors and Von Mises yield stress (`\sigma_{vm}`).
   * DEC cotangent Laplace–Beltrami transient heat diffusion solver (`\partial T / \partial t = \alpha \Delta_M T`).
3. **Track 3 — Chemistry & Materials (`include/cad_chemistry_materials.hpp`):**
   * VSEPR bond-angle and Lennard-Jones 12-6 / harmonic force-field molecular geometry optimizer.
   * Thermochemical and structural materials catalog (`Ti-6Al-4V`, `Al-7075-T6`, `SiC`) feeding Track 2 FEA directly.

---

## Build, Verification & `.bdb` Export

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j

# Run unit tests for Tracks 1-3
./test_cad_ddg_math
./test_cad_physics_fea
./test_cad_chemistry_materials

# Verify CLI scientific engines & export a solved CAD manifold to BriansDB (.bdb)
./bdecad_cli --verify-science
./bdecad_cli --science-demo /tmp/bdecad_science_demo.bdb
```

---

## **A gift to society: no patents, no private enclosure**

**The author has disposed of all pending patent rights on this work. It is a gift to the public. No one may patent it, and no one may take it private. Anyone who uses, changes or runs it as a network service must share their source under the same license (AGPL-3.0-or-later), so it stays open and cannot be enclosed as a company's own.**

## License

Licensed under the **GNU AGPL, version 3 or later** — see `LICENSE` for details.
