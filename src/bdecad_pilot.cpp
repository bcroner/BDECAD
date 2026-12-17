#include "fovea_cortical.hpp"
#include "asi_3sat_discovery.hpp"
#include "brians_3sat_solver.hpp"
#include "spec_verifier_vm.hpp"
#include "state_graph_agi.hpp"
#include "cad_physics_sandbox.hpp"
#include "utility_synthesizer.hpp"
#include "ecosystem_bridge.hpp"
#include <cassert>
#include <iostream>
#include <vector>

int main() {
    using namespace bdecad::agsi;

    // 1. Query SLAM Encyclopedic Knowledge
    std::vector<SlamTextHit> slam_corpus = {
        {"Titanium_Aluminide_Metallurgy", "Gamma-TiAl reinforced with carbon fiber achieves >1600 MPa at 3.85 g/cc.", 0.98},
        {"Rotary_Ballistics_Thermal", "Fluted cooling channels sustain >=600 RPM continuous cyclic operation.", 0.95}
    };
    auto hits = EcosystemBridge::query_slam_knowledge("TiAl", slam_corpus);
    assert(!hits.empty());

    // 2. Recursive Sub-Utility Builder: Chain chemical/manufacturing unit processes to synthesize unknown composite
    RecursiveUtilitySynthesizer synth;
    synth.mark_available_base_resource("raw_titanium_powder");
    synth.mark_available_base_resource("raw_aluminum_powder");
    synth.mark_available_base_resource("pan_carbon_fiber");

    synth.register_unit_process(UnitProcessStep{
        "vacuum_arc_alloying", "chemical_eng",
        {"raw_titanium_powder", "raw_aluminum_powder"}, "gamma_tial_billet",
        {{"yield_mpa", 1150.0}, {"mass_kg", -1.2}},
        {{1, kConstTrueAddr, kConstTrueAddr, kFirstVarAddr, 0}}
    });
    synth.register_unit_process(UnitProcessStep{
        "autoclave_carbon_infusion", "materials_mfg",
        {"gamma_tial_billet", "pan_carbon_fiber"}, "tial_carbon_composite",
        {{"yield_mpa", 520.0}, {"rpm", 140.0}, {"mass_kg", -0.3}},
        {{1, kFirstVarAddr, kConstTrueAddr, kFirstVarAddr + 1, 0}}
    });

    auto synth_plan = synth.synthesize_goal("tial_carbon_composite", {{"rpm", 520.0}, {"mass_kg", 5.1}});
    assert(synth_plan.success && synth_plan.ordered_steps.size() == 2);

    // 3. Verify synthesized recipe against LaTeX Specification VM
    SpecVerifierVM vm;
    vm.load_latex_spec(
        "\\hook{rpm} \\ge 600\n"
        "\\hook{yield_mpa} \\ge 1450\n"
        "\\hook{mass_kg} \\le 4.2\n"
    );
    auto vm_rep = vm.verify_cad_hooks(synth_plan.cumulative_hooks);
    assert(vm_rep.all_passed);

    // 4. Hierarchical 3SAT Discovery + BriansArch 320-Bit NAND Compilation
    auto clauses = Hierarchical3SatBuilder::build_clauses({{1, 1, 0, 1}}, {{0, 1, 1, 0}});
    auto sat_res = Brians3SatSolver::solve(clauses, 4, 88);
    assert(sat_res.sat);

    // 5. Synthesize 4D CAD Assembly, Export .stl/.step, and Persist to BriansDB (.bdb)
    auto cad_4d = CadPhysicsSandbox::synthesize_from_sat("bdecad_agsi_actuator", sat_res.assignment, 4);
    uint64_t db_id = EcosystemBridge::persist_cad_to_briansdb(cad_4d, "bdecad_cad_4d.bdb", 8);
    assert(db_id >= 1);

    std::cout << "BDECAD Unified AGSI Ecosystem Verification\n"
              << "  [1] SLAM Knowledge Hits:      " << hits.size() << " (" << hits[0].doc_title << ")\n"
              << "  [2] Recursive Synthesis Steps:" << synth_plan.ordered_steps.size()
              << " (" << synth_plan.ordered_steps[0].process_name << " -> "
              << synth_plan.ordered_steps[1].process_name << ")\n"
              << "  [3] LaTeX Spec Verification:  " << vm_rep.passed_count << "/" << vm_rep.total_count << " PASSED\n"
              << "  [4] 3SAT -> BriansArch NAND:  " << sat_res.compiled_nand_checker.size() << " packets\n"
              << "  [5] BriansDB 4D CAD Saved:    bdecad_cad_4d.bdb (id=" << db_id << ")\n";
    return 0;
}
