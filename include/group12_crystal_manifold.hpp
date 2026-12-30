#pragma once

#include "cad_chemistry_materials.hpp"
#include "cad_ddg_math.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace bdecad::chemistry {

using bdecad::math::CadManifold;
using bdecad::math::Vec3d;

struct CrystalManifoldExport {
    std::string formula;
    std::string motif;
    uint8_t     coordination_number = 0;
    uint32_t    polyhedra_count = 0;
    double      total_euler_chi = 0.0;
    double      ladder_d10_strength = 0.0;
    bool        metal_subclosed = false;
    CadManifold manifold;
};

// Synthesizes 3D solid-state Group 12 dihalide coordination polyhedra & exports BriansDB (.bdb / BDB1)
class Group12CrystalManifoldBuilder {
public:
    // Appends a closed, outward-oriented triangulated coordination polyhedron (chi = 2) centered at `center`
    static void append_coordination_polyhedron(
        std::vector<Vec3d>& verts,
        std::vector<std::array<uint32_t, 3>>& faces,
        Vec3d center,
        double bond_r,
        uint8_t cn,
        uint32_t cell_idx)
    {
        const uint32_t base = static_cast<uint32_t>(verts.size());

        if (cn == 2) {
            // Linear D_inf_h rod (X - M - X) discretized as a closed 6-sided bipyramidal spindle (chi = 2)
            constexpr double TWO_PI = 6.28318530717958647692;
            const double rad = bond_r * 0.22;
            const double tilt = (cell_idx % 2 == 0) ? 0.12 : -0.12; // herringbone molecular crystal packing
            verts.push_back(center + Vec3d{-bond_r, tilt, 0.0}); // 0: left halogen X
            verts.push_back(center + Vec3d{+bond_r, tilt, 0.0}); // 1: right halogen X
            for (int k = 0; k < 6; ++k) {
                double ang = TWO_PI * static_cast<double>(k) / 6.0;
                verts.push_back(center + Vec3d{0.0, tilt + rad * std::cos(ang), rad * std::sin(ang)});
            }
            for (uint32_t k = 0; k < 6; ++k) {
                uint32_t nxt = (k + 1) % 6;
                faces.push_back({base + 0, base + 2 + nxt, base + 2 + k});
                faces.push_back({base + 1, base + 2 + k, base + 2 + nxt});
            }
        } else if (cn == 4) {
            // Regular MX4 tetrahedron (4 vertices, 4 faces, chi = 2)
            const double s = bond_r / std::sqrt(3.0);
            const double sign = (cell_idx % 2 == 0) ? 1.0 : -1.0;
            verts.push_back(center + Vec3d{ s,  s * sign,  s});
            verts.push_back(center + Vec3d{-s, -s * sign,  s});
            verts.push_back(center + Vec3d{-s,  s * sign, -s});
            verts.push_back(center + Vec3d{ s, -s * sign, -s});
            if (sign > 0.0) {
                faces.push_back({base + 0, base + 1, base + 2});
                faces.push_back({base + 0, base + 3, base + 1});
                faces.push_back({base + 0, base + 2, base + 3});
                faces.push_back({base + 1, base + 3, base + 2});
            } else {
                faces.push_back({base + 0, base + 2, base + 1});
                faces.push_back({base + 0, base + 1, base + 3});
                faces.push_back({base + 0, base + 3, base + 2});
                faces.push_back({base + 1, base + 2, base + 3});
            }
        } else if (cn == 6) {
            // Regular MX6 octahedron (6 vertices, 8 faces, chi = 2)
            verts.push_back(center + Vec3d{ bond_r, 0.0, 0.0}); // 0: +x
            verts.push_back(center + Vec3d{-bond_r, 0.0, 0.0}); // 1: -x
            verts.push_back(center + Vec3d{0.0,  bond_r, 0.0}); // 2: +y
            verts.push_back(center + Vec3d{0.0, -bond_r, 0.0}); // 3: -y
            verts.push_back(center + Vec3d{0.0, 0.0,  bond_r}); // 4: +z
            verts.push_back(center + Vec3d{0.0, 0.0, -bond_r}); // 5: -z

            faces.push_back({base + 0, base + 2, base + 4});
            faces.push_back({base + 2, base + 1, base + 4});
            faces.push_back({base + 1, base + 3, base + 4});
            faces.push_back({base + 3, base + 0, base + 4});
            faces.push_back({base + 2, base + 0, base + 5});
            faces.push_back({base + 1, base + 2, base + 5});
            faces.push_back({base + 3, base + 1, base + 5});
            faces.push_back({base + 0, base + 3, base + 5});
        } else {
            // CN = 8 Cubic Fluorite MF8 coordination cube (8 vertices, 12 triangles, chi = 2)
            const double h = bond_r / std::sqrt(3.0);
            verts.push_back(center + Vec3d{-h, -h, -h}); // 0
            verts.push_back(center + Vec3d{ h, -h, -h}); // 1
            verts.push_back(center + Vec3d{ h,  h, -h}); // 2
            verts.push_back(center + Vec3d{-h,  h, -h}); // 3
            verts.push_back(center + Vec3d{-h, -h,  h}); // 4
            verts.push_back(center + Vec3d{ h, -h,  h}); // 5
            verts.push_back(center + Vec3d{ h,  h,  h}); // 6
            verts.push_back(center + Vec3d{-h,  h,  h}); // 7

            const uint32_t q[6][4] = {
                {0, 3, 2, 1}, {4, 5, 6, 7}, {0, 1, 5, 4},
                {2, 3, 7, 6}, {1, 2, 6, 5}, {3, 0, 4, 7}
            };
            for (const auto& f : q) {
                faces.push_back({base + f[0], base + f[1], base + f[2]});
                faces.push_back({base + f[0], base + f[2], base + f[3]});
            }
        }
    }

