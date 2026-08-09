// SVF — Simper Trapezoidal State-Variable Filter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <algorithm>
#include <cmath>

namespace homodyne {

static constexpr float PI_F = 3.14159265358979f;

// Andrew Simper's trapezoidal-integration SVF (cytomic.com, "Solving the
// continuous SVF equations using trapezoidal integration"). Two integrator
// states; LP, BP, HP available simultaneously from one process() call.
struct SVF {
    float ic1eq = 0.0f;     // Integrator 1 state
    float ic2eq = 0.0f;     // Integrator 2 state
    float g = 0.0f, k = 1.0f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float lastBP = 0.0f, lastHP = 0.0f;

    // Reset all state (call on sample rate change or reset events)
    inline void reset() {
        ic1eq = 0.0f;
        ic2eq = 0.0f;
        lastBP = 0.0f;
        lastHP = 0.0f;
    }

    // Recompute coefficients from cutoff (Hz) and Q.
    inline void setCoeff(float sampleRate, float cutoffHz, float Q) {
        float norm = cutoffHz / sampleRate;
        norm = std::min(std::max(norm, 1e-5f), 0.49f);
        g = std::tan(PI_F * norm);
        k = 1.0f / (Q > 0.001f ? Q : 0.001f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    // Process one sample. Returns lowpass output; BP/HP stored for accessors.
    inline float process(float input) {
        float v3 = input - ic2eq;
        float v1 = a1 * ic1eq + a2 * v3;
        float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        lastBP = v1;
        lastHP = input - k * v1 - v2;
        return v2;
    }

    inline float bp() const { return lastBP; }
    inline float hp() const { return lastHP; }
};

}  // namespace homodyne
