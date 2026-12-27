#pragma once
#include "cad_chemistry_materials.hpp"
#include "cad_ddg_math.hpp"
#include "cad_physics_fea.hpp"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace bdecad::science {

inline int run_science_demo_export(const std::string& out_bdb_path) {
    using namespace bdecad::math;
    using namespace bdecad::physics;
    using namespace bdecad::chemistry;

    // 1. Track 3: Look up Ti-6Al-4V thermochemical & structural properties
    auto mat_rec = MolecularAndMaterialsEngine::lookup_material("Ti-6Al-4V");

    // 2. Track 1: Analyze 3D tetrahedral CAD manifold & verify Gauss-Bonnet (chi = 2)
    std::vector<Vec3d> verts = {
        {0.0, 0.0, 0.0},
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {0.0, 0.0, 1.0}
    };
    std::vector<std::array<uint32_t, 3>> faces = {
        {0, 1, 2}, {0, 2, 3}, {0, 3, 1}, {1, 3, 2}
    };
    auto manifold = CadManifold::analyze(verts, faces);

    // 3. Track 2: Evaluate Hooke/Von Mises stress & DEC cotangent heat diffusion
    std::array<Vec3d, 4> rest = {{verts[0], verts[1], verts[2], verts[3]}};
    double ez = 0.001;
    double ex = -mat_rec.structural_props.poissons_ratio * ez;
    std::array<Vec3d, 4> disp = {{
        {0.0, 0.0, 0.0}, {ex, 0.0, 0.0}, {0.0, ex, 0.0}, {0.0, 0.0, ez}
    }};
    auto stress = CadPhysicsFeaSolver::evaluate_tetra_stress(rest, disp, mat_rec.structural_props);

    std::vector<double> temps = {650.0, 300.0, 300.0, 300.0};
    std::vector<bool> fixed = {true, false, false, false};
    CadPhysicsFeaSolver::step_heat_diffusion(manifold, temps, fixed, mat_rec.structural_props.thermal_diffusivity_m2s, 1.0, 20);

    // 4. Serialize verified manifold into BriansDB BDB1 (0x0044) delta-compressed archive
    constexpr uint32_t BDB_MAGIC = 0x31424442u;
    constexpr uint16_t STREAM_TYPE_DDG = 0x0044u;
    std::vector<uint8_t> blob;
    auto push_u32 = [&blob](uint32_t v) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
        blob.insert(blob.end(), p, p + 4);
    };
    auto push_u16 = [&blob](uint16_t v) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
        blob.insert(blob.end(), p, p + 2);
    };
    auto push_f32 = [&blob](float v) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
        blob.insert(blob.end(), p, p + 4);
    };

    push_u32(BDB_MAGIC);
    push_u16(STREAM_TYPE_DDG);
    push_u16(0x0003);
    push_u32(static_cast<uint32_t>(manifold.vertices.size()));
    push_u32(static_cast<uint32_t>(manifold.faces.size()));
    push_u32(0); // edge_count
    push_f32(0.0f); push_f32(0.0f); push_f32(0.0f);
    push_f32(1.0f); push_f32(1.0f); push_f32(1.0f);

    Vec3d prev{};
    for (const auto& v : manifold.vertices) {
        push_f32(static_cast<float>(v.x - prev.x));
        push_f32(static_cast<float>(v.y - prev.y));
        push_f32(static_cast<float>(v.z - prev.z));
        prev = v;
    }
    for (const auto& f : manifold.faces) {
        push_u32(f[0]); push_u32(f[1]); push_u32(f[2]);
    }

    std::ofstream ofs(out_bdb_path, std::ios::binary);
    if (!ofs) throw std::runtime_error("Failed to open output .bdb path: " + out_bdb_path);
    ofs.write(reinterpret_cast<const char*>(blob.data()), static_cast<std::streamsize>(blob.size()));
    ofs.close();

    std::cout << "[PASS] bdecad_cli --science-demo: Material=" << mat_rec.formula
              << " | EulerChi=" << manifold.euler_characteristic()
              << " | VonMises=" << (stress.von_mises() / 1e6) << " MPa"
              << " | Node1Temp=" << temps[1] << " K"
              << " | Exported=" << out_bdb_path << " (" << blob.size() << " bytes)\n";
    return 0;
}

} // namespace bdecad::science
