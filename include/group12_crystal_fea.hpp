#pragma once

#include "cad_physics_fea.hpp"
#include "group12_crystal_manifold.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace bdecad::physics {

using bdecad::chemistry::CrystalManifoldExport;
using bdecad::chemistry::Group12CrystalManifoldBuilder;
using bdecad::chemistry::Group12HalideModel;
using bdecad::chemistry::Group12Metal;
using bdecad::chemistry::Halogen;
using bdecad::chemistry::MolecularAndMaterialsEngine;
using bdecad::math::Vec3d;

struct CrystalFeaReport {
    std::string formula;
    std::string motif;
    uint8_t     coordination_number = 0;
    size_t      tetra_element_count = 0;
    double      effective_youngs_modulus_gpa = 0.0;
    double      thermal_diffusivity_m2s = 0.0;
    double      max_von_mises_mpa = 0.0;
    double      mean_von_mises_mpa = 0.0;
    double      max_final_temp_k = 0.0;
    double      min_final_temp_k = 0.0;
};

// Bridges Track 3 Group 12 Halide Crystal Manifolds into Track 2 3D Tetrahedral FEA & DEC Heat Diffusion
class Group12CrystalFeaEngine {
public:
    // Derives effective macroscopic IsotropicMaterial properties from first-principles MX2 bonding & CN
    [[nodiscard]] static IsotropicMaterial derive_crystal_material(const Group12HalideModel& model) {
        // Stiffness scales with bond dissociation energy De, coordination density CN, and ionic/covalent network connectivity
        // Molecular CN=2 crystals (HgCl2, HgBr2) are van-der-Waals bound (~8-14 GPa), whereas CN=4/6/8 networks reach 25-85 GPa.
        double connectivity_factor = (model.predicted_solid_cn == 2) ? 0.22
                                   : (model.predicted_solid_cn == 4) ? 0.65
                                   : (model.predicted_solid_cn == 6) ? 0.85 : 1.15;
        double e_gpa = std::clamp((model.bond_dissociation_kj_mol / 18.0) * connectivity_factor, 6.0, 110.0);
        double nu = (model.predicted_solid_cn == 2) ? 0.36 : 0.28;
        double yield_mpa = e_gpa * 12.5;
        double alpha = (model.predicted_solid_cn == 2) ? 4.2e-7 : (1.1e-6 * connectivity_factor);

        return IsotropicMaterial{
            .name = model.formula + "_crystal",
            .youngs_modulus_pa = e_gpa * 1e9,
            .poissons_ratio = nu,
            .yield_strength_pa = yield_mpa * 1e6,
            .thermal_diffusivity_m2s = alpha
        };
    }

