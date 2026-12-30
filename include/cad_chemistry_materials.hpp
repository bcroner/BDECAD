#pragma once
#include "cad_physics_fea.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace bdecad::chemistry {

using bdecad::math::Vec3d;
using bdecad::math::dot;
using bdecad::math::length;
using bdecad::physics::IsotropicMaterial;

struct AtomNode {
    uint8_t     atomic_number;
    std::string symbol;
    double      mass_amu;
    double      lj_sigma_angstrom;   // van der Waals collision diameter
    double      lj_epsilon_kj_mol;   // potential well depth
    double      partial_charge_e;    // effective partial charge (elementary charge units)
    Vec3d       pos_angstrom;
};

struct CovalentBond {
    uint32_t i;
    uint32_t j;
    double   r0_angstrom;               // equilibrium bond length
    double   kb_kj_mol_ang2;            // harmonic stretching force constant
    double   dissociation_kj_mol = 0.0; // if > 0, uses Morse potential D_e*(1 - exp(-a*(r-r0)))^2
};

struct BondAngle {
    uint32_t i;                  // terminal atom 1
    uint32_t j;                  // central vertex atom
    uint32_t k;                  // terminal atom 2
    double   theta0_rad;         // equilibrium VSEPR bond angle (radians)
    double   ktheta_kj_mol_rad2; // harmonic bending constant
};

struct MaterialThermochemRecord {
    std::string       name;
    std::string       formula;
    double            density_kg_m3;
    double            melting_point_k;
    double            specific_heat_j_kgk;
    double            thermal_conductivity_w_mk;
    IsotropicMaterial structural_props;
};

enum class Group12Metal : uint8_t { Zn = 30, Cd = 48, Hg = 80 };
enum class Halogen      : uint8_t { F  = 9,  Cl = 17, Br = 35, I = 53 };

struct Group12HalideModel {
    std::string formula;
    Group12Metal metal;
    Halogen      halogen;
    double       covalent_radius_sum_angstrom;
    double       ionic_radius_sum_angstrom;
    double       radius_ratio_rho;          // r(M2+) / r(X-) geometric packing ratio
    double       covalency_index;           // 0.0 (pure ionic) -> 1.0 (covalent/relativistic)
    double       gas_bond_length_angstrom;
    double       gas_bond_angle_deg;        // 180.0 deg (D_inf_h linear monomer)
    double       bond_dissociation_kj_mol;
    uint8_t      predicted_solid_cn;        // 2 (molecular), 4 (tetrahedral/layer), 6 (rutile/CdCl2), 8 (fluorite)
    std::string  predicted_lattice_motif;
    std::vector<AtomNode>     gas_monomer_atoms;
    std::vector<CovalentBond> gas_monomer_bonds;
    std::vector<BondAngle>    gas_monomer_angles;
};

struct HalideAuditReport {
    bool        passed = true;
    std::string formula;
    std::vector<std::string> flags;
};

struct LadderSpecies {
    uint8_t mass; // 1..118 on the noble-gas age ladder
    uint32_t age = 0;
};

class AgeLadder {
public:
    static constexpr std::array<uint8_t, 8> BOUNDARIES = {0, 2, 10, 18, 36, 54, 86, 118};
    static constexpr uint8_t MIN_MASS = 1;
    static constexpr uint32_t AGE_SCALE = 32;

    [[nodiscard]] static constexpr uint8_t level(uint8_t mass) {
        if (mass < MIN_MASS || mass > BOUNDARIES.back()) {
            throw std::out_of_range("AgeLadder: mass must be in [1, 118]");
        }
        for (uint8_t i = 1; i < BOUNDARIES.size(); ++i) {
            if (mass <= BOUNDARIES[i]) return i;
        }
        return 7;
    }

    [[nodiscard]] static constexpr uint8_t width(uint8_t mass) {
        uint8_t i = level(mass);
        return static_cast<uint8_t>(BOUNDARIES[i] - BOUNDARIES[i - 1]);
    }

    [[nodiscard]] static constexpr uint8_t position(uint8_t mass) {
        uint8_t i = level(mass);
        return static_cast<uint8_t>(mass - BOUNDARIES[i - 1]);
    }

    [[nodiscard]] static constexpr double fraction(uint8_t mass) {
        return static_cast<double>(position(mass)) / static_cast<double>(width(mass));
    }

    [[nodiscard]] static constexpr bool can_fuse(LadderSpecies s) {
        return s.mass > MIN_MASS;
    }

    [[nodiscard]] static constexpr bool is_closed(uint8_t mass) {
        return position(mass) == width(mass);
    }

