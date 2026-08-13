// DEMOD — Quadrature Demodulator / Detector
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "demod.hpp"

void DemodModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    homodyne::BusMessage bus = receiveBus();

    float pitch = params[CARRIER_PARAM].getValue()
                + clamp(inputs[CARRIER_CV_INPUT].getVoltage(), -10.f, 10.f);
    float carrierHz = clamp(std::pow(2.f, pitch), 22.f, 22000.f);

    float refI, refQ;
    osc.process(carrierHz / args.sampleRate, 0.f, refI, refQ);

    // Balanced modulators: X' = X·I / 5V, Y' = Y·Q / 5V (manual §23).
    // Internal oscillator is ±1 here, equivalent to the hardware's ±5 V
    // reference after the ÷5 scaling.
    float normalX = bus.has(homodyne::BusMessage::XY) ? bus.x
                  : bus.has(homodyne::BusMessage::MONITOR) ? bus.monitor : 0.f;
    float normalY = bus.has(homodyne::BusMessage::XY) ? bus.y : normalX;
    float x = clamp(inputs[X_INPUT].isConnected()
                  ? inputs[X_INPUT].getVoltage() : normalX, -10.f, 10.f);
    float y = clamp(inputs[Y_INPUT].isConnected()
                  ? inputs[Y_INPUT].getVoltage() : normalY, -10.f, 10.f);
    float normalI = bus.has(homodyne::BusMessage::REFERENCE) ? bus.i : refI * 5.f;
    float normalQ = bus.has(homodyne::BusMessage::REFERENCE) ? bus.q : refQ * 5.f;
    float i = inputs[I_INPUT].isConnected()
            ? clamp(inputs[I_INPUT].getVoltage(), -10.f, 10.f) / 5.f : normalI / 5.f;
    float q = inputs[Q_INPUT].isConnected()
            ? clamp(inputs[Q_INPUT].getVoltage(), -10.f, 10.f) / 5.f : normalQ / 5.f;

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
    bus.setDetector(xp, yp);
    sendBus(bus);
    bool xyNormal = !inputs[X_INPUT].isConnected() &&
                    (bus.has(homodyne::BusMessage::XY) ||
                     bus.has(homodyne::BusMessage::MONITOR));
    bool iqNormal = !inputs[I_INPUT].isConnected() &&
                    bus.has(homodyne::BusMessage::REFERENCE);
    setBipolarActivity(BUS_XY_LIGHT_RED, normalX, xyNormal, args.sampleTime);
    setBipolarActivity(BUS_IQ_LIGHT_RED, normalI, iqNormal, args.sampleTime);
    setBipolarActivity(BUS_OUT_LIGHT_RED, xp, busOutputConnected(), args.sampleTime);
}

Model* modelDemod = createModel<DemodModule, DemodWidget>("Demod");
