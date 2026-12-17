#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <unordered_set>
#include <vector>

namespace bdecad::agsi {

// BriansArch NAND constant bit addresses: 0 = FALSE, 1 = TRUE, >=2 = variable bit addresses
constexpr uint64_t kConstFalseAddr = 0;
constexpr uint64_t kConstTrueAddr  = 1;
constexpr uint64_t kFirstVarAddr   = 2;

struct Literal {
    uint64_t var_addr = kConstFalseAddr; // 0 = literal FALSE padding, >=2 = variable address
    bool     negated  = false;
};

struct Clause3CNF {
    Literal lits[3];
    uint8_t confirmed_arity = 0; // 1 = 1-confirmed (padded with 2 FALSE), 2 = 2-confirmed, 3 = 3-confirmed
};

// Builds hierarchical 3-CNF clauses from virtual-world experimental trials:
// 1. Excludes "don't care" bits that have no effect on goal states
// 2. Extracts 1-confirmed literals -> (L1 v FALSE v FALSE)
// 3. Excluding 1-confirmed vars, extracts 2-confirmed pairs -> (L1 v L2 v FALSE)
// 4. Excluding 1- & 2-confirmed vars, extracts 3-confirmed triplets -> (L1 v L2 v L3)
class Hierarchical3SatBuilder {
public:
    static std::vector<Clause3CNF> build_clauses(const std::vector<std::vector<uint8_t>>& goal_states,
                                                 const std::vector<std::vector<uint8_t>>& fail_states) {
        std::vector<Clause3CNF> clauses;
        if (goal_states.empty()) return clauses;

        const size_t num_bits = goal_states[0].size();
        std::unordered_set<uint64_t> locked_vars;

        // Pass 1: 1-Confirmed Variables (always TRUE or always FALSE in every goal state, and violated in fails)
        for (size_t i = 0; i < num_bits; ++i) {
            const uint8_t first = goal_states[0][i];
            bool all_same_in_goal = true;
            for (const auto& gs : goal_states) {
                if (gs[i] != first) { all_same_in_goal = false; break; }
            }
            if (!all_same_in_goal) continue;

            // Check that this bit isn't a "don't care" (must differ in at least one fail state if fail states exist)
            bool relevant = fail_states.empty();
            for (const auto& fs : fail_states) {
                if (fs[i] != first) { relevant = true; break; }
            }
            if (!relevant) continue;

            const uint64_t var_addr = kFirstVarAddr + i;
            locked_vars.insert(var_addr);
            clauses.push_back(Clause3CNF{
                {{var_addr, first == 0}, {kConstFalseAddr, false}, {kConstFalseAddr, false}},
                1
            });
        }

        // Pass 2: 2-Confirmed Clauses (excluding variables already in 1-confirmed clauses)
        for (size_t i = 0; i < num_bits; ++i) {
            const uint64_t va = kFirstVarAddr + i;
            if (locked_vars.count(va)) continue;

            for (size_t j = i + 1; j < num_bits; ++j) {
                const uint64_t vb = kFirstVarAddr + j;
                if (locked_vars.count(vb)) continue;

                const uint8_t ga = goal_states[0][i];
                const uint8_t gb = goal_states[0][j];
                bool pair_invariant = true;
                for (const auto& gs : goal_states) {
                    if (gs[i] != ga || gs[j] != gb) { pair_invariant = false; break; }
                }
                if (!pair_invariant) continue;

                bool violated_in_fail = fail_states.empty();
                for (const auto& fs : fail_states) {
                    if (fs[i] != ga || fs[j] != gb) { violated_in_fail = true; break; }
                }
                if (!violated_in_fail) continue;

                locked_vars.insert(va);
                locked_vars.insert(vb);
                clauses.push_back(Clause3CNF{
                    {{va, ga == 0}, {vb, gb == 0}, {kConstFalseAddr, false}},
                    2
                });
                break;
            }
        }

        // Pass 3: 3-Confirmed Clauses (excluding variables in 1- and 2-confirmed sets)
        for (size_t i = 0; i < num_bits; ++i) {
            const uint64_t va = kFirstVarAddr + i;
            if (locked_vars.count(va)) continue;
            for (size_t j = i + 1; j < num_bits; ++j) {
                const uint64_t vb = kFirstVarAddr + j;
                if (locked_vars.count(vb)) continue;
                for (size_t k = j + 1; k < num_bits; ++k) {
                    const uint64_t vc = kFirstVarAddr + k;
                    if (locked_vars.count(vc)) continue;

                    const uint8_t ga = goal_states[0][i], gb = goal_states[0][j], gc = goal_states[0][k];
                    bool trip_invariant = true;
                    for (const auto& gs : goal_states) {
                        if (gs[i] != ga || gs[j] != gb || gs[k] != gc) { trip_invariant = false; break; }
                    }
                    if (!trip_invariant) continue;

                    locked_vars.insert(va);
                    locked_vars.insert(vb);
                    locked_vars.insert(vc);
                    clauses.push_back(Clause3CNF{
                        {{va, ga == 0}, {vb, gb == 0}, {vc, gc == 0}},
                        3
                    });
                    goto next_i;
                }
            }
            next_i:;
        }

        return clauses;
    }

    // Evaluate a candidate assignment against all 3-CNF clauses
    static bool satisfies(const std::vector<Clause3CNF>& clauses, const std::vector<uint8_t>& assignment) {
        for (const auto& c : clauses) {
            bool clause_ok = false;
            for (int m = 0; m < 3; ++m) {
                const auto& lit = c.lits[m];
                if (lit.var_addr == kConstFalseAddr) {
                    if (lit.negated) { clause_ok = true; break; }
                } else if (lit.var_addr == kConstTrueAddr) {
                    if (!lit.negated) { clause_ok = true; break; }
                } else {
                    const size_t idx = static_cast<size_t>(lit.var_addr - kFirstVarAddr);
                    const bool val = (idx < assignment.size()) && (assignment[idx] != 0);
                    if (lit.negated ? !val : val) { clause_ok = true; break; }
                }
            }
            if (!clause_ok) return false;
        }
        return true;
    }
};

} // namespace bdecad::agsi