    [[nodiscard]] static constexpr bool is_subclosed(uint8_t mass) {
        uint8_t w = width(mass);
        return w >= 18 && position(mass) == static_cast<uint8_t>(w - 6);
    }

    // Validated Rule D10 (P009 & P010 passed): zero at closed noble-gas boundaries (2,10,18,36,54,86,118)
    // and inner sub-closures at width - 6 (30,48,80,112), restarting a 6-slot outer sub-level above width - 6.
    [[nodiscard]] static constexpr double effective_fill_d10(uint8_t mass) {
        uint8_t w = width(mass);
        uint8_t p = position(mass);
        if (p == w) return 0.0;
        if (w >= 18) {
            uint8_t sub_cap = static_cast<uint8_t>(w - 6);
            if (p == sub_cap) return 0.0;
            if (p > sub_cap) return static_cast<double>(p - sub_cap) / 6.0;
        }
        return fraction(mass);
    }

    [[nodiscard]] static constexpr double fuel_left_a2(LadderSpecies s) {
        if (s.age >= AGE_SCALE) return 0.0;
        return 1.0 - static_cast<double>(s.age) / static_cast<double>(AGE_SCALE);
    }

    [[nodiscard]] static constexpr double strength_d10_hydrogen(LadderSpecies partner) {
        return effective_fill_d10(partner.mass) / static_cast<double>(level(partner.mass));
    }

    [[nodiscard]] static constexpr double strength_d10(LadderSpecies a, LadderSpecies b) {
        double fa = effective_fill_d10(a.mass);
        double fb = effective_fill_d10(b.mass);
        if (fa == 0.0 || fb == 0.0) return 0.0;
        double comp = 1.0 - std::abs(fa + fb - 1.0);
        return comp * (fa / static_cast<double>(level(a.mass)) + fb / static_cast<double>(level(b.mass)));
    }

    [[nodiscard]] static constexpr double strength_d10_aged(LadderSpecies a, LadderSpecies b) {
        return strength_d10(a, b) * fuel_left_a2(a) * fuel_left_a2(b);
    }
};

