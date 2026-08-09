// POLAR — Polar Computer (I/Q to magnitude and phase)
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "polar.hpp"

static constexpr float PI_F = 3.14159265358979f;

void PolarModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    float I = clamp(inputs[I_INPUT].getVoltage(), -10.f, 10.f);
    float Q = clamp(inputs[Q_INPUT].getVoltage(), -10.f, 10.f);

    float mag, phase;
    polar.process(I, Q, mag, phase);

    outputs[MAG_OUTPUT].setVoltage(std::max(0.f, mag));
    // Hardware scaling: 18°/V, full 360° over ±10 V (manual §29)
    outputs[PHASE_OUTPUT].setVoltage(phase * (10.f / PI_F));
}

Model* modelPolar = createModel<PolarModule, PolarWidget>("Polar");
