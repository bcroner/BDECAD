#include "cad_chemistry_materials.hpp"
#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>

int main() {
    using namespace bdecad::chemistry;
    constexpr double DEG2RAD = 3.14159265358979323846 / 180.0;

    // 1. Verify analytical Morse + VSEPR relaxation on distorted H2O
    std::vector<AtomNode> h2o = {
        {8, "O", 15.999, 3.15, 0.636, -0.82, {0.0, 0.0, 0.0}},
        {1, "H",  1.008, 0.40, 0.000,  0.41, {1.15, 0.0, 0.0}},
        {1, "H",  1.008, 0.40, 0.000,  0.41, {-0.10, 1.10, 0.0}}
    };
    std::vector<CovalentBond> bonds = {
        {0, 1, 0.9584, 4500.0, 463.0},
        {0, 2, 0.9584, 4500.0, 463.0}
    };
    std::vector<BondAngle> angles = {
        {1, 0, 2, 104.45 * DEG2RAD, 460.0}
    };

    double e_before = MolecularAndMaterialsEngine::compute_potential_energy(h2o, bonds, angles);
    double e_after  = MolecularAndMaterialsEngine::relax_geometry(h2o, bonds, angles, 300, 0.01);
    assert(e_after < e_before && e_after < 1e-3);

    // 2. Synthesize & relax all 12 Group 12 dihalides (Zn, Cd, Hg x F, Cl, Br, I)
    const std::array<Group12Metal, 3> metals = {Group12Metal::Zn, Group12Metal::Cd, Group12Metal::Hg};
    const std::array<Halogen, 4> halogens    = {Halogen::F, Halogen::Cl, Halogen::Br, Halogen::I};

    std::cout << "=== BDECAD Track 3: Group 12 Dihalides First-Principles Audit ===\n";
    for (auto m : metals) {
        for (auto x : halogens) {
            auto model = MolecularAndMaterialsEngine::synthesize_group12_halide(m, x);
            double final_e = MolecularAndMaterialsEngine::relax_geometry(
                model.gas_monomer_atoms, model.gas_monomer_bonds, model.gas_monomer_angles, 400, 0.01);
            assert(final_e < 1e-2);

            double r1 = length(model.gas_monomer_atoms[1].pos_angstrom - model.gas_monomer_atoms[0].pos_angstrom);
            assert(std::fabs(r1 - model.gas_bond_length_angstrom) < 0.01);

            auto clean_audit = MolecularAndMaterialsEngine::audit_halide_claim(
                m, x, r1, 180.0, model.bond_dissociation_kj_mol, model.predicted_solid_cn);
            assert(clean_audit.passed);

            std::cout << std::left << std::setw(6) << model.formula
                      << " | r_MX=" << std::fixed << std::setprecision(3) << r1 << " A"
                      << " | cov=" << std::setprecision(2) << model.covalency_index
                      << " | De=" << std::setprecision(1) << model.bond_dissociation_kj_mol << " kJ/mol"
                      << " | CN=" << static_cast<int>(model.predicted_solid_cn)
                      << " (" << model.predicted_lattice_motif << ")\n";
        }
    }

    // 3. Verify HalideConsistencyAuditor catches fabricated/impossible experimental claims
    auto bogus_hgcl2 = MolecularAndMaterialsEngine::audit_halide_claim(
        Group12Metal::Hg, Halogen::Cl, 2.28, 109.5, 420.0, 8);
    assert(!bogus_hgcl2.passed && bogus_hgcl2.flags.size() >= 3);

    // 4. Verify Thermochemical Materials Catalog -> Track 2 FEA bridge
    auto sic = MolecularAndMaterialsEngine::lookup_material("SiC");
    assert(sic.melting_point_k == 3003.0);
    assert(sic.structural_props.youngs_modulus_pa == 410.0e9);

    std::cout << "[PASS] BDECAD Track 3: Group 12 halides, analytical Morse relaxation & fraud auditor verified.\n";
    return 0;
}
