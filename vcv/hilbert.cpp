// HILBERT — Wideband 90° Phase Splitter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "hilbert.hpp"

void HilbertModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    homodyne::BusMessage bus = receiveBus();

    float pitch = params[CUTOFF_PARAM].getValue()
                + clamp(inputs[CUTOFF_CV_INPUT].getVoltage(), -10.f, 10.f);
    float cutoffHz = clamp(std::pow(2.f, pitch), 20.f, 20000.f);

    float rcv = clamp(inputs[RESONANCE_CV_INPUT].getVoltage(), 0.f, 10.f);
    float spread = clamp(params[RESONANCE_PARAM].getValue() + 0.05f * rcv, 0.5f, 1.f);

    float normalAudio = bus.has(homodyne::BusMessage::MONITOR) ? bus.monitor : 0.f;
    float audioIn = clamp(inputs[AUDIO_INPUT].isConnected()
                        ? inputs[AUDIO_INPUT].getVoltage() : normalAudio,
                        -10.f, 10.f);

    hilbert.setParams(args.sampleRate, cutoffHz, spread);

    float out0, out90;
    hilbert.process(audioIn, out0, out90);
    outputs[OUTPUT_0].setVoltage(out0);
    outputs[OUTPUT_90].setVoltage(out90);
    bus.setXY(out0, out90);
    sendBus(bus);
    bool usingNormal = !inputs[AUDIO_INPUT].isConnected() &&
                       bus.has(homodyne::BusMessage::MONITOR);
    bool linked = busOutputConnected();
    setBipolarActivity(BUS_IN_LIGHT_RED, normalAudio, usingNormal, args.sampleTime);
    setBipolarActivity(BUS_X_LIGHT_RED, out0, linked, args.sampleTime);
    setBipolarActivity(BUS_Y_LIGHT_RED, out90, linked, args.sampleTime);
}

Model* modelHilbert = createModel<HilbertModule, HilbertWidget>("Hilbert");
