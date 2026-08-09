// BANDF — Variable Bandwidth Filter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/vbf.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct BandfModule : Module {
    enum ParamId {
        CENTRE_PARAM,
        WIDTH_PARAM,
        RES_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        AUDIO_INPUT,
        CENTRE_CV_INPUT,
        WIDTH_CV_INPUT,
        RES_CV_INPUT,
        PING_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        OUT_OUTPUT,
        OUTPUTS_LEN
    };

    homodyne::VBF vbf;
    dsp::SchmittTrigger pingTrigger;
    float pingEnv = 0.f;

    BandfModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, 0);
        // Centre stored as log2(Hz): 22 Hz – 22 kHz, like the hardware; CV is 1V/oct
        configParam(CENTRE_PARAM, 4.4594f, 14.4253f, 9.9658f, "Centre frequency", " Hz", 2.f);
        configParam(WIDTH_PARAM, 0.f, 10.f, 5.f, "Width", " oct");
        configParam(RES_PARAM,   0.f,  1.f, 0.f, "Resonance", "%", 0.f, 100.f);
        configInput(AUDIO_INPUT,     "Audio");
        configInput(CENTRE_CV_INPUT, "Centre CV (1V/oct)");
        configInput(WIDTH_CV_INPUT,  "Width CV (1V/oct)");
        configInput(RES_CV_INPUT,    "Resonance CV (+5V = max)");
        configInput(PING_INPUT,      "Ping (trigger, rising edge > 3V strikes the filter)");
        configOutput(OUT_OUTPUT, "Audio");
    }

    void onReset() override {
        vbf.reset();
        pingEnv = 0.f;
    }

    void process(const ProcessArgs& args) override;
};

struct BandfWidget : ModuleWidget {
    BandfWidget(engine::Module* module) {
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Bandf-light.svg"),
            asset::plugin(pluginInstance, "res/Bandf.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, 25.4f, 5.6f, "Bandf");
        homodyne::addSubtitle(this, 25.4f, 10.2f, "VARIABLE BANDWIDTH FILTER");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(15.24, 27.20f)), module, BandfModule::CENTRE_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(35.56, 27.20f)), module, BandfModule::WIDTH_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(25.40, 38.20f)), module, BandfModule::RES_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, 15.24f, 32.7f, "CENTRE");
        homodyne::addKnobLabel(this, 35.56f, 32.7f, "WIDTH");
        homodyne::addKnobLabel(this, 25.40f, 42.9f, "RES");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(12.7, 58.2f)), module, BandfModule::CENTRE_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(25.4, 58.2f)), module, BandfModule::WIDTH_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(38.1, 58.2f)), module, BandfModule::RES_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 51.7f, "CV");
        homodyne::addCvLabel(this, 12.7f, 62.7f, "CNTR");
        homodyne::addCvLabel(this, 25.4f, 62.7f, "WIDTH");
        homodyne::addCvLabel(this, 38.1f, 62.7f, "RES");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(12.7, 74.2f)), module, BandfModule::AUDIO_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(25.4, 74.2f)), module, BandfModule::PING_INPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(38.1, 74.2f)), module, BandfModule::OUT_OUTPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 66.2f, "I / O");
        homodyne::addIoLabel(this, 12.7f, 78.7f, "IN");
        homodyne::addIoLabel(this, 25.4f, 78.7f, "PING");
        homodyne::addIoLabel(this, 38.1f, 78.7f, "OUT");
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
