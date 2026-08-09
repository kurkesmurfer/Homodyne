// DEMOD — Quadrature Demodulator / Detector
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "demod.hpp"

void DemodModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    float pitch = params[CARRIER_PARAM].getValue()
                + clamp(inputs[CARRIER_CV_INPUT].getVoltage(), -10.f, 10.f);
    float carrierHz = clamp(std::pow(2.f, pitch), 22.f, 22000.f);

    float refI, refQ;
    osc.process(carrierHz / args.sampleRate, 0.f, refI, refQ);

    // Balanced modulators: X' = X·I / 5V, Y' = Y·Q / 5V (manual §23).
    // Internal oscillator is ±1 here, equivalent to the hardware's ±5 V
    // reference after the ÷5 scaling.
    float x = clamp(inputs[X_INPUT].getVoltage(), -10.f, 10.f);
    float y = inputs[Y_INPUT].isConnected()
            ? clamp(inputs[Y_INPUT].getVoltage(), -10.f, 10.f) : x;
    float i = inputs[I_INPUT].isConnected()
            ? clamp(inputs[I_INPUT].getVoltage(), -10.f, 10.f) / 5.f : refI;
    float q = inputs[Q_INPUT].isConnected()
            ? clamp(inputs[Q_INPUT].getVoltage(), -10.f, 10.f) / 5.f : refQ;

    float xRaw = x * i;
    float yRaw = y * q;

    // Time-constant filters: 2-pole lowpass (−12 dB/oct), one per rail
    float tcPitch = params[TC_PARAM].getValue()
                  + clamp(inputs[TC_CV_INPUT].getVoltage(), -10.f, 10.f);
    float tcHz = clamp(std::pow(2.f, tcPitch), 22.f, 22000.f);
    lowpassX.setCoeff(args.sampleRate, tcHz, 0.707f);
    lowpassY.setCoeff(args.sampleRate, tcHz, 0.707f);

    float xp = lowpassX.process(xRaw);
    float yp = lowpassY.process(yRaw);

    outputs[X_OUTPUT].setVoltage(xp);
    outputs[Y_OUTPUT].setVoltage(yp);
    outputs[DIFF_OUTPUT].setVoltage(xp - yp);
    outputs[SUM_OUTPUT].setVoltage(xp + yp);
}

Model* modelDemod = createModel<DemodModule, DemodWidget>("Demod");
