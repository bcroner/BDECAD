#pragma once
#include "cad_ddg_math.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace bdecad::physics {

using bdecad::math::Vec3d;
using bdecad::math::CadManifold;

struct IsotropicMaterial {
    std::string name;
    double      youngs_modulus_pa; // E (Pascals)
    double      poissons_ratio;    // nu (dimensionless, 0 < nu < 0.5)
    double      yield_strength_pa; // sigma_y (Pascals)
    double      thermal_diffusivity_m2s; // alpha (m^2/s)
};

struct TetraElement {
    std::array<uint32_t, 4> nodes;
};

struct StressTensor3D {
    double sxx = 0.0, syy = 0.0, szz = 0.0;
    double sxy = 0.0, syz = 0.0, szx = 0.0;

    [[nodiscard]] double von_mises() const noexcept {
        double d1 = sxx - syy;
        double d2 = syy - szz;
        double d3 = szz - sxx;
        double shear = sxy * sxy + syz * syz + szx * szx;
        return std::sqrt(0.5 * (d1 * d1 + d2 * d2 + d3 * d3) + 3.0 * shear);
    }
};

// 3D Constant-Strain Tetrahedral FEA & DEC Cotangent Thermal Diffusion Solver
class CadPhysicsFeaSolver {
public:
    // Computes 3D Cauchy & Von Mises stress on a single linear tetrahedral element from nodal displacements
    [[nodiscard]] static StressTensor3D evaluate_tetra_stress(
        const std::array<Vec3d, 4>& rest_pos,
        const std::array<Vec3d, 4>& disp,
        const IsotropicMaterial& mat)
    {
        // Build Jacobian J = [p1-p0, p2-p0, p3-p0]
        Vec3d e1 = rest_pos[1] - rest_pos[0];
        Vec3d e2 = rest_pos[2] - rest_pos[0];
        Vec3d e3 = rest_pos[3] - rest_pos[0];

        double detJ = e1.x * (e2.y * e3.z - e2.z * e3.y)
                    - e2.x * (e1.y * e3.z - e1.z * e3.y)
                    + e3.x * (e1.y * e2.z - e1.z * e2.y);

        if (std::abs(detJ) < 1e-18) {
            throw std::runtime_error("Degenerate zero-volume tetrahedral element");
        }
        double invDet = 1.0 / detJ;

        // Rows of J^{-T} give shape-function gradients grad(N1), grad(N2), grad(N3)
        std::array<Vec3d, 4> gradN{};
        gradN[1] = {
            (e2.y * e3.z - e2.z * e3.y) * invDet,
            (e2.z * e3.x - e2.x * e3.z) * invDet,
            (e2.x * e3.y - e2.y * e3.x) * invDet
        };
        gradN[2] = {
            (e3.y * e1.z - e3.z * e1.y) * invDet,
            (e3.z * e1.x - e3.x * e1.z) * invDet,
            (e3.x * e1.y - e3.y * e1.x) * invDet
        };
        gradN[3] = {
            (e1.y * e2.z - e1.z * e2.y) * invDet,
            (e1.z * e2.x - e1.x * e2.z) * invDet,
            (e1.x * e2.y - e1.y * e2.x) * invDet
        };
        gradN[0] = {
            -(gradN[1].x + gradN[2].x + gradN[3].x),
            -(gradN[1].y + gradN[2].y + gradN[3].y),
            -(gradN[1].z + gradN[2].z + gradN[3].z)
        };

        // Small-strain tensor eps = 0.5 * (grad(u) + grad(u)^T)
        double exx = 0.0, eyy = 0.0, ezz = 0.0;
        double gxy = 0.0, gyz = 0.0, gzx = 0.0; // engineering shear strains 2*eps_ij
        for (int a = 0; a < 4; ++a) {
            exx += gradN[a].x * disp[a].x;
            eyy += gradN[a].y * disp[a].y;
            ezz += gradN[a].z * disp[a].z;
            gxy += gradN[a].y * disp[a].x + gradN[a].x * disp[a].y;
            gyz += gradN[a].z * disp[a].y + gradN[a].y * disp[a].z;
            gzx += gradN[a].x * disp[a].z + gradN[a].z * disp[a].x;
        }

        // Isotropic Hooke's law (Lame parameters lambda, mu)
        double E = mat.youngs_modulus_pa;
        double nu = mat.poissons_ratio;
        double mu = E / (2.0 * (1.0 + nu));
        double lambda = (E * nu) / ((1.0 + nu) * (1.0 - 2.0 * nu));
        double tr_eps = exx + eyy + ezz;

        return StressTensor3D{
            .sxx = lambda * tr_eps + 2.0 * mu * exx,
            .syy = lambda * tr_eps + 2.0 * mu * eyy,
            .szz = lambda * tr_eps + 2.0 * mu * ezz,
            .sxy = mu * gxy,
            .syz = mu * gyz,
            .szx = mu * gzx
        };
    }

    // Explicit DEC Cotangent Laplace-Beltrami Transient Heat Diffusion: dT/dt = alpha * Delta_M T
    static void step_heat_diffusion(
        const CadManifold& surface,
        std::vector<double>& temperature_k,
        const std::vector<bool>& dirichlet_fixed,
        double alpha_m2s,
        double dt_sec,
        int substeps = 10)
    {
        const size_t nv = surface.vertices.size();
        if (temperature_k.size() != nv) {
            throw std::runtime_error("Temperature vector size mismatch with CadManifold vertices");
        }

        std::unordered_map<uint64_t, double> edge_w;
        auto ekey = [](uint32_t u, uint32_t v) -> uint64_t {
            if (u > v) std::swap(u, v);
            return (static_cast<uint64_t>(u) << 32) | static_cast<uint64_t>(v);
        };
        for (const auto& f : surface.faces) {
            Vec3d p0 = surface.vertices[f[0]], p1 = surface.vertices[f[1]], p2 = surface.vertices[f[2]];
            edge_w[ekey(f[1], f[2])] += 0.5 * CadManifold::cotan(p1 - p0, p2 - p0);
            edge_w[ekey(f[2], f[0])] += 0.5 * CadManifold::cotan(p2 - p1, p0 - p1);
            edge_w[ekey(f[0], f[1])] += 0.5 * CadManifold::cotan(p0 - p2, p1 - p2);
        }

        double sub_dt = dt_sec / static_cast<double>(std::max(1, substeps));
        std::vector<double> lap_T(nv, 0.0);

        for (int step = 0; step < substeps; ++step) {
            std::fill(lap_T.begin(), lap_T.end(), 0.0);
            for (const auto& [k, w] : edge_w) {
                uint32_t u = static_cast<uint32_t>(k >> 32);
                uint32_t v = static_cast<uint32_t>(k & 0xFFFFFFFFu);
                double flux = w * (temperature_k[v] - temperature_k[u]);
                lap_T[u] += flux;
                lap_T[v] -= flux;
            }
            for (size_t i = 0; i < nv; ++i) {
                if (i < dirichlet_fixed.size() && dirichlet_fixed[i]) continue;
                double area = std::max(1e-12, surface.dual_areas[i]);
                temperature_k[i] += sub_dt * alpha_m2s * (lap_T[i] / area);
            }
        }
    }
};

} // namespace bdecad::physics
