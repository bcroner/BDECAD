#include "group12_crystal_fea.hpp"
#include <cassert>
#include <iomanip>
#include <iostream>

int main() {
    using namespace bdecad::chemistry;
    using namespace bdecad::physics;

    auto r_zncl2 = Group12CrystalFeaEngine::simulate_crystal_thermo_stress(Group12Metal::Zn, Halogen::Cl, 2, 2, 1);
    auto r_cdi2  = Group12CrystalFeaEngine::simulate_crystal_thermo_stress(Group12Metal::Cd, Halogen::I,  2, 2, 2);
    auto r_hgcl2 = Group12CrystalFeaEngine::simulate_crystal_thermo_stress(Group12Metal::Hg, Halogen::Cl, 3, 2, 1);

    assert(r_zncl2.tetra_element_count == 16);
    assert(r_cdi2.tetra_element_count  == 64);
    assert(r_hgcl2.tetra_element_count == 72);

    // Network/layered crystals (ZnCl2, CdI2) must exhibit higher stiffness & Von Mises stress than molecular HgCl2 under identical strain
    assert(r_zncl2.max_von_mises_mpa > r_hgcl2.max_von_mises_mpa);
    assert(r_cdi2.max_von_mises_mpa  > r_hgcl2.max_von_mises_mpa);
    assert(r_zncl2.min_final_temp_k > 300.0 && r_zncl2.max_final_temp_k <= 550.0);

    for (const auto& r : {r_zncl2, r_cdi2, r_hgcl2}) {
        std::cout << std::left << std::setw(6) << r.formula
                  << " | CN=" << static_cast<int>(r.coordination_number)
                  << " | Tets=" << std::setw(3) << r.tetra_element_count
                  << " | E_eff=" << std::fixed << std::setprecision(2) << r.effective_youngs_modulus_gpa << " GPa"
                  << " | MaxVM=" << std::setprecision(2) << r.max_von_mises_mpa << " MPa"
                  << " | T_range=[" << std::setprecision(1) << r.min_final_temp_k << ", " << r.max_final_temp_k << "] K\n";
    }

    std::cout << "[PASS] Group12CrystalFeaEngine: Track 2 3D tetrahedral FEA & DEC heat diffusion verified across ZnCl4, CdI2 & HgCl2.\n";
    return 0;
}
