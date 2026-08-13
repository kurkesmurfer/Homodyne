// AMP — Input Amplifier
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"
#include "amp.hpp"

// Preamp range switch positions: Off, -20, -10, 0, +10, +20, +30 dB
static const float preampGain[7] = {0.f, 0.1f, 0.31623f, 1.f, 3.1623f, 10.f, 31.623f};

void AmpModule::process(const ProcessArgs& args) {
    homodyneFlushDenormals();

    homodyne::BusMessage bus = receiveBus();

    if (args.sampleRate != lastSampleRate) {
        lastSampleRate = args.sampleRate;
        acCouple.setCoeff(args.sampleRate, 16.f);
    }

    // Differential input: IN+ minus IN-
    float in = inputs[IN_POS_INPUT].getVoltage() - inputs[IN_NEG_INPUT].getVoltage();

    if (params[COUPLE_PARAM].getValue() > 0.5f)
        in = acCouple.processHP(in);

    int step = clamp((int)std::round(params[PREAMP_PARAM].getValue()), 0, 6);
    float preampOut = in * preampGain[step];

    // Gain VCA: knob 0..+60 dB, CV at up to 12 dB/V, total clamped to
    // -20..+100 dB as on the hardware
    float db = params[GAIN_PARAM].getValue()
             + params[GAIN_MOD_PARAM].getValue() * 12.f
               * clamp(inputs[GAIN_CV_INPUT].getVoltage(), -10.f, 10.f);
    db = clamp(db, -20.f, 100.f);
    float filterGain = std::pow(10.f, db / 20.f);
    float x = preampOut * filterGain;

    // Soft saturation toward the +-10 V rails; overdrive is a feature
    float y = 10.f * std::tanh(0.1f * x);
    outputs[OUT_OUTPUT].setVoltage(y);

    // Collide places the gain VCA after its variable-bandwidth filter. AMP
    // remains a complete standalone amplifier at its panel output, while the
    // bus carries the preamp signal and filter-gain setting separately so an
    // adjacent BANDF can reproduce the hardware signal order.
    bus.setPreamp(preampOut, filterGain);
    sendBus(bus);
    setBipolarActivity(BUS_OUT_LIGHT_RED, preampOut,
                       busOutputConnected(), args.sampleTime);

    // Level/overload indicator: green tracks level, red latches briefly on clip
    lights[LEVEL_LIGHT_GREEN].setBrightnessSmooth(std::fabs(y) * 0.1f, args.sampleTime);
    lights[LEVEL_LIGHT_RED].setBrightnessSmooth(std::fabs(x) > 9.f ? 1.f : 0.f, args.sampleTime);
}

Model* modelAmp = createModel<AmpModule, AmpWidget>("Amp");
