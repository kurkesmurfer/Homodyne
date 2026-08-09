// BANDF — Variable Bandwidth Filter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "bandf.hpp"

void BandfModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    float pitch = params[CENTRE_PARAM].getValue()
                + clamp(inputs[CENTRE_CV_INPUT].getVoltage(), -10.f, 10.f);
    float centreHz = clamp(std::pow(2.f, pitch), 22.f, 22000.f);

    float width = clamp(params[WIDTH_PARAM].getValue()
                      + clamp(inputs[WIDTH_CV_INPUT].getVoltage(), -10.f, 10.f), 0.f, 10.f);

    float res = clamp(params[RES_PARAM].getValue()
                    + clamp(inputs[RES_CV_INPUT].getVoltage(), 0.f, 5.f) / 5.f, 0.f, 1.f);

    float audioIn = clamp(inputs[AUDIO_INPUT].getVoltage(), -10.f, 10.f);

    // Ping: rising edge > 3V strikes the filter with a ~1 ms decaying burst
    // so the resonant filter rings at its centre frequency (manual §13)
    if (pingTrigger.process(inputs[PING_INPUT].getVoltage(), 0.1f, 3.f))
        pingEnv = 10.f;
    audioIn += pingEnv;
    pingEnv *= std::exp(-1.f / (0.001f * args.sampleRate));

    vbf.setCoeff(args.sampleRate, centreHz, width);
    outputs[OUT_OUTPUT].setVoltage(vbf.process(audioIn, res));
}

Model* modelBandf = createModel<BandfModule, BandfWidget>("Bandf");
