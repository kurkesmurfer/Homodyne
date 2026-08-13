// BANDF — Variable Bandwidth Filter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/vbf.hpp"
#include "homodyne_bus.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct BandfModule : homodyne::HomodyneModule {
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
    enum LightId {
        BUS_IN_LIGHT_RED,
        BUS_IN_LIGHT_BLUE,
        BUS_OUT_LIGHT_RED,
        BUS_OUT_LIGHT_BLUE,
        LIGHTS_LEN
    };

    homodyne::VBF vbf;
    dsp::SchmittTrigger pingTrigger;
    float pingEnv = 0.f;

    BandfModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        // Centre stored as log2(Hz): 22 Hz – 22 kHz, like the hardware; CV is 1V/oct
        configParam(CENTRE_PARAM, 4.4594f, 14.4253f, 9.9658f, "Centre frequency", " Hz", 2.f);
        configParam(WIDTH_PARAM, 0.f, 10.f, 5.f, "Width", " oct");
        configParam(RES_PARAM,   0.f,  1.f, 0.f, "Resonance", "%", 0.f, 100.f);
        configInput(AUDIO_INPUT,     "Audio (normalled from AMP through Homodyne bus)");
        configInput(CENTRE_CV_INPUT, "Centre CV (1V/oct)");
        configInput(WIDTH_CV_INPUT,  "Width CV (1V/oct)");
        configInput(RES_CV_INPUT,    "Resonance CV (+5V = max)");
        configInput(PING_INPUT,      "Ping (trigger, rising edge > 3V strikes the filter)");
        configOutput(OUT_OUTPUT, "Audio");
        configLight(BUS_IN_LIGHT_RED, "AMP normal input activity");
        configLight(BUS_OUT_LIGHT_RED, "Monitor normal output activity");
    }

    void onReset() override {
        vbf.reset();
        pingEnv = 0.f;
    }

    void process(const ProcessArgs& args) override;
};

struct BandfWidget : ModuleWidget {
    BandfWidget(engine::Module* module) {
#ifdef METAMODULE
        const float xLeft = 15.24f, xMid = 25.40f, xRight = 35.56f;
        const float xIoLeft = 12.7f, xIoRight = 38.1f;
        const float yCv = 58.2f, yIo = 74.2f;
#else
        const float panelW = 40.64f;
        const float xLeft = 11.5f, xMid = 20.32f, xRight = 29.14f;
        const float xIoLeft = 7.2f, xIoRight = 33.44f;
        const float yCv = 68.2f, yIo = 82.7f;
#endif
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Bandf-light.svg"),
            asset::plugin(pluginInstance, "res/Bandf.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, panelW * 0.5f, 5.6f, "Bandf");
        homodyne::addSubtitle(this, panelW * 0.5f, 10.2f, "VARIABLE BANDWIDTH FILTER");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xLeft, 27.20f)), module, BandfModule::CENTRE_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xRight, 27.20f)), module, BandfModule::WIDTH_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(xMid, 38.20f)), module, BandfModule::RES_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, xLeft, 32.7f, "CENTRE");
        homodyne::addKnobLabel(this, xRight, 32.7f, "WIDTH");
        homodyne::addKnobLabel(this, xMid, 42.9f, "RES");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xIoLeft, yCv)), module, BandfModule::CENTRE_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xMid, yCv)), module, BandfModule::WIDTH_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xIoRight, yCv)), module, BandfModule::RES_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, 61.7f, "CV");
        homodyne::addCvLabel(this, xIoLeft, 72.7f, "CNTR");
        homodyne::addCvLabel(this, xMid, 72.7f, "WIDTH");
        homodyne::addCvLabel(this, xIoRight, 72.7f, "RES");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(xIoLeft, yIo)), module, BandfModule::AUDIO_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xMid, yIo)), module, BandfModule::PING_INPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(xIoRight, yIo)), module, BandfModule::OUT_OUTPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, 76.2f, "I / O");
        homodyne::addIoLabel(this, xIoLeft, 87.2f, "IN");
        homodyne::addIoLabel(this, xMid, 87.2f, "PING");
        homodyne::addIoLabel(this, xIoRight, 87.2f, "OUT");
        homodyne::addNormalHeading(this, xMid, 96.8f);
        homodyne::addNormalLabel(this, 6.6f, 104.7f, "AMP");
        homodyne::addNormalLabel(this, 34.1f, 104.7f, "MON >");
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(13.2f, 104.2f)), module, BandfModule::BUS_IN_LIGHT_RED));
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(27.2f, 104.2f)), module, BandfModule::BUS_OUT_LIGHT_RED));
        addChild(new homodyne::CornerMark(panelW, 128.5f, 0.70f, 3.21f, 4.f));
#endif
    }

#ifndef METAMODULE
    void appendContextMenu(Menu* menu) override {
        menu->addChild(new MenuSeparator);
        homodyne::appendPanelThemeMenu(menu);
    }
#endif
};