class MolecularAndMaterialsEngine {
public:
    [[nodiscard]] static double compute_energy_and_gradients(
        const std::vector<AtomNode>& atoms,
        const std::vector<CovalentBond>& bonds,
        const std::vector<BondAngle>& angles,
        std::vector<Vec3d>* out_grads = nullptr) noexcept
    {
        constexpr double COULOMB_KJ_ANG_E2 = 1389.354576;
        const size_t n = atoms.size();
        if (out_grads) out_grads->assign(n, Vec3d{});

        double energy = 0.0;
        std::unordered_set<uint64_t> excluded_pairs;
        excluded_pairs.reserve(bonds.size() + angles.size());
        auto pair_key = [](uint32_t u, uint32_t v) -> uint64_t {
            if (u > v) std::swap(u, v);
            return (static_cast<uint64_t>(u) << 32) | static_cast<uint64_t>(v);
        };

        // 1. Bond stretching (Morse if dissociation_kj_mol > 0, else harmonic)
        for (const auto& b : bonds) {
            excluded_pairs.insert(pair_key(b.i, b.j));
            Vec3d d = atoms[b.j].pos_angstrom - atoms[b.i].pos_angstrom;
            double r = length(d);
            if (r < 1e-12) continue;
            Vec3d u_ij = d * (1.0 / r);
            double dr = r - b.r0_angstrom;
            double dE_dr = 0.0;

            if (b.dissociation_kj_mol > 1e-9) {
                double De = b.dissociation_kj_mol;
                double a = std::sqrt(b.kb_kj_mol_ang2 / (2.0 * De));
                double ex = std::exp(-a * dr);
                double one_minus_ex = 1.0 - ex;
                energy += De * one_minus_ex * one_minus_ex;
                dE_dr = 2.0 * De * a * one_minus_ex * ex;
            } else {
                energy += 0.5 * b.kb_kj_mol_ang2 * dr * dr;
                dE_dr = b.kb_kj_mol_ang2 * dr;
            }

            if (out_grads) {
                Vec3d g = u_ij * dE_dr;
                (*out_grads)[b.j] = (*out_grads)[b.j] + g;
                (*out_grads)[b.i] = (*out_grads)[b.i] - g;
            }
        }

        // 2. VSEPR bond angle bending (with 1-3 exclusion registration)
        for (const auto& a : angles) {
            excluded_pairs.insert(pair_key(a.i, a.k));
            Vec3d u = atoms[a.i].pos_angstrom - atoms[a.j].pos_angstrom;
            Vec3d v = atoms[a.k].pos_angstrom - atoms[a.j].pos_angstrom;
            double lu = length(u), lv = length(v);
            if (lu < 1e-10 || lv < 1e-10) continue;

            double cos_t = std::clamp(dot(u, v) / (lu * lv), -0.999999999, 0.999999999);
            double theta = std::acos(cos_t);
            double dtheta = theta - a.theta0_rad;
            energy += 0.5 * a.ktheta_kj_mol_rad2 * dtheta * dtheta;

            if (out_grads) {
                double sin_t = std::max(1e-9, std::sin(theta));
                double dE_dcos = -(a.ktheta_kj_mol_rad2 * dtheta) / sin_t;
                Vec3d grad_i = (v * (1.0 / (lu * lv)) - u * (cos_t / (lu * lu))) * dE_dcos;
                Vec3d grad_k = (u * (1.0 / (lu * lv)) - v * (cos_t / (lv * lv))) * dE_dcos;
                (*out_grads)[a.i] = (*out_grads)[a.i] + grad_i;
                (*out_grads)[a.k] = (*out_grads)[a.k] + grad_k;
                (*out_grads)[a.j] = (*out_grads)[a.j] - (grad_i + grad_k);
            }
        }

        // 3. Non-bonded Lennard-Jones 12-6 + Screened Coulomb (skipping 1-2 and 1-3 pairs)
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                if (excluded_pairs.contains(pair_key(static_cast<uint32_t>(i), static_cast<uint32_t>(j)))) {
                    continue;
                }
                Vec3d d = atoms[j].pos_angstrom - atoms[i].pos_angstrom;
                double r = std::max(0.6, length(d));
                Vec3d u_ij = d * (1.0 / r);

                double sigma = 0.5 * (atoms[i].lj_sigma_angstrom + atoms[j].lj_sigma_angstrom);
                double eps = std::sqrt(atoms[i].lj_epsilon_kj_mol * atoms[j].lj_epsilon_kj_mol);
                double inv_r = 1.0 / r;
                double sr = sigma * inv_r;
                double sr6 = sr * sr * sr * sr * sr * sr;
                double sr12 = sr6 * sr6;

                double e_lj = 4.0 * eps * (sr12 - sr6);
                double dE_dr_lj = 24.0 * eps * inv_r * (sr6 - 2.0 * sr12);

                double qq = atoms[i].partial_charge_e * atoms[j].partial_charge_e;
                double e_coul = COULOMB_KJ_ANG_E2 * qq * inv_r;
                double dE_dr_coul = -COULOMB_KJ_ANG_E2 * qq * inv_r * inv_r;

                energy += (e_lj + e_coul);
                if (out_grads) {
                    Vec3d g = u_ij * (dE_dr_lj + dE_dr_coul);
                    (*out_grads)[j] = (*out_grads)[j] + g;
                    (*out_grads)[i] = (*out_grads)[i] - g;
                }
            }
        }
        return energy;
    }

    [[nodiscard]] static double compute_potential_energy(
        const std::vector<AtomNode>& atoms,
        const std::vector<CovalentBond>& bonds,
        const std::vector<BondAngle>& angles) noexcept
    {
        return compute_energy_and_gradients(atoms, bonds, angles, nullptr);
    }

    static double relax_geometry(
        std::vector<AtomNode>& atoms,
        const std::vector<CovalentBond>& bonds,
        const std::vector<BondAngle>& angles,
        int max_steps = 250,
        double initial_step = 0.01)
    {
        std::vector<Vec3d> grads;
        double current_e = compute_energy_and_gradients(atoms, bonds, angles, &grads);
        std::vector<Vec3d> backup(atoms.size());

        for (int step = 0; step < max_steps; ++step) {
            double max_g = 0.0;
            double grad_norm_sq = 0.0;
            for (const auto& g : grads) {
                double lg = length(g);
                max_g = std::max(max_g, lg);
                grad_norm_sq += dot(g, g);
            }
            if (max_g < 1e-4) break;

            for (size_t i = 0; i < atoms.size(); ++i) backup[i] = atoms[i].pos_angstrom;

            double alpha = initial_step;
            bool accepted = false;
            for (int ls = 0; ls < 16; ++ls) {
                for (size_t i = 0; i < atoms.size(); ++i) {
                    atoms[i].pos_angstrom = backup[i] - grads[i] * alpha;
                }
                double next_e = compute_potential_energy(atoms, bonds, angles);
                if (next_e <= current_e - 1e-4 * alpha * grad_norm_sq) {
                    current_e = next_e;
                    accepted = true;
                    break;
                }
                alpha *= 0.5;
            }
            if (!accepted) {
                for (size_t i = 0; i < atoms.size(); ++i) atoms[i].pos_angstrom = backup[i];
                break;
            }
            current_e = compute_energy_and_gradients(atoms, bonds, angles, &grads);
        }
        return current_e;
    }

    [[nodiscard]] static Group12HalideModel synthesize_group12_halide(Group12Metal m, Halogen x) {
        constexpr double PI = 3.14159265358979323846;

        struct ElemParams {
            uint8_t z; const char* sym; double mass; double r_cov; double r_ion; double en; double sig; double eps;
        };

        auto get_metal = [](Group12Metal gm) -> ElemParams {
            switch (gm) {
                case Group12Metal::Zn: return {30, "Zn", 65.38,  1.22, 0.74, 1.65, 2.76, 0.52};
                case Group12Metal::Cd: return {48, "Cd", 112.41, 1.44, 0.95, 1.69, 2.85, 0.95};
                case Group12Metal::Hg: return {80, "Hg", 200.59, 1.32, 1.02, 2.00, 2.95, 1.45};
            }
            throw std::invalid_argument("Invalid Group 12 metal");
        };

        auto get_halogen = [](Halogen hx) -> ElemParams {
            switch (hx) {
                case Halogen::F:  return {9,  "F",  18.998, 0.57, 1.33, 3.98, 3.00, 0.30};
                case Halogen::Cl: return {17, "Cl", 35.45,  1.02, 1.81, 3.16, 3.45, 1.10};
                case Halogen::Br: return {35, "Br", 79.904, 1.20, 1.96, 2.96, 3.65, 1.65};
                case Halogen::I:  return {53, "I",  126.90, 1.39, 2.20, 2.66, 3.90, 2.25};
            }
            throw std::invalid_argument("Invalid halogen");
        };

        ElemParams mp = get_metal(m);
        ElemParams xp = get_halogen(x);

        double r_cov_sum = mp.r_cov + xp.r_cov;
        double r_ion_sum = mp.r_ion + xp.r_ion;
        double rho = mp.r_ion / xp.r_ion;

        double delta_en = std::max(0.0, xp.en - mp.en);
        double ionic_frac = std::clamp(0.16 * delta_en + 0.035 * delta_en * delta_en, 0.05, 0.95);
        if (m == Group12Metal::Hg) ionic_frac *= 0.72;
        double cov_index = 1.0 - ionic_frac;

        double r_gas = (cov_index * r_cov_sum + ionic_frac * r_ion_sum) * 0.945;

        double d_cov_homo = (m == Group12Metal::Zn) ? 140.0 : ((m == Group12Metal::Cd) ? 115.0 : 95.0);
        double d_hal_homo = (x == Halogen::F) ? 159.0 : ((x == Halogen::Cl) ? 243.0 : ((x == Halogen::Br) ? 193.0 : 151.0));
        double de_kj = std::sqrt(d_cov_homo * d_hal_homo) + 96.485 * delta_en * delta_en * (1.0 - 0.25 * cov_index);
        double kb = 1800.0 + 1400.0 * ionic_frac;

        uint8_t cn = 6;
        std::string motif;
        if (m == Group12Metal::Hg && x != Halogen::F) {
            cn = (x == Halogen::I) ? 4 : 2;
            motif = (x == Halogen::I)
                ? "Tetragonal HgI4 corner-sharing layer (alpha) / Orthorhombic linear molecular (beta)"
                : "Discrete linear D_inf_h molecular crystal (HgX2)";
        } else if (x == Halogen::F) {
            if (rho >= 0.732) {
                cn = 8;
                motif = "Cubic Fluorite (CaF2-type, CN=8)";
            } else {
                cn = 6;
                motif = "Tetragonal Rutile (TiO2-type, CN=6)";
            }
        } else {
            if (m == Group12Metal::Zn && x == Halogen::Cl) {
                cn = 4;
                motif = "Corner-sharing ZnCl4 tetrahedral 3D network (CN=4)";
            } else if (rho < 0.414) {
                cn = 4;
                motif = "Layered/chain MX4 tetrahedral network (CN=4)";
            } else {
                cn = 6;
                motif = (x == Halogen::I) ? "Hexagonal CdI2 layered lattice (ABAB, CN=6)"
                                          : "Rhombohedral CdCl2 layered lattice (ABCABC, CN=6)";
            }
        }

        double q_x = -0.85 * ionic_frac;
        double q_m = -2.0 * q_x;

        std::vector<AtomNode> atoms = {
            {mp.z, mp.sym, mp.mass, mp.sig, mp.eps, q_m, {0.0, 0.0, 0.0}},
            {xp.z, xp.sym, xp.mass, xp.sig, xp.eps, q_x, {r_gas * 1.06, 0.0, 0.0}},
            {xp.z, xp.sym, xp.mass, xp.sig, xp.eps, q_x, {-r_gas * 0.94, 0.35, 0.0}}
        };
        std::vector<CovalentBond> bonds = {
            {0, 1, r_gas, kb, de_kj},
            {0, 2, r_gas, kb, de_kj}
        };
        std::vector<BondAngle> angles = {
            {1, 0, 2, PI, 380.0}
        };

        return Group12HalideModel{
            .formula = std::string(mp.sym) + std::string(xp.sym) + "2",
            .metal = m,
            .halogen = x,
            .covalent_radius_sum_angstrom = r_cov_sum,
            .ionic_radius_sum_angstrom = r_ion_sum,
            .radius_ratio_rho = rho,
            .covalency_index = cov_index,
            .gas_bond_length_angstrom = r_gas,
            .gas_bond_angle_deg = 180.0,
            .bond_dissociation_kj_mol = de_kj,
            .predicted_solid_cn = cn,
            .predicted_lattice_motif = std::move(motif),
            .gas_monomer_atoms = std::move(atoms),
            .gas_monomer_bonds = std::move(bonds),
            .gas_monomer_angles = std::move(angles)
        };
    }

    [[nodiscard]] static HalideAuditReport audit_halide_claim(
        Group12Metal m,
        Halogen x,
        double claimed_bond_length_angstrom,
        double claimed_bond_angle_deg,
        double claimed_dissociation_kj_mol,
        uint8_t claimed_solid_cn)
    {
        auto model = synthesize_group12_halide(m, x);
        HalideAuditReport rep{true, model.formula, {}};

        double min_r = model.covalent_radius_sum_angstrom * 0.85;
        double max_r = model.ionic_radius_sum_angstrom * 1.12;
        if (claimed_bond_length_angstrom < min_r || claimed_bond_length_angstrom > max_r) {
            rep.passed = false;
            rep.flags.push_back("BOND_LENGTH_RADIUS_VIOLATION: Claimed M-X distance falls outside physical covalent-ionic envelope.");
        }

        if (std::abs(claimed_bond_angle_deg - 180.0) > 12.0) {
            rep.passed = false;
            rep.flags.push_back("VSEPR_SYMMETRY_VIOLATION: Closed-shell d10 MX2 monomer cannot sustain bent angle without external ligands.");
        }

        if (claimed_dissociation_kj_mol < 40.0 || claimed_dissociation_kj_mol > 750.0 ||
            std::abs(claimed_dissociation_kj_mol - model.bond_dissociation_kj_mol) > 140.0) {
            rep.passed = false;
            rep.flags.push_back("THERMOCHEM_ENERGETIC_ANOMALY: Claimed bond dissociation energy violates periodic electronegativity/homolytic bounds.");
        }

        if (claimed_solid_cn == 8 && model.radius_ratio_rho < 0.70) {
            rep.passed = false;
            rep.flags.push_back("PACKING_GEOMETRY_VIOLATION: Claimed CN=8 cubic coordination violates hard-sphere anion-anion contact limit (rho < 0.732).");
        }

        return rep;
    }

    [[nodiscard]] static MaterialThermochemRecord lookup_material(std::string_view key) {
        if (key == "Ti-6Al-4V") {
            return {"Titanium Grade 5", "Ti6Al4V", 4430.0, 1933.0, 526.3, 6.7,
                    {"Ti-6Al-4V", 113.8e9, 0.342, 880.0e6, 2.87e-6}};
        }
        if (key == "Al-7075-T6") {
            return {"Aluminum 7075-T6", "AlZn5.5MgCu", 2810.0, 750.0, 960.0, 130.0,
                    {"Al-7075-T6", 71.7e9, 0.33, 503.0e6, 4.82e-5}};
        }
        if (key == "SiC") {
            return {"Silicon Carbide", "SiC", 3210.0, 3003.0, 750.0, 120.0,
                    {"SiC", 410.0e9, 0.14, 3440.0e6, 4.98e-5}};
        }
        throw std::runtime_error("Unknown material in BDECAD thermochemical catalog: " + std::string(key));
    }
};

} // namespace bdecad::chemistry
