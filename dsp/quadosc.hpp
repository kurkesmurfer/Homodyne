// QUADOSC — Through-Zero Quadrature Oscillator
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <cmath>

namespace homodyne {

static constexpr int QUADOSC_TABLE_SIZE = 512;
static constexpr float QUADOSC_TWO_PI = 6.28318530717959f;

// Pre-computed sine lookup table (512 entries, 0 to 2π)
inline const float* quadoscLUT() {
    static float lut[QUADOSC_TABLE_SIZE];
    static bool initialized = false;
    if (!initialized) {
        for (int i = 0; i < QUADOSC_TABLE_SIZE; ++i)
            lut[i] = std::sin(QUADOSC_TWO_PI * i / QUADOSC_TABLE_SIZE);
        initialized = true;
    }
    return lut;
}

struct QUADOSC {
    float phase = 0.0f;       // Phase accumulator (radians, wrapped to [0, 2π))

    inline void reset() {
        phase = 0.0f;
    }

    // Advance phase and output quadrature I/Q.
    // freqNorm: frequency in cycles per sample (freq / sampleRate);
    //           may be negative for through-zero reversal.
    // phaseOffset: phase offset in radians, applied at readout only —
    //              a constant offset shifts phase, it does not detune.
    inline void process(float freqNorm, float phaseOffset,
                        float& outI, float& outQ) {
        phase = std::fmod(phase + QUADOSC_TWO_PI * freqNorm, QUADOSC_TWO_PI);
        if (phase < 0.0f)
            phase += QUADOSC_TWO_PI;

        float p = std::fmod(phase + phaseOffset, QUADOSC_TWO_PI);
        if (p < 0.0f)
            p += QUADOSC_TWO_PI;

        // Lookup table interpolation: map radians → table index
        float idx = p * (QUADOSC_TABLE_SIZE / QUADOSC_TWO_PI);
        int i0 = static_cast<int>(idx);
        float interp = idx - static_cast<float>(i0);
        i0 &= QUADOSC_TABLE_SIZE - 1;
        int i1 = (i0 + 1) & (QUADOSC_TABLE_SIZE - 1);

        const float* lut = quadoscLUT();

        // I = cos(θ) = sin(θ + π/2), Q = sin(θ)
        int c0 = (i0 + QUADOSC_TABLE_SIZE / 4) & (QUADOSC_TABLE_SIZE - 1);
        int c1 = (i1 + QUADOSC_TABLE_SIZE / 4) & (QUADOSC_TABLE_SIZE - 1);
        outI = lut[c0] + interp * (lut[c1] - lut[c0]);
        outQ = lut[i0] + interp * (lut[i1] - lut[i0]);
    }
};

}  // namespace homodyne
