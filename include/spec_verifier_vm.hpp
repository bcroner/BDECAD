#pragma once

#include <cmath>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace bdecad::agsi {

enum class RelOp : uint8_t { Ge, Le, Gt, Lt, Eq };

struct SpecConstraint {
    std::string hook_name; // CAD / physics hook variable (e.g., "rpm", "yield_mpa", "mass_kg")
    RelOp op = RelOp::Ge;
    double target_val = 0.0;
};

struct VerificationReport {
    bool all_passed = false;
    size_t passed_count = 0;
    size_t total_count = 0;
    std::vector<std::string> failed_hooks;
};

// Formal LaTeX Specification Parser & Verification Virtual Machine
class SpecVerifierVM {
public:
    // Parses LaTeX constraint lines such as:
    //   \hook{rpm} \ge 600
    //   \hook{yield_mpa} \ge 1450
    //   \hook{mass_kg} \le 3.8
    void load_latex_spec(const std::string& latex_doc) {
        constraints_.clear();
        std::istringstream stream(latex_doc);
        std::string line;

        while (std::getline(stream, line)) {
            const size_t h_pos = line.find("\\hook{");
            if (h_pos == std::string::npos) continue;
            const size_t h_end = line.find('}', h_pos + 6);
            if (h_end == std::string::npos) continue;

            SpecConstraint sc;
            sc.hook_name = line.substr(h_pos + 6, h_end - (h_pos + 6));
            const std::string rest = line.substr(h_end + 1);

            size_t op_end = std::string::npos;
            if (auto p = rest.find("\\ge"); p != std::string::npos) {
                sc.op = RelOp::Ge; op_end = p + 3;
            } else if (auto p = rest.find("\\le"); p != std::string::npos) {
                sc.op = RelOp::Le; op_end = p + 3;
            } else if (auto p = rest.find(">="); p != std::string::npos) {
                sc.op = RelOp::Ge; op_end = p + 2;
            } else if (auto p = rest.find("<="); p != std::string::npos) {
                sc.op = RelOp::Le; op_end = p + 2;
            } else if (auto p = rest.find('>'); p != std::string::npos) {
                sc.op = RelOp::Gt; op_end = p + 1;
            } else if (auto p = rest.find('<'); p != std::string::npos) {
                sc.op = RelOp::Lt; op_end = p + 1;
            } else if (auto p = rest.find('='); p != std::string::npos) {
                sc.op = RelOp::Eq; op_end = p + 1;
            }

            if (op_end != std::string::npos) {
                std::istringstream val_ss(rest.substr(op_end));
                if (val_ss >> sc.target_val) {
                    constraints_.push_back(std::move(sc));
                }
            }
        }
    }

    VerificationReport verify_cad_hooks(const std::unordered_map<std::string, double>& measured_hooks) const {
        VerificationReport rep{};
        rep.total_count = constraints_.size();

        for (const auto& c : constraints_) {
            auto it = measured_hooks.find(c.hook_name);
            if (it == measured_hooks.end()) {
                rep.failed_hooks.push_back(c.hook_name + " (missing_hook)");
                continue;
            }
            const double v = it->second;
            bool ok = false;
            switch (c.op) {
                case RelOp::Ge: ok = (v >= c.target_val); break;
                case RelOp::Le: ok = (v <= c.target_val); break;
                case RelOp::Gt: ok = (v >  c.target_val); break;
                case RelOp::Lt: ok = (v <  c.target_val); break;
                case RelOp::Eq: ok = (std::abs(v - c.target_val) < 1e-6); break;
            }
            if (ok) rep.passed_count++;
            else    rep.failed_hooks.push_back(c.hook_name);
        }

        rep.all_passed = (rep.passed_count == rep.total_count);
        return rep;
    }

    size_t constraint_count() const { return constraints_.size(); }

private:
    std::vector<SpecConstraint> constraints_;
};

} // namespace bdecad::agsi
