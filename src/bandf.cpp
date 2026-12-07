// BANDF — Variable Bandwidth Filter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "bandf.hpp"

void BandfModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    homodyne::BusMessage bus = receiveBus();

    float pitch = params[CENTRE_PARAM].getValue()
                + clamp(inputs[CENTRE_CV_INPUT].getVoltage(), -10.f, 10.f);
    float centreHz = clamp(std::pow(2.f, pitch), 22.f, 22000.f);

    float width = clamp(params[WIDTH_PARAM].getValue()
                      + clamp(inputs[WIDTH_CV_INPUT].getVoltage(), -10.f, 10.f), 0.f, 10.f);

    float res = clamp(params[RES_PARAM].getValue()
                    + clamp(inputs[RES_CV_INPUT].getVoltage(), 0.f, 5.f) / 5.f, 0.f, 1.f);

    float normalAudio = bus.has(homodyne::BusMessage::MONITOR) ? bus.monitor : 0.f;
    bool usingNormal = !inputs[AUDIO_INPUT].isConnected() &&
                       bus.has(homodyne::BusMessage::MONITOR);
    float audioIn = clamp(inputs[AUDIO_INPUT].isConnected()
                        ? inputs[AUDIO_INPUT].getVoltage() : normalAudio,
                        -10.f, 10.f);

    // Ping: rising edge > 3V strikes the filter with a ~1 ms decaying burst
    // so the resonant filter rings at its centre frequency (manual §13)
    if (pingTrigger.process(inputs[PING_INPUT].getVoltage(), 0.1f, 3.f))
        pingEnv = 10.f;
    audioIn += pingEnv;
    pingEnv *= std::exp(-1.f / (0.001f * args.sampleRate));

    vbf.setCoeff(args.sampleRate, centreHz, width);
    float out = vbf.process(audioIn, res);
    // AMP owns Collide's FILTER GAIN controls, but the VCA is physically after
    // the filter. Apply it here only for the normalled bus path; a cable in
    // BANDF AUDIO makes BANDF independent, as expected from a switched jack.
    if (!inputs[AUDIO_INPUT].isConnected() && bus.has(homodyne::BusMessage::POST_GAIN))
        out = 10.f * std::tanh(0.1f * out * bus.postGain);
    outputs[OUT_OUTPUT].setVoltage(out);
    bus.setMonitor(out);
    sendBus(bus);
    setBipolarActivity(BUS_IN_LIGHT_RED, normalAudio, usingNormal, args.sampleTime);
    setBipolarActivity(BUS_OUT_LIGHT_RED, out, busOutputConnected(), args.sampleTime);
}

Model* modelBandf = createModel<BandfModule, BandfWidget>("Bandf");
