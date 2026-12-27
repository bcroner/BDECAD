#include "cad_physics_fea.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    using namespace bdecad::math;
    using namespace bdecad::physics;

    // Aerospace Titanium Ti-6Al-4V material card
    IsotropicMaterial ti64{
        .name                  = "Ti-6Al-4V",
        .youngs_modulus_pa     = 113.8e9,
        .poissons_ratio        = 0.342,
        .yield_strength_pa     = 880.0e6,
        .thermal_diffusivity_m2s = 2.9e-6
    };

    // 1. Verify 3D Tetrahedral Uniaxial Tensile Stress (eps_zz = 0.001, lateral Poisson contraction -nu*eps_zz)
    std::array<Vec3d, 4> rest = {{
        {0.0, 0.0, 0.0},
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {0.0, 0.0, 1.0}
    }};
    double ez = 0.001;
    double ex = -ti64.poissons_ratio * ez;
    std::array<Vec3d, 4> disp = {{
        {0.0, 0.0, 0.0},
        {ex,  0.0, 0.0},
        {0.0, ex,  0.0},
        {0.0, 0.0, ez}
    }};

    StressTensor3D stress = CadPhysicsFeaSolver::evaluate_tetra_stress(rest, disp, ti64);
    double expected_szz = ti64.youngs_modulus_pa * ez; // 113.8 MPa
    assert(std::fabs(stress.szz - expected_szz) < 1.0);
    assert(std::fabs(stress.sxx) < 1.0 && std::fabs(stress.syy) < 1.0);
    assert(std::fabs(stress.von_mises() - expected_szz) < 1.0);
    assert(stress.von_mises() < ti64.yield_strength_pa); // Safety factor > 7.7x

    // 2. Verify DEC Cotangent Transient Heat Diffusion on a 3D surface
    std::vector<Vec3d> verts = {
        {1.0,  1.0,  1.0},
        {1.0, -1.0, -1.0},
        {-1.0, 1.0, -1.0},
        {-1.0,-1.0,  1.0}
    };
    std::vector<std::array<uint32_t, 3>> faces = {
        {0, 1, 2}, {0, 2, 3}, {0, 3, 1}, {1, 3, 2}
    };
    auto surface = CadManifold::analyze(verts, faces);
    std::vector<double> temp = {600.0, 300.0, 300.0, 300.0}; // Node 0 held at 600 K
    std::vector<bool> fixed = {true, false, false, false};

    CadPhysicsFeaSolver::step_heat_diffusion(surface, temp, fixed, 0.05, 0.1, 20);
    assert(temp[0] == 600.0);
    assert(temp[1] > 300.0 && temp[1] < 600.0);

    std::cout << "[PASS] BDECAD Track 2 (Physics): 3D Tetrahedral Hooke/Von-Mises FEA & DEC heat diffusion verified.\n";
    return 0;
}
