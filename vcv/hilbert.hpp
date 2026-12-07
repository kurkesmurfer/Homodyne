// HILBERT — Wideband 90° Phase Splitter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/hilbert.hpp"
#include "homodyne_bus.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct HilbertModule : homodyne::HomodyneModule {
    enum ParamId {
        CUTOFF_PARAM,
        RESONANCE_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        AUDIO_INPUT,
        CUTOFF_CV_INPUT,
        RESONANCE_CV_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        OUTPUT_0,
        OUTPUT_90,
        OUTPUTS_LEN
    };
    enum LightId {
        BUS_IN_LIGHT_RED,
        BUS_IN_LIGHT_BLUE,
        BUS_X_LIGHT_RED,
        BUS_X_LIGHT_BLUE,
        BUS_Y_LIGHT_RED,
        BUS_Y_LIGHT_BLUE,
        LIGHTS_LEN
    };

    homodyne::Hilbert hilbert;

    HilbertModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        // Center frequency stored as log2(Hz): 20 Hz – 20 kHz; CV is 1V/oct
        configParam(CUTOFF_PARAM, 4.3219f, 14.2877f, 9.9658f, "Center frequency", " Hz", 2.f);
        configParam(RESONANCE_PARAM,  0.5f,     1.f,    0.7f, "Spread");
        configInput(AUDIO_INPUT,          "Audio (normalled from BANDF monitor bus)");
        configInput(CUTOFF_CV_INPUT,      "Frequency CV");
        configInput(RESONANCE_CV_INPUT,   "Spread CV");
        configOutput(OUTPUT_0,  "0° (in-phase)");
        configOutput(OUTPUT_90, "90° (quadrature)");
        configLight(BUS_IN_LIGHT_RED, "Monitor normal input activity");
        configLight(BUS_X_LIGHT_RED, "0° X normal activity");
        configLight(BUS_Y_LIGHT_RED, "90° Y normal activity");
    }

    void process(const ProcessArgs& args) override;
};

struct HilbertWidget : ModuleWidget {
    HilbertWidget(engine::Module* module) {
#ifdef METAMODULE
        const float xLeft = 15.24f, xMid = 25.40f, xRight = 35.56f;
        const float yCv = 58.2f, yAudio = 72.2f, yOut = 81.7f, yNormal = 104.2f;
#else
        const float panelW = 40.64f;
        const float xLeft = 11.5f, xMid = 20.32f, xRight = 29.14f;
        const float yCv = homodyne::grid::SECONDARY_Y;
        const float yAudio = homodyne::grid::TERTIARY_Y;
        const float yOut = homodyne::grid::IO_Y;
        const float yNormal = homodyne::grid::NORMAL_Y;
#endif
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Hilbert-light.svg"),
            asset::plugin(pluginInstance, "res/Hilbert.svg")));

#ifndef METAMODULE
        homodyne::addHeaderLockup(this, panelW, "Hilbert", 16.2f);
        homodyne::addSubtitle(this, panelW * 0.5f, 10.2f, "90\xC2\xB0 PHASE SPLITTER");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xLeft, 27.20f)), module, HilbertModule::CUTOFF_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xRight, 27.20f)), module, HilbertModule::RESONANCE_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, xLeft, 32.7f, "CENTER");
        homodyne::addKnobLabel(this, xRight, 32.7f, "SPREAD");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xLeft, yCv)), module, HilbertModule::CUTOFF_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xRight, yCv)), module, HilbertModule::RESONANCE_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, 38.1f, "CV");
        homodyne::addCvLabel(this, xLeft, homodyne::grid::SECONDARY_LABEL_Y, "CENTER");
        homodyne::addCvLabel(this, xRight, homodyne::grid::SECONDARY_LABEL_Y, "SPREAD");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(xMid, yAudio)), module, HilbertModule::AUDIO_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, homodyne::grid::TERTIARY_HEADING_Y, "I / O");
        homodyne::addIoLabel(this, xMid, homodyne::grid::TERTIARY_LABEL_Y, "AUDIO");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(xLeft, yOut)), module, HilbertModule::OUTPUT_0));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(xRight, yOut)), module, HilbertModule::OUTPUT_90));
#ifndef METAMODULE
        homodyne::addIoLabel(this, xLeft, homodyne::grid::IO_LABEL_Y, "0\xC2\xB0");
        homodyne::addIoLabel(this, xRight, homodyne::grid::IO_LABEL_Y, "90\xC2\xB0");
        homodyne::addNormalHeading(this, xMid, homodyne::grid::NORMAL_HEADING_Y);
        homodyne::addNormalLabel(this, 5.8f, 111.7f, "MON");
        homodyne::addNormalLabel(this, 34.4f, 111.7f, "X/Y >");
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(11.2f, yNormal)), module, HilbertModule::BUS_IN_LIGHT_RED));
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(24.2f, yNormal)), module, HilbertModule::BUS_X_LIGHT_RED));
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(29.3f, yNormal)), module, HilbertModule::BUS_Y_LIGHT_RED));
        homodyne::addManufacturerWordmark(this, panelW);
#endif
    }

#ifndef METAMODULE
    void appendContextMenu(Menu* menu) override {
        menu->addChild(new MenuSeparator);
        homodyne::appendPanelThemeMenu(menu);
    }
#endif
};