    // Generates a multi-cell 3D solid-state supercell manifold for any Group 12 dihalide
    [[nodiscard]] static CrystalManifoldExport build_supercell(
        Group12Metal m,
        Halogen x,
        uint32_t nx = 2,
        uint32_t ny = 2,
        uint32_t nz = 1)
    {
        auto model = MolecularAndMaterialsEngine::synthesize_group12_halide(m, x);
        const double r = model.gas_bond_length_angstrom;
        const uint8_t cn = model.predicted_solid_cn;

        std::vector<Vec3d> verts;
        std::vector<std::array<uint32_t, 3>> faces;

        uint32_t idx = 0;
        for (uint32_t iz = 0; iz < nz; ++iz) {
            for (uint32_t iy = 0; iy < ny; ++iy) {
                for (uint32_t ix = 0; ix < nx; ++ix) {
                    Vec3d pos{};
                    if (cn == 2) {
                        // Herringbone molecular crystal spacing (HgCl2 / HgBr2)
                        pos = {ix * (2.45 * r), iy * (1.35 * r), iz * (1.45 * r)};
                    } else if (cn == 4) {
                        // Corner-sharing ZnCl4 / alpha-HgI2 tetrahedral network spacing
                        double shift = ((ix + iy + iz) % 2 == 0) ? 0.0 : (0.35 * r);
                        pos = {ix * (1.65 * r), iy * (1.65 * r) + shift, iz * (1.85 * r)};
                    } else if (cn == 6) {
                        // Layered CdI2 (ABAB) / CdCl2 (ABCABC) hexagonal sheet spacing
                        double layer_shift = (x == Halogen::I)
                            ? ((iz % 2) * 0.5 * r)
                            : ((iz % 3) * 0.333 * r);
                        double hex_offset = (iy % 2) * (0.866 * r);
                        pos = {ix * (1.732 * r) + hex_offset + layer_shift,
                               iy * (1.50 * r),
                               iz * (2.65 * r)};
                    } else {
                        // Cubic Fluorite (CdF2 / HgF2) lattice spacing
                        pos = {ix * (1.35 * r), iy * (1.35 * r), iz * (1.35 * r)};
                    }
                    append_coordination_polyhedron(verts, faces, pos, r, cn, idx++);
                }
            }
        }

        auto manifold = CadManifold::analyze(std::move(verts), std::move(faces));
        return CrystalManifoldExport{
            .formula = model.formula,
            .motif = model.predicted_lattice_motif,
            .coordination_number = cn,
            .polyhedra_count = idx,
            .total_euler_chi = manifold.euler_characteristic(),
            .manifold = std::move(manifold)
        };
    }

    // Serializes the solid-state Group 12 crystal manifold into BriansDB BDB1 (0x0044) format
    static size_t export_to_briansdb(const CrystalManifoldExport& crystal, const std::string& out_bdb_path) {
        constexpr uint32_t BDB_MAGIC = 0x31424442u; // "BDB1"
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

        Vec3d min_b{1e18, 1e18, 1e18}, max_b{-1e18, -1e18, -1e18};
        for (const auto& v : crystal.manifold.vertices) {
            min_b.x = std::min(min_b.x, v.x); min_b.y = std::min(min_b.y, v.y); min_b.z = std::min(min_b.z, v.z);
            max_b.x = std::max(max_b.x, v.x); max_b.y = std::max(max_b.y, v.y); max_b.z = std::max(max_b.z, v.z);
        }

        push_u32(BDB_MAGIC);
        push_u16(STREAM_TYPE_DDG);
        push_u16(0x0003);
        push_u32(static_cast<uint32_t>(crystal.manifold.vertices.size()));
        push_u32(static_cast<uint32_t>(crystal.manifold.faces.size()));
        push_u32(0);
        push_f32(static_cast<float>(min_b.x));
        push_f32(static_cast<float>(min_b.y));
        push_f32(static_cast<float>(min_b.z));
        push_f32(static_cast<float>(max_b.x));
        push_f32(static_cast<float>(max_b.y));
        push_f32(static_cast<float>(max_b.z));

        Vec3d prev{};
        for (const auto& v : crystal.manifold.vertices) {
            push_f32(static_cast<float>(v.x - prev.x));
            push_f32(static_cast<float>(v.y - prev.y));
            push_f32(static_cast<float>(v.z - prev.z));
            prev = v;
        }
        for (const auto& f : crystal.manifold.faces) {
            push_u32(f[0]); push_u32(f[1]); push_u32(f[2]);
        }

        std::ofstream ofs(out_bdb_path, std::ios::binary);
        if (!ofs) throw std::runtime_error("Failed to write BriansDB .bdb file: " + out_bdb_path);
        ofs.write(reinterpret_cast<const char*>(blob.data()), static_cast<std::streamsize>(blob.size()));
        ofs.close();
        return blob.size();
    }
};

} // namespace bdecad::chemistry
