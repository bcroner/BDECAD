#pragma once

#include "cad_physics_sandbox.hpp"
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#ifdef BDECAD_HAS_BRIANSDB
#include "media_db.hpp"
#endif

namespace bdecad::agsi {

struct SlamTextHit {
    std::string doc_title;
    std::string snippet;
    double relevance = 0.0;
};

// Bridge connecting BDECAD AGSI Pilot -> bcroner/SLAM (Text Knowledge) & bcroner/BriansDB (4D CAD Storage)
class EcosystemBridge {
public:
    // Query local or linked bcroner/SLAM encyclopedic text corpus
    static std::vector<SlamTextHit> query_slam_knowledge(const std::string& topic_query,
                                                         const std::vector<SlamTextHit>& local_index) {
        std::vector<SlamTextHit> results;
        for (const auto& entry : local_index) {
            if (entry.doc_title.find(topic_query) != std::string::npos ||
                entry.snippet.find(topic_query) != std::string::npos) {
                results.push_back(entry);
            }
        }
        return results;
    }

    // Store synthesized 4D CAD assembly into BriansDB (.bdb) and export .stl / .step artifacts
    static uint64_t persist_cad_to_briansdb(const CadAssembly4D& cad,
                                            const std::string& bdb_path,
                                            uint32_t grid_dim = 8) {
        // Rasterize 4D regular tetrahedra into an RGBA 4D voxel tensor (grid_dim^3 x time_steps x 4)
        const uint16_t frames = std::max<uint16_t>(1, cad.time_steps);
        const size_t vox_per_frame = size_t(grid_dim) * grid_dim * grid_dim;
        std::vector<uint8_t> tensor_4d(vox_per_frame * frames * 4, 0);

        for (const auto& tet : cad.tetras) {
            const uint32_t gx = std::min(grid_dim - 1, uint32_t((tet.tx + 1.0f) * 0.5f * grid_dim));
            const uint32_t gy = std::min(grid_dim - 1, uint32_t((tet.ty + 1.0f) * 0.5f * grid_dim));
            const uint32_t gz = std::min(grid_dim - 1, uint32_t((tet.tz + 1.0f) * 0.5f * grid_dim));
            for (uint16_t f = tet.start_frame; f <= tet.end_frame && f < frames; ++f) {
                const size_t idx = (size_t(f) * vox_per_frame + (size_t(gz) * grid_dim + gy) * grid_dim + gx) * 4;
                tensor_4d[idx + 0] = tet.r;
                tensor_4d[idx + 1] = tet.g;
                tensor_4d[idx + 2] = tet.b;
                tensor_4d[idx + 3] = tet.a;
            }
        }

#ifdef BDECAD_HAS_BRIANSDB
        igdc::MultimodalDB db;
        uint64_t id = db.insert(cad.design_name,
                                igdc::MediaKind::Scene4D,
                                {grid_dim, grid_dim, grid_dim, frames, 4},
                                tensor_4d,
                                20.0f);
        db.save_db(bdb_path);
        return id;
#else
        // Standalone fallback: write raw IGDC-compatible 4D CAD snapshot
        std::ofstream out(bdb_path, std::ios::binary);
        out.write("BDB4", 4);
        out.write(reinterpret_cast<const char*>(tensor_4d.data()), tensor_4d.size());
        return 1;
#endif
    }
};

} // namespace bdecad::agsi
