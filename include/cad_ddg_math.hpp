#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace bdecad::math {

struct Vec3d {
    double x = 0.0, y = 0.0, z = 0.0;
    Vec3d operator+(const Vec3d& o) const noexcept { return {x + o.x, y + o.y, z + o.z}; }
    Vec3d operator-(const Vec3d& o) const noexcept { return {x - o.x, y - o.y, z - o.z}; }
    Vec3d operator*(double s) const noexcept       { return {x * s, y * s, z * s}; }
};

inline double dot(Vec3d a, Vec3d b) noexcept { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3d cross(Vec3d a, Vec3d b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double length(Vec3d v) noexcept { return std::sqrt(dot(v, v)); }

struct CadManifold {
    std::vector<Vec3d>                   vertices;
    std::vector<std::array<uint32_t, 3>> faces;
    std::vector<double>                  dual_areas;
    std::vector<double>                  gaussian_angle_defect; // K_i = 2*pi - sum(theta_ij)
    std::vector<double>                  mean_curvature;

    static double interior_angle(Vec3d a, Vec3d b) noexcept {
        double la = length(a), lb = length(b);
        if (la < 1e-12 || lb < 1e-12) return 0.0;
        double c = std::clamp(dot(a, b) / (la * lb), -1.0, 1.0);
        return std::acos(c);
    }

    static double cotan(Vec3d a, Vec3d b) noexcept {
        double s = length(cross(a, b));
        return (s > 1e-12) ? (dot(a, b) / s) : 0.0;
    }

    [[nodiscard]] static CadManifold analyze(
        std::vector<Vec3d> verts,
        std::vector<std::array<uint32_t, 3>> tris)
    {
        constexpr double TWO_PI = 6.28318530717958647692;
        CadManifold m;
        m.vertices = std::move(verts);
        m.faces    = std::move(tris);
        const size_t nv = m.vertices.size();
        m.dual_areas.assign(nv, 0.0);
        m.gaussian_angle_defect.assign(nv, TWO_PI);
        m.mean_curvature.assign(nv, 0.0);

        std::unordered_map<uint64_t, double> edge_w;
        auto ekey = [](uint32_t u, uint32_t v) -> uint64_t {
            if (u > v) std::swap(u, v);
            return (static_cast<uint64_t>(u) << 32) | static_cast<uint64_t>(v);
        };

        for (const auto& f : m.faces) {
            Vec3d p0 = m.vertices[f[0]], p1 = m.vertices[f[1]], p2 = m.vertices[f[2]];
            double area = 0.5 * length(cross(p1 - p0, p2 - p0));
            for (int k = 0; k < 3; ++k) m.dual_areas[f[k]] += area / 3.0;

            m.gaussian_angle_defect[f[0]] -= interior_angle(p1 - p0, p2 - p0);
            m.gaussian_angle_defect[f[1]] -= interior_angle(p2 - p1, p0 - p1);
            m.gaussian_angle_defect[f[2]] -= interior_angle(p0 - p2, p1 - p2);

            edge_w[ekey(f[1], f[2])] += 0.5 * cotan(p1 - p0, p2 - p0);
            edge_w[ekey(f[2], f[0])] += 0.5 * cotan(p2 - p1, p0 - p1);
            edge_w[ekey(f[0], f[1])] += 0.5 * cotan(p0 - p2, p1 - p2);
        }

        std::vector<Vec3d> lap(nv, Vec3d{});
        for (const auto& [k, w] : edge_w) {
            uint32_t u = static_cast<uint32_t>(k >> 32);
            uint32_t v = static_cast<uint32_t>(k & 0xFFFFFFFFu);
            Vec3d d = m.vertices[v] - m.vertices[u];
            lap[u] = lap[u] + d * w;
            lap[v] = lap[v] - d * w;
        }

        for (size_t i = 0; i < nv; ++i) {
            m.mean_curvature[i] = length(lap[i]) / (2.0 * std::max(1e-12, m.dual_areas[i]));
        }
        return m;
    }

    // Discrete Gauss-Bonnet invariant: total_angle_defect / (2*pi) == Euler characteristic chi
    [[nodiscard]] double euler_characteristic() const noexcept {
        constexpr double TWO_PI = 6.28318530717958647692;
        double sum = 0.0;
        for (double k : gaussian_angle_defect) sum += k;
        return sum / TWO_PI;
    }
};

struct DistanceConstraint {
    uint32_t i;
    uint32_t j;
    double   target_distance;
};

// Iterative Position-Based / Gauss-Newton Geometric Sketch Constraint Solver
class GeometricConstraintSolver {
public:
    static double solve_distance_constraints(
        std::vector<Vec3d>& pts,
        const std::vector<DistanceConstraint>& constraints,
        const std::vector<bool>& pinned,
        int max_iters = 64,
        double tol = 1e-7)
    {
        double max_err = 0.0;
        for (int it = 0; it < max_iters; ++it) {
            max_err = 0.0;
            for (const auto& c : constraints) {
                Vec3d diff = pts[c.j] - pts[c.i];
                double d = length(diff);
                double err = d - c.target_distance;
                max_err = std::max(max_err, std::abs(err));
                if (d < 1e-12 || std::abs(err) < tol) continue;

                Vec3d dir = diff * (1.0 / d);
                bool pin_i = (c.i < pinned.size() && pinned[c.i]);
                bool pin_j = (c.j < pinned.size() && pinned[c.j]);

                if (!pin_i && !pin_j) {
                    pts[c.i] = pts[c.i] + dir * (0.5 * err);
                    pts[c.j] = pts[c.j] - dir * (0.5 * err);
                } else if (!pin_i) {
                    pts[c.i] = pts[c.i] + dir * err;
                } else if (!pin_j) {
                    pts[c.j] = pts[c.j] - dir * err;
                }
            }
            if (max_err < tol) break;
        }
        return max_err;
    }
};

} // namespace bdecad::math
