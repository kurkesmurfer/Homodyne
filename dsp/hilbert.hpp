// HILBERT — Wideband 90° Phase Splitter via Parallel All-Pass Cascades
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <cmath>
#include "svf.hpp"

namespace homodyne {

static constexpr int HILBERT_SECTIONS = 6;  // First-order sections per path

// Float clamp helper (Rack SDK only provides int clamp)
inline float fclamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// First-order all-pass section, direct form:
//   y[n] = c·(x[n] − y[n−1]) + x[n−1]
//   H(z) = (c + z⁻¹) / (1 + c·z⁻¹)  — unit magnitude, −90° phase at f0
//   c = (tan(π·f0/fs) − 1) / (tan(π·f0/fs) + 1)
struct AllpassSection {
    float c = 0.0f;
    float x1 = 0.0f, y1 = 0.0f;

    inline void reset() {
        x1 = 0.0f;
        y1 = 0.0f;
    }

    // Set corner frequency (normalized: f / sampleRate, 0 < f/fs < 0.5)
    inline void setCoeff(float normalizedFreq) {
        float t = std::tan(PI_F * fclamp(normalizedFreq, 0.0001f, 0.49f));
        c = (t - 1.0f) / (t + 1.0f);
    }

    inline float process(float input) {
        float y = c * (input - y1) + x1;
        x1 = input;
        y1 = y;
        return y;
    }
};

// Two parallel all-pass cascades whose corner frequencies are staggered
// logarithmically; path B's corners sit half a step above path A's, so the
// phase difference between the two outputs approximates 90° across the
// covered band (centered on the cutoff). Neither output is phase-aligned
// with the dry input — the 90° relationship is between the two outputs.
struct Hilbert {
    AllpassSection pathA[HILBERT_SECTIONS];
    AllpassSection pathB[HILBERT_SECTIONS];
    float lastSampleRate = 0.0f, lastCutoff = 0.0f, lastSpread = 0.0f;

    inline void reset() {
        for (int i = 0; i < HILBERT_SECTIONS; ++i) {
            pathA[i].reset();
            pathB[i].reset();
        }
    }

    // Recompute section corners. Cached: cheap no-op unless a value changed.
    // cutoffHz centers the band; spread (0.5–1) sets the per-section step in
    // decades, i.e. how wide the accurate-90° band is.
    inline void setParams(float sampleRate, float cutoffHz, float spread) {
        if (sampleRate == lastSampleRate && cutoffHz == lastCutoff && spread == lastSpread)
            return;
        lastSampleRate = sampleRate;
        lastCutoff = cutoffHz;
        lastSpread = spread;

        float norm = cutoffHz / sampleRate;
        for (int i = 0; i < HILBERT_SECTIONS; ++i) {
            float e = (static_cast<float>(i) - (HILBERT_SECTIONS - 1) * 0.5f) * spread;
            pathA[i].setCoeff(fclamp(norm * std::pow(10.0f, e), 0.0001f, 0.49f));
            pathB[i].setCoeff(fclamp(norm * std::pow(10.0f, e + spread * 0.5f), 0.0001f, 0.49f));
        }
    }

    // Process one sample; outI and out90 are ~90° apart in the band.
    inline void process(float input, float& outI, float& out90) {
        float a = input;
        float b = input;
        for (int i = 0; i < HILBERT_SECTIONS; ++i) {
            a = pathA[i].process(a);
            b = pathB[i].process(b);
        }
        outI = a;
        out90 = b;
    }
};

}  // namespace homodyne