    // Runs coupled 3D tetrahedral Hooke/Von Mises stress + DEC cotangent transient heat diffusion on a supercell
    [[nodiscard]] static CrystalFeaReport simulate_crystal_thermo_stress(
        Group12Metal m,
        Halogen x,
        uint32_t nx = 2,
        uint32_t ny = 2,
        uint32_t nz = 1,
        double axial_strain_ez = 0.002,
        double hot_boundary_k = 550.0,
        double ambient_k = 300.0)
    {
        auto chem = MolecularAndMaterialsEngine::synthesize_group12_halide(m, x);
        auto crystal = Group12CrystalManifoldBuilder::build_supercell(m, x, nx, ny, nz);
        auto mat = derive_crystal_material(chem);

        const auto& verts = crystal.manifold.vertices;
        const auto& faces = crystal.manifold.faces;
        const size_t nv = verts.size();

        // Determine bounding box for uniaxial mechanical loading & thermal Dirichlet boundary conditions
        Vec3d min_b{1e18, 1e18, 1e18}, max_b{-1e18, -1e18, -1e18};
        for (const auto& v : verts) {
            min_b.x = std::min(min_b.x, v.x); min_b.y = std::min(min_b.y, v.y); min_b.z = std::min(min_b.z, v.z);
            max_b.x = std::max(max_b.x, v.x); max_b.y = std::max(max_b.y, v.y); max_b.z = std::max(max_b.z, v.z);
        }
        const double span_x = std::max(1e-6, max_b.x - min_b.x);
        const double span_z = std::max(1e-6, max_b.z - min_b.z);

        // 1. DEC Cotangent Laplace-Beltrami Transient Heat Diffusion across the crystal manifold
        std::vector<double> temps(nv, ambient_k);
        std::vector<bool> fixed(nv, false);
        for (size_t i = 0; i < nv; ++i) {
            if (verts[i].x <= min_b.x + 0.15 * span_x) {
                temps[i] = hot_boundary_k;
                fixed[i] = true;
            }
        }
        // Normalize timestep relative to dual area scale (Angstrom^2 -> dimensionless stability dt)
        double min_area = 1e18;
        for (double a : crystal.manifold.dual_areas) {
            if (a > 1e-12) min_area = std::min(min_area, a);
        }
        const double safe_dt = std::min(0.05, 0.15 * min_area / std::max(1e-12, mat.thermal_diffusivity_m2s));
        CadPhysicsFeaSolver::step_heat_diffusion(
            crystal.manifold, temps, fixed, mat.thermal_diffusivity_m2s, safe_dt, 40);

        // 2. Decompose each closed coordination polyhedron into interior 3D tetrahedra (triangle face + polyhedron centroid)
        const uint32_t faces_per_poly = (crystal.coordination_number == 2) ? 12u
                                      : (crystal.coordination_number == 4) ? 4u
                                      : (crystal.coordination_number == 6) ? 8u : 12u;

        double max_vm = 0.0;
        double sum_vm = 0.0;
        size_t tet_count = 0;

        for (uint32_t p = 0; p < crystal.polyhedra_count; ++p) {
            const uint32_t f_start = p * faces_per_poly;
            const uint32_t f_end   = std::min<uint32_t>(static_cast<uint32_t>(faces.size()), f_start + faces_per_poly);
            if (f_start >= f_end) break;

            // Compute polyhedron centroid (metal center M2+)
            Vec3d center{};
            size_t count = 0;
            for (uint32_t fi = f_start; fi < f_end; ++fi) {
                for (int k = 0; k < 3; ++k) {
                    center = center + verts[faces[fi][k]];
                    ++count;
                }
            }
            center = center * (1.0 / static_cast<double>(count));

            auto eval_disp = [&](Vec3d pt, double node_temp) -> Vec3d {
                // Combined mechanical Poisson strain + thermal expansion gradient (alpha_th = 1.8e-5 / K)
                const double dT = node_temp - ambient_k;
                const double th_strain = 1.8e-5 * dT;
                const double z_norm = (pt.z - min_b.z) / span_z;
                return Vec3d{
                    (-mat.poissons_ratio * axial_strain_ez + th_strain) * (pt.x - min_b.x),
                    (-mat.poissons_ratio * axial_strain_ez + th_strain) * (pt.y - min_b.y),
                    (axial_strain_ez * z_norm + th_strain) * (pt.z - min_b.z)
                };
            };

            for (uint32_t fi = f_start; fi < f_end; ++fi) {
                const auto& f = faces[fi];
                std::array<Vec3d, 4> rest = {{verts[f[0]], verts[f[1]], verts[f[2]], center}};
                double avg_t = (temps[f[0]] + temps[f[1]] + temps[f[2]]) / 3.0;
                std::array<Vec3d, 4> disp = {{
                    eval_disp(verts[f[0]], temps[f[0]]),
                    eval_disp(verts[f[1]], temps[f[1]]),
                    eval_disp(verts[f[2]], temps[f[2]]),
                    eval_disp(center, avg_t)
                }};

                auto stress = CadPhysicsFeaSolver::evaluate_tetra_stress(rest, disp, mat);
                double vm_mpa = stress.von_mises() / 1e6;
                max_vm = std::max(max_vm, vm_mpa);
                sum_vm += vm_mpa;
                ++tet_count;
            }
        }

        double min_t = 1e18, max_t = -1e18;
        for (double t : temps) {
            min_t = std::min(min_t, t);
            max_t = std::max(max_t, t);
        }

        return CrystalFeaReport{
            .formula = crystal.formula,
            .motif = crystal.motif,
            .coordination_number = crystal.coordination_number,
            .tetra_element_count = tet_count,
            .effective_youngs_modulus_gpa = mat.youngs_modulus_pa / 1e9,
            .thermal_diffusivity_m2s = mat.thermal_diffusivity_m2s,
            .max_von_mises_mpa = max_vm,
            .mean_von_mises_mpa = (tet_count > 0) ? (sum_vm / static_cast<double>(tet_count)) : 0.0,
            .max_final_temp_k = max_t,
            .min_final_temp_k = min_t
        };
    }
};

} // namespace bdecad::physics
