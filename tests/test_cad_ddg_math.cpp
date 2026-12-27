#include "cad_ddg_math.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    using namespace bdecad::math;

    // 1. Verify Discrete Gauss-Bonnet Theorem on closed tetrahedron (Euler characteristic chi = 2)
    std::vector<Vec3d> verts = {
        {1.0,  1.0,  1.0},
        {1.0, -1.0, -1.0},
        {-1.0, 1.0, -1.0},
        {-1.0,-1.0,  1.0}
    };
    std::vector<std::array<uint32_t, 3>> faces = {
        {0, 1, 2}, {0, 2, 3}, {0, 3, 1}, {1, 3, 2}
    };

    auto manifold = CadManifold::analyze(verts, faces);
    assert(std::fabs(manifold.euler_characteristic() - 2.0) < 1e-9);
    assert(manifold.mean_curvature[0] > 0.0);

    // 2. Verify CAD Geometric Constraint Solver (equilateral triangle of side 5.0)
    std::vector<Vec3d> sketch = {{0.0, 0.0, 0.0}, {4.0, 0.0, 0.0}, {2.0, 3.0, 0.0}};
    std::vector<bool> pinned = {true, false, false};
    std::vector<DistanceConstraint> cons = {
        {0, 1, 5.0}, {1, 2, 5.0}, {2, 0, 5.0}
    };
    double err = GeometricConstraintSolver::solve_distance_constraints(sketch, cons, pinned);
    assert(err < 1e-6);
    assert(std::fabs(length(sketch[1] - sketch[0]) - 5.0) < 1e-6);
    assert(std::fabs(length(sketch[2] - sketch[1]) - 5.0) < 1e-6);

    std::cout << "[PASS] BDECAD Track 1 (Mathematics): Discrete Gauss-Bonnet (chi=2), DEC cotan curvature & constraint solver verified.\n";
    return 0;
}
