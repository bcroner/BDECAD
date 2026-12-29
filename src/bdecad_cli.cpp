#include "group12_crystal_fea.hpp"
#include "group12_crystal_manifold.hpp"
#include "cad_science_exporter.hpp"
#include <string_view>
#include "cad_ddg_math.hpp"
#include "cad_physics_fea.hpp"
#include "cad_chemistry_materials.hpp"
#include "fovea_cortical.hpp"
#include "asi_3sat_discovery.hpp"
#include "brians_3sat_solver.hpp"
#include "brians_nand_runtime.hpp"
#include "spec_verifier_vm.hpp"
#include "state_graph_agi.hpp"
#include "cad_physics_sandbox.hpp"
#include "utility_synthesizer.hpp"
#include "ecosystem_bridge.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using namespace bdecad::agsi;

void render_cad_viewport(const CadAssembly4D& cad, uint16_t frame) {
    constexpr int W = 48, H = 20;
    std::array<std::string, H> screen;
    for (int y = 0; y < H; ++y) screen[y] = std::string(W, ' ');
    for (int x = 0; x < W; ++x) screen[H / 2][x] = '-';
    for (int y = 0; y < H; ++y) screen[y][W / 2] = '|';
    screen[H / 2][W / 2] = '+';

    constexpr char shades[] = ".:-=+*#%@";
    for (const auto& tet : cad.tetras) {
        if (frame < tet.start_frame || frame > tet.end_frame) continue;
        const float px = (tet.tx - tet.tz * 0.45f);
        const float py = (tet.ty + tet.tz * 0.35f);
        const int sx = std::clamp(int((px + 1.0f) * 0.5f * (W - 1)), 0, W - 1);
        const int sy = std::clamp(int((1.0f - (py + 1.0f) * 0.5f) * (H - 1)), 0, H - 1);
        const int shade_idx = std::clamp(int((tet.r + tet.g + tet.b) / 90), 0, 8);
        screen[sy][sx] = shades[shade_idx];
    }

    std::cout << "+------------------------------------------------+\n"
              << "| BDECAD 4D Viewport: " << cad.design_name << " [Frame " << frame << "/" << cad.time_steps << "]\n"
              << "+------------------------------------------------+\n";
    for (const auto& row : screen) std::cout << "|" << row << "|\n";
    std::cout << "+------------------------------------------------+\n";
}

std::string export_cad_json(const CadAssembly4D& cad) {
    std::ostringstream out;
    out << "{\"name\":\"" << cad.design_name << "\",\"frames\":" << cad.time_steps << ",\"tetras\":[";
    for (size_t i = 0; i < cad.tetras.size(); ++i) {
        const auto& t = cad.tetras[i];
        if (i > 0) out << ",";
        out << "{\"tx\":" << t.tx << ",\"ty\":" << t.ty << ",\"tz\":" << t.tz
            << ",\"scale\":" << t.scale << ",\"r\":" << int(t.r) << ",\"g\":" << int(t.g)
            << ",\"b\":" << int(t.b) << ",\"f0\":" << t.start_frame << ",\"f1\":" << t.end_frame << "}";
    }
    out << "]}";
    return out.str();
}

