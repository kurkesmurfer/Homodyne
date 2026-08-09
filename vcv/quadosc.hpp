// QUADOSC — Through-Zero Quadrature Oscillator
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/quadosc.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct QuadoscModule : Module {
    enum ParamId {
        FREQ_PARAM,
        PHASE_PARAM,
        SYMM_PARAM,
        TZFM_PARAM,
        RANGE_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        FREQ_CV_INPUT,
        PHASE_CV_INPUT,
        TZFM_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        I_OUTPUT,
        Q_OUTPUT,
        PITCH_OUTPUT,
        OUTPUTS_LEN
    };

    homodyne::QUADOSC osc;

    QuadoscModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, 0);
        // Frequency stored as log2(Hz), audio range 22 Hz – 22 kHz, default C4;
        // CV is 1V/oct. In low range the same knob is shifted down 10 octaves
        // (centred ≈ 1 Hz, as on the hardware).
        configParam(FREQ_PARAM, 4.4594f, 14.4253f, 8.0313f, "Frequency", " Hz", 2.f);
        configParam(PHASE_PARAM, -10.f, 10.f, 0.f, "Phase offset", " V");
        // Symmetry scales the base frequency: +1 normal, 0 stopped, -1 reversed
        // (the through-zero operating point, manual §19)
        configParam(SYMM_PARAM, -1.f, 1.f, 1.f, "Symmetry", "%", 0.f, 100.f);
        configParam(TZFM_PARAM, -1.f, 1.f, 0.f, "TZFM depth", "%", 0.f, 100.f);
        configSwitch(RANGE_PARAM, 0.f, 1.f, 1.f, "Frequency range", {"Low (VCLFO)", "Audio (VCO)"});
        configInput(FREQ_CV_INPUT,  "Frequency CV (1V/oct)");
        configInput(PHASE_CV_INPUT, "Phase CV");
        configInput(TZFM_INPUT, "Through-zero linear FM");
        configOutput(I_OUTPUT, "I (cosine)");
        configOutput(Q_OUTPUT, "Q (sine)");
        configOutput(PITCH_OUTPUT, "Pitch (1V/oct, C4 = 0 V) — patch to BANDF CENTRE CV to track");
    }

    void onReset() override { osc.reset(); }

    void process(const ProcessArgs& args) override;
};

struct QuadoscWidget : ModuleWidget {
    QuadoscWidget(engine::Module* module) {
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Quadosc-light.svg"),
            asset::plugin(pluginInstance, "res/Quadosc.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, 20.32f, 5.6f, "Quadosc");
        homodyne::addSubtitle(this, 20.32f, 10.2f, "QUADRATURE OSCILLATOR");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(12.19, 27.2f)), module, QuadoscModule::FREQ_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(28.45, 27.2f)), module, QuadoscModule::PHASE_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, 12.19f, 32.7f, "FREQ");
        homodyne::addKnobLabel(this, 28.45f, 32.7f, "PHASE");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(8.13, 40.2f)), module, QuadoscModule::SYMM_PARAM));
        addParam(createParamCentered<CKSS>(mm2px(Vec(20.32, 40.2f)), module, QuadoscModule::RANGE_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(32.51, 40.2f)), module, QuadoscModule::TZFM_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, 8.13f, 44.9f, "SYMM");
        homodyne::addKnobLabel(this, 20.32f, 44.9f, "LOW/AUD");
        homodyne::addKnobLabel(this, 32.51f, 44.9f, "TZFM");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(8.13, 57.2f)), module, QuadoscModule::FREQ_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(20.32, 57.2f)), module, QuadoscModule::PHASE_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(32.51, 57.2f)), module, QuadoscModule::TZFM_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 20.32f, 51.0f, "CV");
        homodyne::addCvLabel(this, 8.13f,  61.7f, "V/OCT");
        homodyne::addCvLabel(this, 20.32f, 61.7f, "PHASE");
        homodyne::addCvLabel(this, 32.51f, 61.7f, "TZFM");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(8.13, 72.7f)), module, QuadoscModule::I_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(20.32, 72.7f)), module, QuadoscModule::Q_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(32.51, 72.7f)), module, QuadoscModule::PITCH_OUTPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 20.32f, 66.5f, "I / O");
        homodyne::addIoLabel(this, 8.13f,  77.2f, "I");
        homodyne::addIoLabel(this, 20.32f, 77.2f, "Q");
        homodyne::addIoLabel(this, 32.51f, 77.2f, "PITCH");
        addChild(new homodyne::CornerMark(40.64f, 128.5f, 0.70f, 3.21f, 4.f));
#endif
    }

#ifndef METAMODULE
    void appendContextMenu(Menu* menu) override {
        menu->addChild(new MenuSeparator);
        homodyne::appendPanelThemeMenu(menu);
    }
#endif
};
