#include "cad_chemistry_materials.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    using namespace bdecad::chemistry;

    // 1. Relax a distorted H2O molecule toward VSEPR equilibrium (r0 = 0.9584 A, theta0 = 104.45 deg)
    constexpr double DEG2RAD = 3.14159265358979323846 / 180.0;
    std::vector<AtomNode> h2o = {
        {8, "O", 15.999, 3.15, 0.636, {0.0, 0.0, 0.0}},
        {1, "H",  1.008, 0.40, 0.000, {1.15, 0.0, 0.0}},
        {1, "H",  1.008, 0.40, 0.000, {-0.10, 1.10, 0.0}}
    };
    std::vector<CovalentBond> bonds = {
        {0, 1, 0.9584, 4500.0},
        {0, 2, 0.9584, 4500.0}
    };
    std::vector<BondAngle> angles = {
        {1, 0, 2, 104.45 * DEG2RAD, 460.0}
    };

    double e_before = MolecularAndMaterialsEngine::compute_potential_energy(h2o, bonds, angles);
    double e_after  = MolecularAndMaterialsEngine::relax_geometry(h2o, bonds, angles, 400, 0.0002);
    assert(e_after < e_before && e_after < 0.05);

    double r_oh = length(h2o[1].pos_angstrom - h2o[0].pos_angstrom);
    assert(std::fabs(r_oh - 0.9584) < 0.01);

    // 2. Verify Thermochemical Materials Catalog -> Track 2 FEA bridge
    auto sic = MolecularAndMaterialsEngine::lookup_material("SiC");
    assert(sic.melting_point_k == 3003.0);
    assert(sic.structural_props.youngs_modulus_pa == 410.0e9);

    std::cout << "[PASS] BDECAD Track 3 (Chemistry & Materials): VSEPR/LJ molecular relaxation & thermochemical catalog verified.\n";
    return 0;
}
