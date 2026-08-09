// VBF — Variable Bandwidth Filter (Homodyne 4 input filter topology)
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <cmath>
#include "svf.hpp"

namespace homodyne {

// One-pole TPT (topology-preserving transform) section.
struct OnePole {
    float state = 0.0f;
    float G = 0.0f;     // g / (1 + g)

    inline void reset() { state = 0.0f; }

    inline void setCoeff(float sampleRate, float fc) {
        float norm = fc / sampleRate;
        norm = norm < 1e-5f ? 1e-5f : (norm > 0.49f ? 0.49f : norm);
        float g = std::tan(PI_F * norm);
        G = g / (1.0f + g);
    }

    inline float processLP(float x) {
        float v = (x - state) * G;
        float y = v + state;
        state = y + v;
        return y;
    }

    inline float processHP(float x) { return x - processLP(x); }
};

// Variable bandwidth filter: one-pole highpass and one-pole lowpass whose
// corners spread ±width/2 octaves around the centre frequency.
//   width → 0:  poles overlap — standard 2-pole bandpass, −6 dB at centre
//   width → max: unity gain at centre, band edges at the corners
// Resonance is positive feedback around the cascade, routed through a
// bandpass tuned to the centre frequency — required to make the resonant
// peak (and self-oscillation) sit *at centre*: the wide passband itself has
// ~0° phase across its whole plateau, so an unselective loop would
// oscillate at an arbitrary frequency. With enough width and resonance the
// loop gain exceeds 1 and the filter self-oscillates at centre; the tanh
// limiter settles the amplitude near ±5 V. Resonance weakens as width
// narrows (cascade gain drops to 0.5), matching the hardware.
struct VBF {
    OnePole hp, lp;
    OnePole resHp, resLp;   // Centre-tuned bandpass in the feedback path
    float fb = 0.0f, fbPrev = 0.0f;
    float invLeadMag = 1.0f;    // Normalizes lead-compensator gain at centre

    inline void reset() {
        hp.reset();
        lp.reset();
        resHp.reset();
        resLp.reset();
        fb = 0.0f;
        fbPrev = 0.0f;
    }

    inline void setCoeff(float sampleRate, float centreHz, float widthOct) {
        float half = 0.5f * widthOct;
        hp.setCoeff(sampleRate, centreHz * std::pow(2.0f, -half));
        lp.setCoeff(sampleRate, centreHz * std::pow(2.0f, half));
        resHp.setCoeff(sampleRate, centreHz);
        resLp.setCoeff(sampleRate, centreHz);
        // |2 − e^(−jω)| at the centre frequency: the lead compensator's
        // magnitude, > 1 at high ω, which would otherwise raise loop gain.
        float w = 2.0f * PI_F * centreHz / sampleRate;
        invLeadMag = 1.0f / std::sqrt(5.0f - 4.0f * std::cos(w));
    }

    // resonance in [0, 1]. Loop gain = 2.6·res · 0.5 (feedback BP at centre)
    // · cascade gain (0.5 narrow … 1.0 wide): self-oscillation onset ≈ 0.77
    // resonance at full width; a narrow filter never quite reaches it.
    inline float process(float input, float resonance) {
        // First-order lead (2·fb − fbPrev) compensates the one-sample loop
        // delay, which otherwise detunes self-oscillation flat of centre.
        float x = input + 2.6f * resonance * invLeadMag * (2.0f * fb - fbPrev);
        float y = lp.processLP(hp.processHP(x));
        float r = resLp.processLP(resHp.processHP(y));
        fbPrev = fb;
        fb = 2.5f * std::tanh(r * 0.4f);
        return y;
    }
};

}  // namespace homodyne
