// HILBERT — Wideband 90° Phase Splitter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "hilbert.hpp"

void HilbertModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    float pitch = params[CUTOFF_PARAM].getValue()
                + clamp(inputs[CUTOFF_CV_INPUT].getVoltage(), -10.f, 10.f);
    float cutoffHz = clamp(std::pow(2.f, pitch), 20.f, 20000.f);

    float rcv = clamp(inputs[RESONANCE_CV_INPUT].getVoltage(), 0.f, 10.f);
    float spread = clamp(params[RESONANCE_PARAM].getValue() + 0.05f * rcv, 0.5f, 1.f);

    float audioIn = clamp(inputs[AUDIO_INPUT].getVoltage(), -10.f, 10.f);

    hilbert.setParams(args.sampleRate, cutoffHz, spread);

    float out0, out90;
    hilbert.process(audioIn, out0, out90);
    outputs[OUTPUT_0].setVoltage(out0);
    outputs[OUTPUT_90].setVoltage(out90);
}

Model* modelHilbert = createModel<HilbertModule, HilbertWidget>("Hilbert");
