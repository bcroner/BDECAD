#pragma once
#include "cad_physics_fea.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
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
    Vec3d       pos_angstrom;
};

struct CovalentBond {
    uint32_t i;
    uint32_t j;
    double   r0_angstrom;        // equilibrium bond length
    double   kb_kj_mol_ang2;     // harmonic stretching force constant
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

// Molecular Force-Field Optimizer (Harmonic Bonds/Angles + Lennard-Jones 12-6) & Materials Database
class MolecularAndMaterialsEngine {
public:
    // Computes total potential energy (kJ/mol) of a molecular assembly
    [[nodiscard]] static double compute_potential_energy(
        const std::vector<AtomNode>& atoms,
        const std::vector<CovalentBond>& bonds,
        const std::vector<BondAngle>& angles) noexcept
    {
        double energy = 0.0;

        // 1. Harmonic covalent bond stretching
        for (const auto& b : bonds) {
            double r = length(atoms[b.j].pos_angstrom - atoms[b.i].pos_angstrom);
            double dr = r - b.r0_angstrom;
            energy += 0.5 * b.kb_kj_mol_ang2 * dr * dr;
        }

        // 2. Harmonic VSEPR bond angle bending
        for (const auto& a : angles) {
            Vec3d u = atoms[a.i].pos_angstrom - atoms[a.j].pos_angstrom;
            Vec3d v = atoms[a.k].pos_angstrom - atoms[a.j].pos_angstrom;
            double lu = length(u), lv = length(v);
            if (lu < 1e-9 || lv < 1e-9) continue;
            double cos_t = std::clamp(dot(u, v) / (lu * lv), -1.0, 1.0);
            double dtheta = std::acos(cos_t) - a.theta0_rad;
            energy += 0.5 * a.ktheta_kj_mol_rad2 * dtheta * dtheta;
        }

        // 3. Non-bonded Lennard-Jones 12-6 repulsion/dispersion (skipping 1-2 bonded pairs)
        for (size_t i = 0; i < atoms.size(); ++i) {
            for (size_t j = i + 1; j < atoms.size(); ++j) {
                bool is_bonded = false;
                for (const auto& b : bonds) {
                    if ((b.i == i && b.j == j) || (b.i == j && b.j == i)) {
                        is_bonded = true;
                        break;
                    }
                }
                if (is_bonded) continue;

                double r = std::max(0.5, length(atoms[j].pos_angstrom - atoms[i].pos_angstrom));
                double sigma = 0.5 * (atoms[i].lj_sigma_angstrom + atoms[j].lj_sigma_angstrom);
                double eps = std::sqrt(atoms[i].lj_epsilon_kj_mol * atoms[j].lj_epsilon_kj_mol);
                double sr6 = std::pow(sigma / r, 6.0);
                energy += 4.0 * eps * (sr6 * sr6 - sr6);
            }
        }
        return energy;
    }

    // Numerical gradient-descent relaxation to equilibrium VSEPR bond lengths and angles
    static double relax_geometry(
        std::vector<AtomNode>& atoms,
        const std::vector<CovalentBond>& bonds,
        const std::vector<BondAngle>& angles,
        int max_steps = 250,
        double step_size = 0.0005)
    {
        const double h = 1e-5;
        for (int step = 0; step < max_steps; ++step) {
            std::vector<Vec3d> grads(atoms.size(), Vec3d{});
            for (size_t i = 0; i < atoms.size(); ++i) {
                Vec3d orig = atoms[i].pos_angstrom;

                atoms[i].pos_angstrom = {orig.x + h, orig.y, orig.z};
                double ep_x = compute_potential_energy(atoms, bonds, angles);
                atoms[i].pos_angstrom = {orig.x - h, orig.y, orig.z};
                double em_x = compute_potential_energy(atoms, bonds, angles);

                atoms[i].pos_angstrom = {orig.x, orig.y + h, orig.z};
                double ep_y = compute_potential_energy(atoms, bonds, angles);
                atoms[i].pos_angstrom = {orig.x, orig.y - h, orig.z};
                double em_y = compute_potential_energy(atoms, bonds, angles);

                atoms[i].pos_angstrom = {orig.x, orig.y, orig.z + h};
                double ep_z = compute_potential_energy(atoms, bonds, angles);
                atoms[i].pos_angstrom = {orig.x, orig.y, orig.z - h};
                double em_z = compute_potential_energy(atoms, bonds, angles);

                atoms[i].pos_angstrom = orig;
                grads[i] = {(ep_x - em_x) / (2.0 * h), (ep_y - em_y) / (2.0 * h), (ep_z - em_z) / (2.0 * h)};
            }

            double max_g = 0.0;
            for (size_t i = 0; i < atoms.size(); ++i) {
                max_g = std::max(max_g, length(grads[i]));
                atoms[i].pos_angstrom = atoms[i].pos_angstrom - grads[i] * step_size;
            }
            if (max_g < 1e-3) break;
        }
        return compute_potential_energy(atoms, bonds, angles);
    }

    // Built-in engineering & thermochemical materials catalog feeding Track 2 FEA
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
