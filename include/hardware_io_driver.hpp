#pragma once

#include "fovea_cortical.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace bdecad::agsi {

struct RawStereoCameraFrame {
    uint32_t width = 0;
    uint32_t height = 0;
    std::span<const uint8_t> left_rgb;  // RGB24 buffer from Left Camera
    std::span<const uint8_t> right_rgb; // RGB24 buffer from Right Camera
};

struct RawStereoAudioWindow {
    uint32_t sample_rate_hz = 16000;
    std::span<const int16_t> left_pcm;  // 100ms window (e.g., 1600 samples @ 16kHz)
    std::span<const int16_t> right_pcm;
};

struct ActuatorJointCommand {
    uint8_t joint_id = 0;       // 0..15 locomotive / appendage servo/motor ID
    float   target_angle_rad = 0.0f;
    float   torque_limit_nm = 5.0f;
    bool    emergency_brake = false;
};

// Hardware Abstraction Layer for Physical Binocular Cameras, Stereo Mics & Robotic Actuators
class PhysicalHardwareHAL {
public:
    // Active Foveated Gaze Extraction: concentrates 45-45-90 triangles at (gaze_x, gaze_y)
    // and computes stereo disparity (depth) between Left & Right cameras
    static BrainWave100ms capture_foveated_wave(const RawStereoCameraFrame& cam,
                                                const RawStereoAudioWindow& audio,
                                                float gaze_x,
                                                float gaze_y) {
        BrainWave100ms wave{};
        wave.gaze_x = std::clamp(gaze_x, -1.0f, 1.0f);
        wave.gaze_y = std::clamp(gaze_y, -1.0f, 1.0f);

        if (cam.width > 0 && cam.height > 0 &&
            cam.left_rgb.size() >= size_t(cam.width) * cam.height * 3 &&
            cam.right_rgb.size() >= size_t(cam.width) * cam.height * 3) {

            // Sample concentric foveal rings (dense near gaze center, sparse in periphery)
            constexpr float kRingRadii[3] = {0.08f, 0.25f, 0.65f};
            constexpr float kRingScales[3] = {0.06f, 0.16f, 0.40f};

            for (int ring = 0; ring < 3; ++ring) {
                const float rad = kRingRadii[ring];
                for (int dir = 0; dir < 8; ++dir) {
                    const float ang = float(dir) * 0.78539816f;
                    const float nx = std::clamp(wave.gaze_x + std::cos(ang) * rad, -0.98f, 0.98f);
                    const float ny = std::clamp(wave.gaze_y + std::sin(ang) * rad, -0.98f, 0.98f);

                    const uint32_t px = uint32_t((nx + 1.0f) * 0.5f * float(cam.width - 1));
                    const uint32_t py = uint32_t((ny + 1.0f) * 0.5f * float(cam.height - 1));
                    const size_t l_idx = (size_t(py) * cam.width + px) * 3;

                    const uint8_t lr = cam.left_rgb[l_idx];
                    const uint8_t lg = cam.left_rgb[l_idx + 1];
                    const uint8_t lb = cam.left_rgb[l_idx + 2];

                    // Horizontal epipolar search in Right Camera for stereo depth disparity
                    int best_dx = 0;
                    int best_sad = 100000;
                    const int max_disp = std::min<int>(32, int(px));
                    for (int dx = 0; dx <= max_disp; ++dx) {
                        const size_t r_idx = (size_t(py) * cam.width + (px - dx)) * 3;
                        const int sad = std::abs(int(lr) - int(cam.right_rgb[r_idx])) +
                                        std::abs(int(lg) - int(cam.right_rgb[r_idx + 1])) +
                                        std::abs(int(lb) - int(cam.right_rgb[r_idx + 2]));
                        if (sad < best_sad) {
                            best_sad = sad;
                            best_dx = dx;
                        }
                    }

                    wave.vision_triangles.push_back(FoveaTriangle{
                        nx, ny, float(best_dx), ang, kRingScales[ring], lr, lg, lb
                    });
                }
            }
        }

        // Extract Stereo Audio Pitch (zero-crossing rate) & Amplitude Delta
        if (!audio.left_pcm.empty() && audio.left_pcm.size() == audio.right_pcm.size()) {
            uint16_t zc_l = 0, zc_r = 0;
            int64_t energy_l = 0, energy_r = 0;
            for (size_t i = 1; i < audio.left_pcm.size(); ++i) {
                if ((audio.left_pcm[i - 1] < 0) != (audio.left_pcm[i] < 0)) ++zc_l;
                if ((audio.right_pcm[i - 1] < 0) != (audio.right_pcm[i] < 0)) ++zc_r;
                energy_l += std::abs(int(audio.left_pcm[i]));
                energy_r += std::abs(int(audio.right_pcm[i]));
            }
            const int16_t amp_l = int16_t(energy_l / int64_t(audio.left_pcm.size()));
            const int16_t amp_r = int16_t(energy_r / int64_t(audio.right_pcm.size()));
            if (amp_l > 50 || amp_r > 50) {
                wave.audio_deltas.push_back(StereoAudioDelta{zc_l, zc_r, amp_l, amp_r});
            }
        }

        return wave;
    }

    // Generate deterministic actuator trajectory commands for locomotive / appendage motors
    static std::vector<ActuatorJointCommand> plan_appendage_motion(uint8_t num_joints,
                                                                   float target_reach_norm,
                                                                   bool safe_verified) {
        std::vector<ActuatorJointCommand> cmds;
        cmds.reserve(num_joints);
        for (uint8_t j = 0; j < num_joints; ++j) {
            if (!safe_verified) {
                cmds.push_back(ActuatorJointCommand{j, 0.0f, 0.0f, true});
            } else {
                const float angle = target_reach_norm * (1.0f / float(j + 1)) * 1.25f;
                cmds.push_back(ActuatorJointCommand{j, angle, 12.0f, false});
            }
        }
        return cmds;
    }
};

} // namespace bdecad::agsi
