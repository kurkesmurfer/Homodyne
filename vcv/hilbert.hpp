// HILBERT — Wideband 90° Phase Splitter
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/hilbert.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct HilbertModule : Module {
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

    homodyne::Hilbert hilbert;

    HilbertModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, 0);
        // Center frequency stored as log2(Hz): 20 Hz – 20 kHz; CV is 1V/oct
        configParam(CUTOFF_PARAM, 4.3219f, 14.2877f, 9.9658f, "Center frequency", " Hz", 2.f);
        configParam(RESONANCE_PARAM,  0.5f,     1.f,    0.7f, "Spread");
        configInput(AUDIO_INPUT,          "Audio");
        configInput(CUTOFF_CV_INPUT,      "Frequency CV");
        configInput(RESONANCE_CV_INPUT,   "Spread CV");
        configOutput(OUTPUT_0,  "0° (in-phase)");
        configOutput(OUTPUT_90, "90° (quadrature)");
    }

    void process(const ProcessArgs& args) override;
};

struct HilbertWidget : ModuleWidget {
    HilbertWidget(engine::Module* module) {
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Hilbert-light.svg"),
            asset::plugin(pluginInstance, "res/Hilbert.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, 25.4f, 5.6f, "Hilbert");
        homodyne::addSubtitle(this, 25.4f, 10.2f, "90\xC2\xB0 PHASE SPLITTER");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(15.24, 27.20f)), module, HilbertModule::CUTOFF_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(35.56, 27.20f)), module, HilbertModule::RESONANCE_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, 15.24f, 32.7f, "CENTER");
        homodyne::addKnobLabel(this, 35.56f, 32.7f, "SPREAD");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(15.24, 58.2f)), module, HilbertModule::CUTOFF_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(35.56, 58.2f)), module, HilbertModule::RESONANCE_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 51.7f, "CV");
        homodyne::addCvLabel(this, 15.24f, 62.7f, "CENTER");
        homodyne::addCvLabel(this, 35.56f, 62.7f, "SPREAD");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(25.40, 72.2f)), module, HilbertModule::AUDIO_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 66.2f, "I / O");
        homodyne::addIoLabel(this, 25.40f, 76.7f, "AUDIO");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(15.24, 81.7f)), module, HilbertModule::OUTPUT_0));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(35.56, 81.7f)), module, HilbertModule::OUTPUT_90));
#ifndef METAMODULE
        homodyne::addIoLabel(this, 15.24f, 86.2f, "0\xC2\xB0");
        homodyne::addIoLabel(this, 35.56f, 86.2f, "90\xC2\xB0");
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
