#pragma once

#include "brians_3sat_solver.hpp"
#include "cad_chemistry_materials.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace bdecad::agsi {

struct HalideSatProofResult {
    bdecad::chemistry::HalideAuditReport audit;
    SatSolveResult                       sat_result;
    std::vector<Clause3CNF>              clauses;
    uint64_t                             master_sat_nand_addr = kConstFalseAddr;
    double                               ladder_d10_strength = 0.0;
    bool                                 ladder_metal_subclosed = false;
};

// Compiles Group 12 Halide Physical & Geometric Invariants into 3-CNF Clauses & 320-bit NAND Netlists
// Variable map (addresses kFirstVarAddr + 0..4):
//   v0 (addr 2): BOND_LENGTH_IN_COVALENT_IONIC_ENVELOPE
//   v1 (addr 3): VSEPR_D_INF_H_LINEAR_SYMMETRY
//   v2 (addr 4): THERMOCHEM_DISSOCIATION_BOUNDED
//   v3 (addr 5): HARD_SPHERE_PACKING_RADIUS_RATIO_VALID
//   v4 (addr 6): MASTER_PHYSICAL_CONSISTENCY_WITNESS
class Halide3SatVerifier {
public:
    static constexpr size_t kNumHalideVars = 6;

    static Clause3CNF make_unit_clause(uint64_t var_addr, bool negated) noexcept {
        Clause3CNF c{};
        c.lits[0] = Literal{var_addr, negated};
        c.lits[1] = Literal{kConstFalseAddr, false};
        c.lits[2] = Literal{kConstFalseAddr, false};
        c.confirmed_arity = 1;
        return c;
    }

    static Clause3CNF make_3clause(Literal a, Literal b, Literal c, uint8_t arity = 3) noexcept {
        Clause3CNF cl{};
        cl.lits[0] = a;
        cl.lits[1] = b;
        cl.lits[2] = c;
        cl.confirmed_arity = arity;
        return cl;
    }

    // Evaluates a candidate Group 12 halide claim, compiles its 3-CNF constraints into BriansArch NAND packets,
    // and runs Brians3SatSolver::solve(). Any physical/geometric violation yields sat == false (UNSAT).
    [[nodiscard]] static HalideSatProofResult verify_halide_claim_3sat(
        bdecad::chemistry::Group12Metal m,
        bdecad::chemistry::Halogen x,
        double claimed_bond_length_angstrom,
        double claimed_bond_angle_deg,
        double claimed_dissociation_kj_mol,
        uint8_t claimed_solid_cn,
        uint64_t pid = 12)
    {
        using namespace bdecad::chemistry;
        auto audit = MolecularAndMaterialsEngine::audit_halide_claim(
            m, x, claimed_bond_length_angstrom, claimed_bond_angle_deg,
            claimed_dissociation_kj_mol, claimed_solid_cn);

        constexpr uint64_t v_bond   = kFirstVarAddr + 0;
        constexpr uint64_t v_angle  = kFirstVarAddr + 1;
        constexpr uint64_t v_thermo = kFirstVarAddr + 2;
        constexpr uint64_t v_pack   = kFirstVarAddr + 3;
        constexpr uint64_t v_ladder = kFirstVarAddr + 4;
        constexpr uint64_t v_master = kFirstVarAddr + 5;

        std::vector<Clause3CNF> clauses;
        clauses.reserve(12);

        // 1. Axiomatic physical invariant requirements: v0, v1, v2, v3, and v4 must all hold TRUE
        clauses.push_back(make_unit_clause(v_bond,   false));
        clauses.push_back(make_unit_clause(v_angle,  false));
        clauses.push_back(make_unit_clause(v_thermo, false));
        clauses.push_back(make_unit_clause(v_pack,   false));
        clauses.push_back(make_unit_clause(v_ladder, false));
        clauses.push_back(make_unit_clause(v_master, false));

        // 2. Master consistency implication: (v_master -> v_bond) ^ ... encoded in 3-CNF
        clauses.push_back(make_3clause(Literal{v_master, true}, Literal{v_bond, false},   Literal{v_angle, false},  3));
        clauses.push_back(make_3clause(Literal{v_master, true}, Literal{v_thermo, false}, Literal{v_pack, false},   3));
        clauses.push_back(make_3clause(Literal{v_master, true}, Literal{v_ladder, false}, Literal{v_bond, false},   3));

        // 3. Inject empirical contradiction unit clauses (~v_k v FALSE v FALSE) for each flagged anomaly
        for (const auto& flag : audit.flags) {
            if (flag.rfind("BOND_LENGTH_RADIUS_VIOLATION", 0) == 0) {
                clauses.push_back(make_unit_clause(v_bond, true));
            } else if (flag.rfind("VSEPR_SYMMETRY_VIOLATION", 0) == 0) {
                clauses.push_back(make_unit_clause(v_angle, true));
            } else if (flag.rfind("THERMOCHEM_ENERGETIC_ANOMALY", 0) == 0) {
                clauses.push_back(make_unit_clause(v_thermo, true));
            } else if (flag.rfind("PACKING_GEOMETRY_VIOLATION", 0) == 0) {
                clauses.push_back(make_unit_clause(v_pack, true));
            }
        }

        // 3b. Evaluate AgeLadder & validated Rule D10 sub-closure invariants
        const uint8_t m_mass = static_cast<uint8_t>(m);
        const uint8_t x_mass = static_cast<uint8_t>(x);
        const bool subclosed = AgeLadder::is_subclosed(m_mass);
        const double d10_val = AgeLadder::strength_d10({m_mass, 0}, {x_mass, 0});
        if (!subclosed || d10_val != 0.0 || !AgeLadder::can_fuse({m_mass, 0})) {
            audit.passed = false;
            audit.flags.push_back("AGE_LADDER_D10_VIOLATION: Group 12 metal must sit at inner sub-closure (width - 6).");
            clauses.push_back(make_unit_clause(v_ladder, true));
        }

        // 4. Solve via DPLL/CDCL & compile hardware 320-bit NAND verification circuit
        SatSolveResult sat_res = Brians3SatSolver::solve(clauses, kNumHalideVars, pid);
        uint64_t next_addr = kFirstVarAddr + kNumHalideVars;
        uint64_t master_bit = kConstFalseAddr;
        (void)Brians3SatSolver::compile_clauses_to_nand(clauses, pid, next_addr, master_bit);

        return HalideSatProofResult{
            .audit = std::move(audit),
            .sat_result = std::move(sat_res),
            .clauses = std::move(clauses),
            .master_sat_nand_addr = master_bit,
            .ladder_d10_strength = d10_val,
            .ladder_metal_subclosed = subclosed
        };
    }

    // Converts a HalideSatProofResult into measurable LaTeX specification hooks for SpecVerifierVM
    [[nodiscard]] static std::unordered_map<std::string, double> to_spec_hooks(
        const HalideSatProofResult& proof)
    {
        return {
            {"halide_sat",          proof.sat_result.sat ? 1.0 : 0.0},
            {"halide_flag_count",   static_cast<double>(proof.audit.flags.size())},
            {"halide_clause_count", static_cast<double>(proof.clauses.size())},
            {"halide_nand_packets",    static_cast<double>(proof.sat_result.compiled_nand_checker.size())},
            {"ladder_d10_strength",    proof.ladder_d10_strength},
            {"ladder_metal_subclosed", proof.ladder_metal_subclosed ? 1.0 : 0.0}
        };
    }
};

} // namespace bdecad::agsi
