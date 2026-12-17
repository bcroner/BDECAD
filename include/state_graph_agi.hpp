#pragma once

#include "asi_3sat_discovery.hpp"
#include <cstdint>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace bdecad::agsi {

// Uniform 320-bit BriansArch NAND instruction packet
// Operands: 0 = FALSE constant, 1 = TRUE constant, [2 .. 0xFFFFFFFFFFFFFFFE] = variable bit addrs
struct BriansArchNandPacket {
    uint64_t pid = 1;
    uint64_t l_addr = kConstFalseAddr;
    uint64_t r_addr = kConstFalseAddr;
    uint64_t wb_addr = kFirstVarAddr;
    uint64_t cond_branch_ip = 0; // Upward/downward structured jump target (hidden from programmer)
};

struct CatalogUtility {
    std::string name;
    std::string domain; // e.g., "materials_science", "ballistics", "cad_geometry", "culinary_chem"
    std::unordered_map<std::string, double> hook_effects;
    std::vector<BriansArchNandPacket> compiled_nand_routine;
};

struct StateTransition {
    uint32_t to_state = 0;
    std::string utility_name;
    bool is_disincentive = false; // True = failure/hazard state to strictly avoid
};

// Action-Traversable State Graph + EncyclopedicCatalog + Structured-to-NAND Compiler
class StateGraphAGI {
public:
    void register_utility(CatalogUtility util) {
        catalog_[util.name] = std::move(util);
    }

    void add_transition(uint32_t from_state, uint32_t to_state,
                        std::string utility_name, bool is_disincentive = false) {
        adj_[from_state].push_back(StateTransition{to_state, std::move(utility_name), is_disincentive});
        if (is_disincentive) disincentive_states_.insert(to_state);
    }

    void mark_goal_state(uint32_t state_id) {
        goal_states_.insert(state_id);
    }

    // BFS shortest-path search from start_state to any Goal-Achieved state avoiding Disincentive states
    std::vector<std::string> plan_action_path(uint32_t start_state) const {
        if (goal_states_.count(start_state)) return {};

        std::queue<uint32_t> q;
        std::unordered_map<uint32_t, uint32_t> parent_state;
        std::unordered_map<uint32_t, std::string> parent_util;
        std::unordered_set<uint32_t> visited;

        q.push(start_state);
        visited.insert(start_state);

        while (!q.empty()) {
            const uint32_t cur = q.front();
            q.pop();

            auto it = adj_.find(cur);
            if (it == adj_.end()) continue;

            for (const auto& edge : it->second) {
                if (edge.is_disincentive || disincentive_states_.count(edge.to_state)) continue;
                if (visited.count(edge.to_state)) continue;

                visited.insert(edge.to_state);
                parent_state[edge.to_state] = cur;
                parent_util[edge.to_state]  = edge.utility_name;

                if (goal_states_.count(edge.to_state)) {
                    std::vector<std::string> plan;
                    uint32_t trace = edge.to_state;
                    while (trace != start_state) {
                        plan.push_back(parent_util[trace]);
                        trace = parent_state[trace];
                    }
                    std::reverse(plan.begin(), plan.end());
                    return plan;
                }
                q.push(edge.to_state);
            }
        }
        return {}; // Empty => AGI cannot solve with known utilities alone -> invoke ASI 3SAT solver
    }

    // Compile structured Sequence / Selection / Iteration program into BriansArch NAND packets
    static std::vector<BriansArchNandPacket> compile_structured_loop(uint64_t pid,
                                                                     uint64_t cond_var_addr,
                                                                     uint64_t body_var_addr,
                                                                     uint64_t& next_free_addr) {
        // Programmer writes structured: while (cond_var) { body_var = !body_var; }
        // Compiler lowers to flat BriansArch NAND packets with upward cond_branch_ip:
        const uint64_t tmp_inv = next_free_addr++;
        const uint64_t loop_ip = 1; // 1-based IP of loop header

        std::vector<BriansArchNandPacket> code = {
            // IP 1: body_var = NAND(body_var, body_var) [NOT body_var]
            {pid, body_var_addr, body_var_addr, body_var_addr, 0},
            // IP 2: tmp_inv = NAND(cond_var, cond_var) [NOT cond_var]
            {pid, cond_var_addr, cond_var_addr, tmp_inv, 0},
            // IP 3: cond_var = NAND(tmp_inv, tmp_inv) [restore cond_var]; if 1, branch upward to IP 1!
            {pid, tmp_inv, tmp_inv, cond_var_addr, loop_ip}
        };
        return code;
    }

    const CatalogUtility* lookup_utility(const std::string& name) const {
        auto it = catalog_.find(name);
        return (it != catalog_.end()) ? &it->second : nullptr;
    }

    size_t catalog_size() const { return catalog_.size(); }

private:
    std::unordered_map<std::string, CatalogUtility> catalog_;
    std::unordered_map<uint32_t, std::vector<StateTransition>> adj_;
    std::unordered_set<uint32_t> goal_states_;
    std::unordered_set<uint32_t> disincentive_states_;
};

} // namespace bdecad::agsi
