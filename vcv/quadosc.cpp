// QUADOSC — Through-Zero Quadrature Oscillator
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "quadosc.hpp"

static constexpr float PI_F = 3.14159265358979f;
static constexpr float C4_HZ = 261.6256f;

void QuadoscModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    homodyne::BusMessage bus = receiveBus();

    float pitch = params[FREQ_PARAM].getValue()
                + clamp(inputs[FREQ_CV_INPUT].getVoltage(), -10.f, 10.f);

    bool audio = params[RANGE_PARAM].getValue() > 0.5f;
    // Low range: knob shifted down 10 octaves (centred ≈ 1 Hz), hardware
    // span 2.8 mHz – 180 Hz; audio range 22 Hz – 22 kHz
    float fExp = audio
        ? clamp(std::pow(2.f, pitch), 22.f, 22000.f)
        : clamp(std::pow(2.f, pitch - 10.f), 0.0028f, 180.f);

    // Symmetry sets the TZFM operating point: the oscillator runs at
    // fExp·(symmetry + depth·cv/5V) and passes through zero when the sum
    // goes negative (manual §19-20)
    float tz = params[TZFM_PARAM].getValue()
             * clamp(inputs[TZFM_INPUT].getVoltage(), -10.f, 10.f) / 5.f;
    float fMax = audio ? 22000.f : 180.f;
    float fEff = clamp(fExp * (params[SYMM_PARAM].getValue() + tz), -fMax, fMax);

    float pv = clamp(params[PHASE_PARAM].getValue()
                   + inputs[PHASE_CV_INPUT].getVoltage(), -10.f, 10.f);
    float phaseOffset = PI_F * (pv / 10.f);

    float I, Q;
    osc.process(fEff / args.sampleRate, phaseOffset, I, Q);

    float iVoltage = I * 5.f;
    float qVoltage = Q * 5.f;
    outputs[I_OUTPUT].setVoltage(iVoltage);
    outputs[Q_OUTPUT].setVoltage(qVoltage);

    // Pitch of the effective frequency as 1V/oct (C4 = 0 V), for tracking
    // patches (BANDF CENTRE CV). Floors at -10 V when stopped.
    float mag = std::fabs(fEff);
    float pitchOut = mag > 1e-6f ? std::log2(mag / C4_HZ) : -10.f;
    float pitchVoltage = clamp(pitchOut, -10.f, 10.f);
    outputs[PITCH_OUTPUT].setVoltage(pitchVoltage);
    bus.setReference(iVoltage, qVoltage, pitchVoltage);
    sendBus(bus);
    bool linked = busOutputConnected();
    setBipolarActivity(BUS_I_LIGHT_RED, iVoltage, linked, args.sampleTime);
    setBipolarActivity(BUS_Q_LIGHT_RED, qVoltage, linked, args.sampleTime);
}

Model* modelQuadosc = createModel<QuadoscModule, QuadoscWidget>("Quadosc");
