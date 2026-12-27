# BDECAD

**Logic-Verified C++20 Computer-Aided Design & Scientific Simulation Kernel**

`BDECAD` combines 3SAT/logic design verification with integrated **Mathematics**, **Physics**, and **Chemistry & Materials** solvers and direct [BriansDB](https://github.com) (`.bdb` / `BDB1`) manifold export.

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

## License

Licensed under the **AGPL-3.0 License** — see `LICENSE` for details.