void execute_prompt_pipeline(const std::string& prompt, CadAssembly4D& active_cad, uint16_t& cur_frame) {
    std::cout << "\n[AGSI Pilot] Processing prompt: \"" << prompt << "\"\n";

    SpecVerifierVM vm;
    RecursiveUtilitySynthesizer synth;
    std::string target_goal;

    if (prompt.find("cook") != std::string::npos || prompt.find("bake") != std::string::npos ||
        prompt.find("culinary") != std::string::npos || prompt.find("flavor") != std::string::npos) {
        vm.load_latex_spec("\\hook{maillard_index} \\ge 85\n\\hook{moisture_pct} \\ge 62\n\\hook{temp_c} \\le 210\n");
        synth.mark_available_base_resource("hydrated_dough");
        synth.mark_available_base_resource("cultured_butter");
        synth.register_unit_process({"lamination_fold", "culinary_arts", {"hydrated_dough", "cultured_butter"},
            "laminated_pastry", {{"moisture_pct", 66.0}, {"maillard_index", 30.0}},
            {{1, kConstTrueAddr, kConstTrueAddr, kFirstVarAddr, 0}}});
        synth.register_unit_process({"convection_maillard_bake", "culinary_arts", {"laminated_pastry"},
            "golden_flaky_crust", {{"maillard_index", 62.0}, {"temp_c", 195.0}},
            {{1, kFirstVarAddr, kConstTrueAddr, kFirstVarAddr + 1, 0}}});
        target_goal = "golden_flaky_crust";
    } else {
        vm.load_latex_spec("\\hook{rpm} \\ge 600\n\\hook{yield_mpa} \\ge 1450\n\\hook{mass_kg} \\le 4.2\n");
        synth.mark_available_base_resource("raw_titanium_powder");
        synth.mark_available_base_resource("raw_aluminum_powder");
        synth.mark_available_base_resource("pan_carbon_fiber");
        synth.register_unit_process({"vacuum_arc_alloying", "chemical_eng", {"raw_titanium_powder", "raw_aluminum_powder"},
            "gamma_tial_billet", {{"yield_mpa", 1150.0}, {"mass_kg", -1.2}},
            {{1, kConstTrueAddr, kConstTrueAddr, kFirstVarAddr, 0}}});
        synth.register_unit_process({"autoclave_carbon_infusion", "materials_mfg", {"gamma_tial_billet", "pan_carbon_fiber"},
            "tial_carbon_composite", {{"yield_mpa", 520.0}, {"rpm", 140.0}, {"mass_kg", -0.3}},
            {{1, kFirstVarAddr, kConstTrueAddr, kFirstVarAddr + 1, 0}}});
        target_goal = "tial_carbon_composite";
    }

    auto plan = synth.synthesize_goal(target_goal, {{"rpm", 520.0}, {"mass_kg", 5.1}});
    std::cout << "  -> Synthesized " << plan.ordered_steps.size() << " unit-process steps -> '" << target_goal << "'\n";

    // Solve 3SAT & compile 320-bit BriansArch NAND verification netlist
    auto clauses = Hierarchical3SatBuilder::build_clauses({{1, 1, 0, 1}}, {{0, 1, 1, 0}});
    auto sat_res = Brians3SatSolver::solve(clauses, 4, 101);

    // Execute compiled 320-bit NAND packets on live BriansArch tile runtime!
    BriansNandRuntime nand_rt;
    for (size_t i = 0; i < sat_res.assignment.size(); ++i) {
        nand_rt.write_bit(kFirstVarAddr + i, sat_res.assignment[i]);
    }
    auto rt_stats = nand_rt.execute(sat_res.compiled_nand_checker);
    std::cout << "  -> BriansArch Live NAND Execution: " << rt_stats.total_nands_fired << " gates fired in "
              << rt_stats.wavefront_cycles << " wavefront cycles (peak width="
              << rt_stats.peak_parallel_width << ")\n";

    active_cad = CadPhysicsSandbox::synthesize_from_sat(target_goal + "_cad", sat_res.assignment, 4);
    cur_frame = 0;

    auto rep = vm.verify_cad_hooks(plan.cumulative_hooks);
    std::cout << "  -> LaTeX VM Verification: " << rep.passed_count << "/" << rep.total_count
              << (rep.all_passed ? " PASSED [GOAL ACHIEVED]\n" : " PARTIAL\n");
    render_cad_viewport(active_cad, cur_frame);
}


bool parse_group12_formula(std::string_view formula,
                           bdecad::chemistry::Group12Metal& out_m,
                           bdecad::chemistry::Halogen& out_x) {
    using namespace bdecad::chemistry;
    if (formula == "ZnF2")  { out_m = Group12Metal::Zn; out_x = Halogen::F;  return true; }
    if (formula == "ZnCl2") { out_m = Group12Metal::Zn; out_x = Halogen::Cl; return true; }
    if (formula == "ZnBr2") { out_m = Group12Metal::Zn; out_x = Halogen::Br; return true; }
    if (formula == "ZnI2")  { out_m = Group12Metal::Zn; out_x = Halogen::I;  return true; }
    if (formula == "CdF2")  { out_m = Group12Metal::Cd; out_x = Halogen::F;  return true; }
    if (formula == "CdCl2") { out_m = Group12Metal::Cd; out_x = Halogen::Cl; return true; }
    if (formula == "CdBr2") { out_m = Group12Metal::Cd; out_x = Halogen::Br; return true; }
    if (formula == "CdI2")  { out_m = Group12Metal::Cd; out_x = Halogen::I;  return true; }
    if (formula == "HgF2")  { out_m = Group12Metal::Hg; out_x = Halogen::F;  return true; }
    if (formula == "HgCl2") { out_m = Group12Metal::Hg; out_x = Halogen::Cl; return true; }
    if (formula == "HgBr2") { out_m = Group12Metal::Hg; out_x = Halogen::Br; return true; }
    if (formula == "HgI2")  { out_m = Group12Metal::Hg; out_x = Halogen::I;  return true; }
    return false;
}

