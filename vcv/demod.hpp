// DEMOD — Quadrature Demodulator / Detector
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/quadosc.hpp"
#include "../dsp/svf.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct DemodModule : Module {
    enum ParamId {
        CARRIER_PARAM,
        TC_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        X_INPUT,
        Y_INPUT,        // Normalled to X (hardware "X=Y" switch position)
        I_INPUT,        // Normalled to internal oscillator I
        Q_INPUT,        // Normalled to internal oscillator Q
        CARRIER_CV_INPUT,
        TC_CV_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        X_OUTPUT,       // X' = X·I / 5V, post time-constant filter
        Y_OUTPUT,       // Y' = Y·Q / 5V, post time-constant filter
        DIFF_OUTPUT,    // X' − Y'  (frequency shifter: down)
        SUM_OUTPUT,     // X' + Y'  (frequency shifter: up)
        OUTPUTS_LEN
    };

    homodyne::QUADOSC osc;
    homodyne::SVF lowpassX;
    homodyne::SVF lowpassY;

    DemodModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, 0);
        // Both stored as log2(Hz): 22 Hz – 22 kHz, CV at 1V/oct
        configParam(CARRIER_PARAM, 4.4594f, 14.4253f, 9.9658f, "Carrier frequency", " Hz", 2.f);
        configParam(TC_PARAM, 4.4594f, 14.4253f, 14.4253f, "Time constant", " Hz", 2.f);
        configInput(X_INPUT, "X (signal)");
        configInput(Y_INPUT, "Y (signal, normalled to X)");
        configInput(I_INPUT, "I reference (normalled to internal oscillator)");
        configInput(Q_INPUT, "Q reference (normalled to internal oscillator)");
        configInput(CARRIER_CV_INPUT, "Carrier CV (1V/oct)");
        configInput(TC_CV_INPUT, "Time constant CV (1V/oct)");
        configOutput(X_OUTPUT, "X′ (X·I)");
        configOutput(Y_OUTPUT, "Y′ (Y·Q)");
        configOutput(DIFF_OUTPUT, "X′ − Y′ (shift down)");
        configOutput(SUM_OUTPUT, "X′ + Y′ (shift up)");
    }

    void onReset() override {
        osc.reset();
        lowpassX.reset();
        lowpassY.reset();
    }

    void process(const ProcessArgs& args) override;
};

struct DemodWidget : ModuleWidget {
    DemodWidget(engine::Module* module) {
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Demod-light.svg"),
            asset::plugin(pluginInstance, "res/Demod.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, 25.4f, 5.6f, "Demod");
        homodyne::addSubtitle(this, 25.4f, 10.2f, "QUADRATURE DEMODULATOR");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(15.24, 27.20f)), module, DemodModule::CARRIER_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(35.56, 27.20f)), module, DemodModule::TC_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, 15.24f, 32.7f, "CARRIER");
        homodyne::addKnobLabel(this, 35.56f, 32.7f, "TIME CONST");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(15.24, 50.2f)), module, DemodModule::CARRIER_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(35.56, 50.2f)), module, DemodModule::TC_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 43.7f, "CV");
        homodyne::addCvLabel(this, 15.24f, 54.7f, "CARRIER");
        homodyne::addCvLabel(this, 35.56f, 54.7f, "TC");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(8.89, 68.2f)),  module, DemodModule::X_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(19.90, 68.2f)), module, DemodModule::Y_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(30.90, 68.2f)), module, DemodModule::I_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(41.91, 68.2f)), module, DemodModule::Q_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 61.2f, "I / O");
        homodyne::addIoLabel(this, 8.89f,  72.7f, "X");
        homodyne::addIoLabel(this, 19.90f, 72.7f, "Y");
        homodyne::addIoLabel(this, 30.90f, 72.7f, "I");
        homodyne::addIoLabel(this, 41.91f, 72.7f, "Q");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(8.89, 82.7f)),  module, DemodModule::X_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(19.90, 82.7f)), module, DemodModule::Y_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(30.90, 82.7f)), module, DemodModule::DIFF_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(41.91, 82.7f)), module, DemodModule::SUM_OUTPUT));
#ifndef METAMODULE
        homodyne::addIoLabel(this, 8.89f,  87.2f, "X\xE2\x80\xB2");
        homodyne::addIoLabel(this, 19.90f, 87.2f, "Y\xE2\x80\xB2");
        homodyne::addIoLabel(this, 30.90f, 87.2f, "\xE2\x88\x92");
        homodyne::addIoLabel(this, 41.91f, 87.2f, "+");
        addChild(new homodyne::CornerMark(50.8f, 128.5f, 0.70f, 3.21f, 4.f));
#endif
    }

#ifndef METAMODULE
    void appendContextMenu(Menu* menu) override {
        menu->addChild(new MenuSeparator);
        homodyne::appendPanelThemeMenu(menu);
    }
#endif
};
