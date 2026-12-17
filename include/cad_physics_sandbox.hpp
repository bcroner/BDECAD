#pragma once

#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace bdecad::agsi {

struct Vec3f {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

// Regular 4-point tetrahedron compatible with BriansDB 3D/4D spatial index
struct CadTetra4D {
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
    float scale = 1.0f;
    uint8_t r = 180, g = 190, b = 210, a = 255;
    uint16_t start_frame = 0;
    uint16_t end_frame = 0;
};

struct CadAssembly4D {
    std::string design_name;
    double outer_radius_mm = 45.0;
    double wall_thickness_mm = 4.2;
    double chamber_length_mm = 180.0;
    double material_density_gcc = 3.9;
    double base_yield_mpa = 1650.0;
    uint16_t time_steps = 1;
    std::vector<CadTetra4D> tetras;
};

// Parametric 3D/4D CAD Geometry & Virtual Physics Sandbox
class CadPhysicsSandbox {
public:
    // Synthesize a parametric 3D/4D CAD assembly directly from a solved 3SAT bit assignment
    static CadAssembly4D synthesize_from_sat(const std::string& name,
                                             const std::vector<uint8_t>& sat_bits,
                                             uint16_t time_steps = 4) {
        CadAssembly4D cad{};
        cad.design_name = name;
        cad.time_steps = time_steps;

        const bool use_lightweight_matrix = (!sat_bits.empty() && sat_bits[0] == 1);
        const bool use_carbon_reinforce   = (sat_bits.size() > 1 && sat_bits[1] == 1);
        const bool use_fluted_cooling     = (sat_bits.size() > 2 && sat_bits[2] == 0);

        cad.material_density_gcc = use_lightweight_matrix ? 3.85 : 7.85;
        cad.base_yield_mpa       = (use_lightweight_matrix ? 1150.0 : 850.0) +
                                   (use_carbon_reinforce ? 520.0 : 0.0);
        cad.wall_thickness_mm    = use_fluted_cooling ? 3.8 : 5.2;

        // Generate 4D regular tetrahedron lattice representing the rotary/tubular CAD assembly
        for (uint16_t t = 0; t < time_steps; ++t) {
            const float angle_offset = float(t) * 0.392699f; // 22.5 deg rotation per frame
            for (int seg = 0; seg < 8; ++seg) {
                const float theta = angle_offset + float(seg) * 0.785398f;
                const float r_norm = 0.55f;
                cad.tetras.push_back(CadTetra4D{
                    std::cos(theta) * r_norm,
                    std::sin(theta) * r_norm,
                    (float(seg) / 4.0f) - 0.85f,
                    0.22f,
                    use_carbon_reinforce ? uint8_t(60) : uint8_t(190),
                    use_lightweight_matrix ? uint8_t(210) : uint8_t(190),
                    235,
                    255,
                    t,
                    t
                });
            }
        }
        return cad;
    }

    // Run virtual physics simulation and return CAD hook measurements for SpecVerifierVM
    static std::unordered_map<std::string, double> simulate_physics_hooks(const CadAssembly4D& cad) {
        const double r_out_m = cad.outer_radius_mm * 1e-3;
        const double r_in_m  = std::max(0.005, (cad.outer_radius_mm - cad.wall_thickness_mm) * 1e-3);
        const double len_m   = cad.chamber_length_mm * 1e-3;

        const double volume_m3 = 3.1415926535 * (r_out_m * r_out_m - r_in_m * r_in_m) * len_m;
        const double mass_kg   = volume_m3 * (cad.material_density_gcc * 1000.0);

        // Lighter rotational inertia & higher structural stiffness enable higher cyclic rate (RPM)
        const double rpm = 520.0 + (450.0 / std::max(0.5, mass_kg)) + (cad.base_yield_mpa * 0.04);

        return {
            {"rpm", rpm},
            {"yield_mpa", cad.base_yield_mpa},
            {"mass_kg", mass_kg}
        };
    }

    // Export 3D/4D CAD assembly to standard ASCII STL mesh
    static std::string export_stl(const CadAssembly4D& cad, uint16_t frame = 0) {
        std::ostringstream out;
        out << "solid " << cad.design_name << "\n";
        constexpr float loc[4][3] = {
            { 1.0f,  1.0f,  1.0f}, { 1.0f, -1.0f, -1.0f},
            {-1.0f,  1.0f, -1.0f}, {-1.0f, -1.0f,  1.0f}
        };
        constexpr int faces[4][3] = {{0, 1, 2}, {0, 2, 3}, {0, 3, 1}, {1, 3, 2}};

        for (const auto& tet : cad.tetras) {
            if (frame < tet.start_frame || frame > tet.end_frame) continue;
            Vec3f v[4];
            for (int i = 0; i < 4; ++i) {
                v[i] = {tet.tx + loc[i][0] * tet.scale,
                        tet.ty + loc[i][1] * tet.scale,
                        tet.tz + loc[i][2] * tet.scale};
            }
            for (int f = 0; f < 4; ++f) {
                out << "  facet normal 0.0 0.0 1.0\n    outer loop\n";
                for (int k = 0; k < 3; ++k) {
                    const auto& pt = v[faces[f][k]];
                    out << "      vertex " << pt.x << " " << pt.y << " " << pt.z << "\n";
                }
                out << "    endloop\n  endfacet\n";
            }
        }
        out << "endsolid " << cad.design_name << "\n";
        return out.str();
    }

    // Export parametric assembly to ISO 10303-21 STEP (.step) header + Cartesian points
    static std::string export_step(const CadAssembly4D& cad) {
        std::ostringstream out;
        out << "ISO-10303-21;\nHEADER;\n"
            << "FILE_DESCRIPTION(('BDECAD AGSI Synthesized Assembly'),'2;1');\n"
            << "FILE_NAME('" << cad.design_name << ".step','2026-12-17',('BrianCroner'),('BDECAD'),'','','');\n"
            << "FILE_SCHEMA(('AUTOMOTIVE_DESIGN'));\nENDSEC;\nDATA;\n";
        int ent = 1;
        for (const auto& tet : cad.tetras) {
            out << "#" << ent++ << "=CARTESIAN_POINT('',(" << tet.tx << "," << tet.ty << "," << tet.tz << "));\n";
        }
        out << "ENDSEC;\nEND-ISO-10303-21;\n";
        return out.str();
    }
};

} // namespace bdecad::agsi
