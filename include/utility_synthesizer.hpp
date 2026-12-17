#pragma once

#include "state_graph_agi.hpp"
#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace bdecad::agsi {

struct UnitProcessStep {
    std::string process_name;
    std::string domain; // "chemical_eng", "materials_mfg", "culinary_arts", "cad_assembly"
    std::vector<std::string> required_inputs; // Precursor materials/states needed
    std::string produced_output;              // Resulting material/property/utility
    std::unordered_map<std::string, double> property_deltas;
    std::vector<BriansArchNandPacket> nand_ops;
};

struct SynthesisPlan {
    bool success = false;
    std::vector<UnitProcessStep> ordered_steps;
    std::unordered_map<std::string, double> cumulative_hooks;
    std::vector<BriansArchNandPacket> full_nand_program;
};

// Recursive Sub-Utility Builder: backward-chains unit processes to invent multi-step recipes/materials
class RecursiveUtilitySynthesizer {
public:
    void register_unit_process(UnitProcessStep step) {
        producers_[step.produced_output].push_back(std::move(step));
    }

    void mark_available_base_resource(const std::string& resource) {
        base_resources_.insert(resource);
    }

    SynthesisPlan synthesize_goal(const std::string& target_output,
                                  const std::unordered_map<std::string, double>& initial_hooks = {},
                                  size_t max_depth = 12) const {
        SynthesisPlan plan{};
        plan.cumulative_hooks = initial_hooks;
        std::unordered_set<std::string> visiting;

        if (!build_recursive(target_output, visiting, plan.ordered_steps, 0, max_depth)) {
            plan.success = false;
            return plan;
        }

        plan.success = true;
        for (const auto& step : plan.ordered_steps) {
            for (const auto& [k, delta] : step.property_deltas) {
                plan.cumulative_hooks[k] += delta;
            }
            plan.full_nand_program.insert(
                plan.full_nand_program.end(), step.nand_ops.begin(), step.nand_ops.end());
        }
        return plan;
    }

private:
    std::unordered_map<std::string, std::vector<UnitProcessStep>> producers_;
    std::unordered_set<std::string> base_resources_;

    bool build_recursive(const std::string& goal,
                         std::unordered_set<std::string>& visiting,
                         std::vector<UnitProcessStep>& out_steps,
                         size_t depth,
                         size_t max_depth) const {
        if (base_resources_.count(goal)) return true;
        if (depth >= max_depth || visiting.count(goal)) return false;

        auto it = producers_.find(goal);
        if (it == producers_.end()) return false;

        visiting.insert(goal);
        for (const auto& candidate_step : it->second) {
            std::vector<UnitProcessStep> sub_steps;
            bool all_inputs_ok = true;

            for (const auto& req : candidate_step.required_inputs) {
                if (!build_recursive(req, visiting, sub_steps, depth + 1, max_depth)) {
                    all_inputs_ok = false;
                    break;
                }
            }

            if (all_inputs_ok) {
                out_steps.insert(out_steps.end(), sub_steps.begin(), sub_steps.end());
                out_steps.push_back(candidate_step);
                visiting.erase(goal);
                return true;
            }
        }
        visiting.erase(goal);
        return false;
    }
};

} // namespace bdecad::agsi