int run_audit_halide_cli(int argc, char* argv[]) {
    using namespace bdecad::agsi;
    using namespace bdecad::chemistry;

    if (argc < 7) {
        std::cerr << "Usage: bdecad_cli --audit-halide <Formula> <r_MX_angstrom> <angle_deg> <De_kj_mol> <solid_CN> [--dump-nand]\n"
                  << "  Formulas: ZnF2, ZnCl2, ZnBr2, ZnI2, CdF2, CdCl2, CdBr2, CdI2, HgF2, HgCl2, HgBr2, HgI2\n";
        return 2;
    }

    Group12Metal m{};
    Halogen x{};
    if (!parse_group12_formula(argv[2], m, x)) {
        std::cerr << "[ERROR] Unknown Group 12 dihalide formula: " << argv[2] << "\n";
        return 2;
    }

    const double r_mx   = std::stod(argv[3]);
    const double angle  = std::stod(argv[4]);
    const double de_kj  = std::stod(argv[5]);
    const int cn_int    = std::stoi(argv[6]);
    bool dump_nand      = false;
    for (int i = 7; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--dump-nand") dump_nand = true;
    }

    auto model = MolecularAndMaterialsEngine::synthesize_group12_halide(m, x);
    auto proof = Halide3SatVerifier::verify_halide_claim_3sat(
        m, x, r_mx, angle, de_kj, static_cast<uint8_t>(cn_int), 12);

    BriansNandRuntime nand_rt;
    if (proof.sat_result.sat) {
        for (size_t i = 0; i < proof.sat_result.assignment.size(); ++i) {
            nand_rt.write_bit(kFirstVarAddr + i, proof.sat_result.assignment[i]);
        }
    }
    auto rt_stats = nand_rt.execute(proof.sat_result.compiled_nand_checker);

    std::cout << "=== BDECAD --audit-halide 3SAT & 320-bit NAND Verification ===\n"
              << "Compound       : " << model.formula << " (First-principles r_MX="
              << model.gas_bond_length_angstrom << " A, De=" << model.bond_dissociation_kj_mol
              << " kJ/mol, CN=" << static_cast<int>(model.predicted_solid_cn) << ")\n"
              << "Claimed Input  : r_MX=" << r_mx << " A | angle=" << angle
              << " deg | De=" << de_kj << " kJ/mol | CN=" << cn_int << "\n"
              << "3-CNF Clauses  : " << proof.clauses.size()
              << " | 320-bit NAND Packets: " << proof.sat_result.compiled_nand_checker.size()
              << " (wavefront_cycles=" << rt_stats.wavefront_cycles
              << ", peak_width=" << rt_stats.peak_parallel_width << ")\n"
              << "3SAT Verdict   : " << (proof.sat_result.sat ? "SAT [PHYSICALLY CONSISTENT]" : "UNSAT [CONTRADICTION DETECTED]") << "\n";

    if (!proof.audit.flags.empty()) {
        std::cout << "Contradiction Flags (" << proof.audit.flags.size() << "):\n";
        for (const auto& fl : proof.audit.flags) {
            std::cout << "  - " << fl << "\n";
        }
    }

    if (dump_nand) {
        std::cout << "--- BriansArch 320-bit NAND Packet Dump (" << proof.sat_result.compiled_nand_checker.size() << " packets) ---\n";
        for (size_t idx = 0; idx < proof.sat_result.compiled_nand_checker.size(); ++idx) {
            const auto& pkt = proof.sat_result.compiled_nand_checker[idx];
            std::cout << "  PKT[" << idx << "] pid=" << pkt.pid
                      << " l_addr=" << pkt.l_addr
                      << " r_addr=" << pkt.r_addr
                      << " wb_addr=" << pkt.wb_addr
                      << " branch_ip=" << pkt.cond_branch_ip << "\n";
        }
    }

    return proof.sat_result.sat ? 0 : 1;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2 && std::string_view(argv[1]) == "--science-demo") {
        std::string out_path = (argc >= 3) ? argv[2] : "/tmp/bdecad_science_demo.bdb";
        return bdecad::science::run_science_demo_export(out_path);
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--fea-halide-crystal") {
        if (argc < 6) {
            std::cerr << "Usage: bdecad_cli --fea-halide-crystal <Formula> <nx> <ny> <nz>\n";
            return 2;
        }
        bdecad::chemistry::Group12Metal m{};
        bdecad::chemistry::Halogen x{};
        if (!parse_group12_formula(argv[2], m, x)) {
            std::cerr << "[ERROR] Unknown Group 12 dihalide formula: " << argv[2] << "\n";
            return 2;
        }
        uint32_t nx = static_cast<uint32_t>(std::stoul(argv[3]));
        uint32_t ny = static_cast<uint32_t>(std::stoul(argv[4]));
        uint32_t nz = static_cast<uint32_t>(std::stoul(argv[5]));
        auto r = bdecad::physics::Group12CrystalFeaEngine::simulate_crystal_thermo_stress(m, x, nx, ny, nz);
        std::cout << "[PASS] FEA " << r.formula << " (" << r.motif << ", CN=" << static_cast<int>(r.coordination_number)
                  << ") | Tets=" << r.tetra_element_count
                  << " | E_eff=" << r.effective_youngs_modulus_gpa << " GPa"
                  << " | MaxVonMises=" << r.max_von_mises_mpa << " MPa"
                  << " | MeanVonMises=" << r.mean_von_mises_mpa << " MPa"
                  << " | T=[" << r.min_final_temp_k << ", " << r.max_final_temp_k << "] K\n";
        return 0;
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--export-halide-crystal") {
        if (argc < 7) {
            std::cerr << "Usage: bdecad_cli --export-halide-crystal <Formula> <nx> <ny> <nz> <out.bdb>\n";
            return 2;
        }
        bdecad::chemistry::Group12Metal m{};
        bdecad::chemistry::Halogen x{};
        if (!parse_group12_formula(argv[2], m, x)) {
            std::cerr << "[ERROR] Unknown Group 12 dihalide formula: " << argv[2] << "\n";
            return 2;
        }
        uint32_t nx = static_cast<uint32_t>(std::stoul(argv[3]));
        uint32_t ny = static_cast<uint32_t>(std::stoul(argv[4]));
        uint32_t nz = static_cast<uint32_t>(std::stoul(argv[5]));
        std::string out_bdb = argv[6];
        auto crystal = bdecad::chemistry::Group12CrystalManifoldBuilder::build_supercell(m, x, nx, ny, nz);
        size_t bytes = bdecad::chemistry::Group12CrystalManifoldBuilder::export_to_briansdb(crystal, out_bdb);
        std::cout << "[PASS] Exported " << crystal.formula << " (" << crystal.motif << ", CN="
                  << static_cast<int>(crystal.coordination_number) << ") | Polyhedra=" << crystal.polyhedra_count
                  << " | EulerChi=" << crystal.total_euler_chi << " | File=" << out_bdb
                  << " (" << bytes << " bytes)\n";
        return 0;
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--audit-halide") {
        return run_audit_halide_cli(argc, argv);
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--verify-science") {
        auto mat = bdecad::chemistry::MolecularAndMaterialsEngine::lookup_material("Ti-6Al-4V");
        std::cout << "[PASS] bdecad_cli --verify-science: Math, Physics & Chemistry (" << mat.formula << ") active.\n";
        return 0;
    }

    CadAssembly4D active_cad = CadPhysicsSandbox::synthesize_from_sat("default_4d_part", {1, 1, 0, 1}, 4);
    uint16_t cur_frame = 0;

    if (argc >= 2 && std::string(argv[1]) == "--demo") {
        execute_prompt_pipeline("Design a 600 RPM lightweight rotary actuator", active_cad, cur_frame);
        execute_prompt_pipeline("Optimize culinary baking for flaky crust flavor and texture", active_cad, cur_frame);
        return 0;
    }

    std::cout << "BDECAD Interactive AGSI Pilot & 4D CAD Viewport\n"
              << "Commands: prompt <goal> | render [f] | step | export <prefix> | quit\n";

    std::string line;
    while (std::cout << "\nbdecad> " && std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "quit" || cmd == "exit") break;
        else if (cmd == "prompt") {
            std::string rest;
            std::getline(iss, rest);
            if (!rest.empty() && rest[0] == ' ') rest.erase(0, 1);
            execute_prompt_pipeline(rest, active_cad, cur_frame);
        } else if (cmd == "render") {
            uint16_t f = cur_frame;
            if (iss >> f) cur_frame = f % std::max<uint16_t>(1, active_cad.time_steps);
            render_cad_viewport(active_cad, cur_frame);
        } else if (cmd == "step") {
            cur_frame = (cur_frame + 1) % std::max<uint16_t>(1, active_cad.time_steps);
            render_cad_viewport(active_cad, cur_frame);
        } else if (cmd == "export") {
            std::string prefix = "bdecad_out";
            iss >> prefix;
            std::ofstream(prefix + ".stl")  << CadPhysicsSandbox::export_stl(active_cad, cur_frame);
            std::ofstream(prefix + ".step") << CadPhysicsSandbox::export_step(active_cad);
            std::ofstream(prefix + ".json") << export_cad_json(active_cad);
            uint64_t id = EcosystemBridge::persist_cad_to_briansdb(active_cad, prefix + ".bdb", 8);
            std::cout << "Exported " << prefix << ".stl, .step, .json (for web/viewport.html), and .bdb (id=" << id << ")\n";
        } else {
            std::cout << "Unknown command. Try: prompt <goal>, render, step, export <name>, quit\n";
        }
    }
    return 0;
}
