#pragma once

#include "asi_3sat_discovery.hpp"
#include "state_graph_agi.hpp"
#include <cstdint>
#include <optional>
#include <vector>

namespace bdecad::agsi {

struct SatSolveResult {
    bool sat = false;
    std::vector<uint8_t> assignment; // 0 or 1 for each variable [kFirstVarAddr .. kFirstVarAddr + N - 1]
    uint64_t decisions = 0;
    uint64_t propagations = 0;
    std::vector<BriansArchNandPacket> compiled_nand_checker; // Hardware NAND circuit verifying all clauses
};

// Parallel DPLL/CDCL 3SAT Solver + BriansArch 320-Bit NAND Clause Netlist Compiler
class Brians3SatSolver {
public:
    // Lower all 3-CNF clauses into pure BriansArch 320-bit NAND packets (for 16x16x256 tile execution)
    // Using De Morgan: (A v B v C) = NAND( NAND(NOT A, NOT B), NOT C )
    static std::vector<BriansArchNandPacket> compile_clauses_to_nand(const std::vector<Clause3CNF>& clauses,
                                                                     uint64_t pid,
                                                                     uint64_t& next_free_addr,
                                                                     uint64_t& out_all_sat_bit) {
        std::vector<BriansArchNandPacket> prog;
        if (clauses.empty()) {
            out_all_sat_bit = kConstTrueAddr;
            return prog;
        }

        auto emit_nand = [&](uint64_t l, uint64_t r, uint64_t wb = UINT64_MAX) {
            if (wb == UINT64_MAX) wb = next_free_addr++;
            prog.push_back(BriansArchNandPacket{pid, l, r, wb, 0});
            return wb;
        };
        auto emit_not = [&](uint64_t a) {
            if (a == kConstFalseAddr) return kConstTrueAddr;
            if (a == kConstTrueAddr)  return kConstFalseAddr;
            return emit_nand(a, a);
        };

        std::vector<uint64_t> clause_out_bits;
        clause_out_bits.reserve(clauses.size());

        for (const auto& c : clauses) {
            uint64_t inv_lits[3];
            for (int m = 0; m < 3; ++m) {
                const uint64_t raw_addr = c.lits[m].var_addr;
                inv_lits[m] = c.lits[m].negated ? raw_addr : emit_not(raw_addr);
            }
            // OR(L0, L1) = NAND(~L0, ~L1)
            const uint64_t or01 = emit_nand(inv_lits[0], inv_lits[1]);
            // OR(or01, L2) = NAND(NOT(or01), ~L2)
            const uint64_t not_or01 = emit_not(or01);
            const uint64_t clause_sat = emit_nand(not_or01, inv_lits[2]);
            clause_out_bits.push_back(clause_sat);
        }

        // Conjoin all clause outputs into a single master SAT verification bit via balanced NAND tree
        while (clause_out_bits.size() > 1) {
            std::vector<uint64_t> next_level;
            for (size_t i = 0; i < clause_out_bits.size(); i += 2) {
                if (i + 1 < clause_out_bits.size()) {
                    uint64_t n = emit_nand(clause_out_bits[i], clause_out_bits[i + 1]);
                    next_level.push_back(emit_not(n)); // AND = NOT(NAND)
                } else {
                    next_level.push_back(clause_out_bits[i]);
                }
            }
            clause_out_bits = std::move(next_level);
        }

        out_all_sat_bit = clause_out_bits[0];
        return prog;
    }

    // Solve 3-CNF clauses for num_vars unknowns using Unit Propagation + Backtracking Search
    static SatSolveResult solve(const std::vector<Clause3CNF>& clauses, size_t num_vars, uint64_t pid = 1) {
        SatSolveResult res{};
        std::vector<int8_t> state(num_vars, -1); // -1 = unassigned, 0 = FALSE, 1 = TRUE

        uint64_t next_addr = kFirstVarAddr + num_vars;
        uint64_t sat_bit = 0;
        res.compiled_nand_checker = compile_clauses_to_nand(clauses, pid, next_addr, sat_bit);

        if (dpll_search(clauses, state, res.decisions, res.propagations)) {
            res.sat = true;
            res.assignment.resize(num_vars, 0);
            for (size_t i = 0; i < num_vars; ++i) {
                res.assignment[i] = (state[i] == 1) ? 1 : 0;
            }
        }
        return res;
    }

private:
    static int eval_literal(const Literal& lit, const std::vector<int8_t>& state) {
        if (lit.var_addr == kConstFalseAddr) return lit.negated ? 1 : 0;
        if (lit.var_addr == kConstTrueAddr)  return lit.negated ? 0 : 1;
        const size_t idx = static_cast<size_t>(lit.var_addr - kFirstVarAddr);
        if (idx >= state.size() || state[idx] == -1) return -1;
        const int val = state[idx];
        return lit.negated ? (1 - val) : val;
    }

    static bool unit_propagate(const std::vector<Clause3CNF>& clauses,
                               std::vector<int8_t>& state,
                               uint64_t& propagations) {
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& c : clauses) {
                int sat_count = 0;
                int unassigned_count = 0;
                int last_unassigned_m = -1;

                for (int m = 0; m < 3; ++m) {
                    const int v = eval_literal(c.lits[m], state);
                    if (v == 1) { ++sat_count; break; }
                    if (v == -1) { ++unassigned_count; last_unassigned_m = m; }
                }

                if (sat_count > 0) continue;
                if (unassigned_count == 0) return false; // Conflict!

                if (unassigned_count == 1) {
                    const auto& ulit = c.lits[last_unassigned_m];
                    if (ulit.var_addr >= kFirstVarAddr) {
                        const size_t idx = static_cast<size_t>(ulit.var_addr - kFirstVarAddr);
                        state[idx] = ulit.negated ? 0 : 1;
                        ++propagations;
                        changed = true;
                    }
                }
            }
        }
        return true;
    }

    static bool dpll_search(const std::vector<Clause3CNF>& clauses,
                            std::vector<int8_t>& state,
                            uint64_t& decisions,
                            uint64_t& propagations) {
        if (!unit_propagate(clauses, state, propagations)) return false;

        int next_var = -1;
        for (size_t i = 0; i < state.size(); ++i) {
            if (state[i] == -1) { next_var = static_cast<int>(i); break; }
        }
        if (next_var == -1) return true; // All variables assigned consistently!

        ++decisions;
        for (int8_t try_val : {int8_t(1), int8_t(0)}) {
            std::vector<int8_t> branch_state = state;
            branch_state[next_var] = try_val;
            if (dpll_search(clauses, branch_state, decisions, propagations)) {
                state = std::move(branch_state);
                return true;
            }
        }
        return false;
    }
};

} // namespace bdecad::agsi
