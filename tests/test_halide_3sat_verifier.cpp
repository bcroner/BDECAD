#include "spec_verifier_vm.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace bdecad::agsi;
    using namespace bdecad::chemistry;

    SpecVerifierVM vm;
    vm.load_latex_spec(R"(
        \hook{halide_sat} = 1
        \hook{halide_flag_count} = 0
        \hook{halide_nand_packets} \ge 10
        \hook{ladder_metal_subclosed} = 1
        \hook{ladder_d10_strength} = 0
    )");

    // 1. All 12 first-principles Group 12 dihalides must compile to NAND netlists & prove SAT
    const Group12Metal metals[] = {Group12Metal::Zn, Group12Metal::Cd, Group12Metal::Hg};
    const Halogen halogens[]    = {Halogen::F, Halogen::Cl, Halogen::Br, Halogen::I};

    for (auto m : metals) {
        for (auto x : halogens) {
            auto model = MolecularAndMaterialsEngine::synthesize_group12_halide(m, x);
            HalideSatProofResult proof;
            auto rep = vm.verify_halide_claim(
                m, x,
                model.gas_bond_length_angstrom,
                180.0,
                model.bond_dissociation_kj_mol,
                model.predicted_solid_cn,
                &proof);

            assert(proof.sat_result.sat == true);
            assert(proof.ladder_metal_subclosed == true);
            assert(proof.ladder_d10_strength == 0.0);
            assert(proof.audit.flags.empty());
            assert(!proof.sat_result.compiled_nand_checker.empty());
            assert(rep.all_passed);
        }
    }

    // 2. Fabricated/p-hacked HgCl2 claim (bent 109.5 deg angle, bogus 420 kJ/mol De, impossible CN=8 packing)
    //    must inject contradiction clauses into Brians3SatSolver and prove UNSAT!
    HalideSatProofResult bogus_proof;
    auto bogus_rep = vm.verify_halide_claim(
        Group12Metal::Hg, Halogen::Cl,
        2.28, 109.5, 420.0, 8,
        &bogus_proof);

    assert(bogus_proof.sat_result.sat == false);
    assert(bogus_proof.audit.flags.size() >= 3);
    assert(!bogus_rep.all_passed);

    std::cout << "[PASS] Halide3SatVerifier + SpecVerifierVM: 12/12 honest MX2 proved SAT ("
              << bogus_proof.sat_result.compiled_nand_checker.size()
              << " 320-bit NAND packets) | Fabricated HgCl2 proved UNSAT ("
              << bogus_proof.audit.flags.size() << " contradiction flags).\n";
    return 0;
}
