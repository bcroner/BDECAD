#include "group12_crystal_manifold.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>

int main() {
    using namespace bdecad::chemistry;

    // 1. ZnCl2: Corner-sharing ZnCl4 tetrahedral network (2x2x1 = 4 closed tetrahedra -> chi = 4*2 = 8)
    auto zncl2 = Group12CrystalManifoldBuilder::build_supercell(Group12Metal::Zn, Halogen::Cl, 2, 2, 1);
    assert(zncl2.coordination_number == 4);
    assert(zncl2.polyhedra_count == 4);
    assert(std::fabs(zncl2.total_euler_chi - 8.0) < 1e-6);

    // 2. CdI2: Hexagonal ABAB layered lattice (2x2x2 = 8 closed octahedra -> chi = 8*2 = 16)
    auto cdi2 = Group12CrystalManifoldBuilder::build_supercell(Group12Metal::Cd, Halogen::I, 2, 2, 2);
    assert(cdi2.coordination_number == 6);
    assert(cdi2.polyhedra_count == 8);
    assert(std::fabs(cdi2.total_euler_chi - 16.0) < 1e-6);

    // 3. HgCl2: Discrete linear D_inf_h molecular crystal (3x2x1 = 6 closed rods -> chi = 6*2 = 12)
    auto hgcl2 = Group12CrystalManifoldBuilder::build_supercell(Group12Metal::Hg, Halogen::Cl, 3, 2, 1);
    assert(hgcl2.coordination_number == 2);
    assert(hgcl2.polyhedra_count == 6);
    assert(std::fabs(hgcl2.total_euler_chi - 12.0) < 1e-6);

    // 4. Verify BriansDB BDB1 (0x0044) binary archive export
    const std::string tmp_bdb = "/tmp/test_cdi2_supercell.bdb";
    size_t bytes = Group12CrystalManifoldBuilder::export_to_briansdb(cdi2, tmp_bdb);
    assert(bytes > 44);
    std::ifstream ifs(tmp_bdb, std::ios::binary);
    uint32_t magic = 0;
    ifs.read(reinterpret_cast<char*>(&magic), 4);
    assert(magic == 0x31424442u);
    ifs.close();
    std::remove(tmp_bdb.c_str());

    assert(zncl2.metal_subclosed && zncl2.ladder_d10_strength == 0.0);
    assert(cdi2.metal_subclosed && cdi2.ladder_d10_strength == 0.0);
    assert(hgcl2.metal_subclosed && hgcl2.ladder_d10_strength == 0.0);
    std::cout << "[PASS] Group12CrystalManifoldBuilder: ZnCl4 (chi=8), CdI2 (chi=16), HgCl2 (chi=12) & BDB1 export verified.\n";
    return 0;
}
