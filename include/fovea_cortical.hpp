#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

namespace bdecad::agsi {

struct FoveaTriangle {
    float tx = 0.0f;          // Gaze-centered X [-1, 1]
    float ty = 0.0f;          // Gaze-centered Y [-1, 1]
    float disparity = 0.0f;   // Binocular stereo depth offset (Left_X - Right_X)
    float rotation_rad = 0.0f;
    float scale = 1.0f;
    uint8_t r = 0, g = 0, b = 0;
};

struct StereoAudioDelta {
    uint16_t pitch_bin_l = 0;
    uint16_t pitch_bin_r = 0;
    int16_t  amp_delta_l = 0;
    int16_t  amp_delta_r = 0;
};

// One 0.1s (100ms) cortical snapshot ("brain wave")
struct BrainWave100ms {
    float gaze_x = 0.0f;
    float gaze_y = 0.0f;
    std::vector<FoveaTriangle> vision_triangles; // Dense near (gaze_x, gaze_y), sparse in periphery
    std::vector<StereoAudioDelta> audio_deltas;  // Significant pitch/volume changes only
};

// 3-second non-overlapping sensory state clip = 30 x 0.1s brain waves
struct SensoryClip3Sec {
    static constexpr size_t kWavesPerClip = 30;
    std::array<BrainWave100ms, kWavesPerClip> waves{};

    // Flatten into a compact bit-vector for AGI state graph & 3SAT input
    std::vector<uint8_t> to_bit_vector(size_t bits_per_wave = 256) const {
        std::vector<uint8_t> bits(kWavesPerClip * bits_per_wave, 0);
        for (size_t w = 0; w < kWavesPerClip; ++w) {
            const auto& wave = waves[w];
            const size_t base = w * bits_per_wave;
            // Encode foveated triangles into deterministic bit slots (all zeros if wave is blank)
            const size_t tri_count = std::min(wave.vision_triangles.size(), bits_per_wave / 16);
            for (size_t t = 0; t < tri_count; ++t) {
                const auto& tri = wave.vision_triangles[t];
                const uint16_t qx = static_cast<uint16_t>((tri.tx + 1.0f) * 7.5f) & 0xFU;
                const uint16_t qy = static_cast<uint16_t>((tri.ty + 1.0f) * 7.5f) & 0xFU;
                const uint16_t qd = static_cast<uint16_t>(std::clamp(tri.disparity + 8.0f, 0.0f, 15.0f)) & 0xFU;
                const uint16_t qc = static_cast<uint16_t>((tri.r + tri.g + tri.b) / 48) & 0xFU;
                const uint16_t packed = (qx << 12) | (qy << 8) | (qd << 4) | qc;
                for (size_t b = 0; b < 16; ++b) {
                    bits[base + t * 16 + b] = static_cast<uint8_t>((packed >> b) & 1U);
                }
            }
        }
        return bits;
    }
};

} // namespace bdecad::agsi
