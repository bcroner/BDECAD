#pragma once

#include "asi_3sat_discovery.hpp"
#include "state_graph_agi.hpp"
#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace bdecad::agsi {

struct NandRuntimeStats {
    uint64_t wavefront_cycles = 0;
    uint64_t total_nands_fired = 0;
    uint64_t peak_parallel_width = 0;
    uint8_t  final_result_bit = 0;
};

struct Block16 {
    uint16_t data = 0;
    uint16_t clean = 0xFFFF;
};

// Live BriansArch 16x16x256 NAND Tile Runtime for BDECAD
class BriansNandRuntime {
public:
    BriansNandRuntime() {
        // Reserve bit 0 = constant FALSE (0), bit 1 = constant TRUE (1)
        write_bit(kConstFalseAddr, 0);
        write_bit(kConstTrueAddr, 1);
    }

    void write_bit(uint64_t addr, uint8_t val) {
        if (addr == kConstFalseAddr) val = 0;
        if (addr == kConstTrueAddr)  val = 1;
        const uint64_t blk = addr >> 4;
        const uint8_t off = static_cast<uint8_t>(addr & 15ULL);
        if (val & 1U) mem_[blk].data |= (1U << off);
        else          mem_[blk].data &= ~(1U << off);
        mem_[blk].clean |= (1U << off);
    }

    uint8_t read_bit(uint64_t addr) const {
        if (addr == kConstFalseAddr) return 0;
        if (addr == kConstTrueAddr)  return 1;
        const uint64_t blk = addr >> 4;
        const uint8_t off = static_cast<uint8_t>(addr & 15ULL);
        auto it = mem_.find(blk);
        return (it == mem_.end()) ? 0 : ((it->second.data >> off) & 1U);
    }

    NandRuntimeStats execute(const std::vector<BriansArchNandPacket>& prog,
                             uint64_t watch_bit_addr = kConstTrueAddr,
                             uint64_t max_cycles = 100000) {
        NandRuntimeStats stats{};
        if (prog.empty()) {
            stats.final_result_bit = read_bit(watch_bit_addr);
            return stats;
        }

        // Mark all destination write-back bits DIRTY prior to wavefront scheduling
        for (const auto& inst : prog) {
            if (inst.wb_addr >= kFirstVarAddr) {
                mem_[inst.wb_addr >> 4].clean &= ~(1U << (inst.wb_addr & 15ULL));
            }
        }

        std::vector<uint8_t> done(prog.size(), 0);
        size_t completed = 0;

        while (completed < prog.size() && stats.wavefront_cycles < max_cycles) {
            std::vector<size_t> ready;
            for (size_t i = 0; i < prog.size(); ++i) {
                if (done[i]) continue;
                if (is_clean(prog[i].l_addr) && is_clean(prog[i].r_addr)) {
                    ready.push_back(i);
                    if (ready.size() == 65536) break; // 16x16x256 max tile width
                }
            }

            if (ready.empty()) break;
            stats.wavefront_cycles++;
            stats.total_nands_fired += ready.size();
            stats.peak_parallel_width = std::max<uint64_t>(stats.peak_parallel_width, ready.size());

            for (size_t idx : ready) {
                const auto& inst = prog[idx];
                const uint8_t out = (~(read_bit(inst.l_addr) & read_bit(inst.r_addr))) & 1U;
                if (inst.wb_addr >= kFirstVarAddr) {
                    write_bit(inst.wb_addr, out);
                }
                done[idx] = 1;
                ++completed;
            }
        }

        stats.final_result_bit = read_bit(watch_bit_addr);
        return stats;
    }

private:
    std::unordered_map<uint64_t, Block16> mem_;

    bool is_clean(uint64_t addr) const {
        if (addr <= kConstTrueAddr) return true;
        auto it = mem_.find(addr >> 4);
        return (it == mem_.end()) ? true : (((it->second.clean >> (addr & 15ULL)) & 1U) != 0);
    }
};

} // namespace bdecad::agsi
