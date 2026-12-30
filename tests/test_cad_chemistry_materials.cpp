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

    // 5. Verify AgeLadder & validated Rule D10 (P009 & P010) parity with Python kernel
    assert(!AgeLadder::can_fuse({1, 0}) && AgeLadder::can_fuse({2, 0}));
    for (uint8_t m : {2, 10, 18, 36, 54, 86, 118}) {
        assert(AgeLadder::is_closed(m));
        assert(AgeLadder::effective_fill_d10(m) == 0.0);
        assert(AgeLadder::strength_d10({m, 0}, {9, 0}) == 0.0);
    }
    for (uint8_t m : {30, 48, 80, 112}) {
        assert(AgeLadder::is_subclosed(m));
        assert(AgeLadder::effective_fill_d10(m) == 0.0);
        assert(AgeLadder::strength_d10_hydrogen({m, 0}) == 0.0);
    }
    assert(std::fabs(AgeLadder::effective_fill_d10(31) - (1.0 / 6.0)) < 1e-12);
    assert(std::fabs(AgeLadder::effective_fill_d10(35) - (5.0 / 6.0)) < 1e-12);
    // Li (3) + O (8): fills 1/8 and 6/8 on level 2 -> comp=0.875, strength = 0.875 * (0.125/2 + 0.75/2)
    double li_o = AgeLadder::strength_d10({3, 0}, {8, 0});
    assert(std::fabs(li_o - 0.875 * (0.125 / 2.0 + 0.75 / 2.0)) < 1e-12);
    assert(AgeLadder::strength_d10_aged({3, 32}, {8, 0}) == 0.0);

    std::cout << "[PASS] BDECAD Track 3: Group 12 halides, analytical Morse relaxation & fraud auditor verified.\n";
    return 0;
}
