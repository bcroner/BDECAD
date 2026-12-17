#pragma once

#include "state_graph_agi.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace bdecad::agsi {

// Exact 384-bit (48-byte) AXI4-Stream DMA Beat matching BriansArch/rtl/io/pcie_tile_bridge.sv
struct alignas(16) AxiStreamBeat384 {
    std::array<uint64_t, 6> words{}; // 6 x 64-bit = 384 bits
};

// Host PCIe Gen5/6 DMA & AXI4-Stream Hardware Dispatch Driver
class PcieHardwareBridge {
public:
    // Pack a 320-bit BriansArchNandPacket into a 384-bit AXI4-Stream beat targeting (tile_id, row, col)
    static AxiStreamBeat384 pack_brians_arch_beat(uint32_t tile_id,
                                                  uint8_t row_lane,
                                                  uint8_t col_unit,
                                                  const BriansArchNandPacket& pkt) {
        AxiStreamBeat384 beat{};
        // [319:0] = 5 x 64-bit NAND fields
        beat.words[0] = pkt.pid;
        beat.words[1] = pkt.l_addr;
        beat.words[2] = pkt.r_addr;
        beat.words[3] = pkt.wb_addr;
        beat.words[4] = pkt.cond_branch_ip;

        // [383:320] = Routing header: [383:352]=tile_id, [351:348]=row_lane, [347:344]=col_unit
        const uint64_t hdr = (uint64_t(tile_id) << 32) |
                             (uint64_t(row_lane & 0xFU) << 28) |
                             (uint64_t(col_unit & 0xFU) << 24);
        beat.words[5] = hdr;
        return beat;
    }

    // Distribute an entire NAND program across all 16 horizontal lanes & 16 vertical units of a tile
    static std::vector<AxiStreamBeat384> build_dma_descriptor_ring(uint32_t tile_id,
                                                                   const std::vector<BriansArchNandPacket>& prog) {
        std::vector<AxiStreamBeat384> ring;
        ring.reserve(prog.size());
        for (size_t i = 0; i < prog.size(); ++i) {
            const uint8_t row = static_cast<uint8_t>(i & 0xFU);        // 16 RISC-V lane cores
            const uint8_t col = static_cast<uint8_t>((i >> 4) & 0xFU); // 16 vertical NAND units
            ring.push_back(pack_brians_arch_beat(tile_id, row, col, prog[i]));
        }
        return ring;
    }

    // Encode BriansRISCV Custom-0 (opcode 7'b0001011) hardware bit-block swap instruction word
    static uint32_t encode_riscv_custom_swap(uint8_t rd, uint8_t rs1, uint8_t rs2) {
        return (uint32_t(rs2 & 0x1FU) << 20) |
               (uint32_t(rs1 & 0x1FU) << 15) |
               (uint32_t(rd  & 0x1FU) << 7)  |
               0x0BU; // Custom-0 FU_MATRIX_AMX / IGDC accelerator pipe
    }
};

} // namespace bdecad::agsi
