// POLAR — Polar Computer
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <cmath>
#include "svf.hpp"
#include <algorithm>

namespace homodyne {


// Convert Cartesian (I/Q) to polar (magnitude + phase).
// Uses hypot for overflow-safe magnitude, atan2 for angle.
struct Polar {
    // Basic conversion: magnitude in [0, ∞), phase in [-π, +π] radians.
    inline void process(float I, float Q,
                        float& magnitude, float& phase) {
        magnitude = std::hypot(I, Q);
        phase = std::atan2(Q, I);
    }

    // CV-friendly conversion: magnitude [0, 10V], phase [-5V, +5V].
    inline void processCV(float I, float Q,
                          float& magCV, float& phaseCV) {
        float mag = std::hypot(I, Q);
        float phase = std::atan2(Q, I);
        magCV = std::max(0.0f, mag);
        phaseCV = phase * (5.0f / PI_F);
    }
};

}  // namespace homodyne
