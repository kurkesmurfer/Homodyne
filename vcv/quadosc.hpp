// QUADOSC — Through-Zero Quadrature Oscillator
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/quadosc.hpp"
#include "homodyne_bus.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct QuadoscModule : homodyne::HomodyneModule {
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
    enum LightId {
        BUS_I_LIGHT_RED,
        BUS_I_LIGHT_BLUE,
        BUS_Q_LIGHT_RED,
        BUS_Q_LIGHT_BLUE,
        LIGHTS_LEN
    };

    homodyne::QUADOSC osc;

    QuadoscModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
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
        configLight(BUS_I_LIGHT_RED, "I normal activity");
        configLight(BUS_Q_LIGHT_RED, "Q normal activity");
    }

    void onReset() override { osc.reset(); }

    void process(const ProcessArgs& args) override;
};

struct QuadoscWidget : ModuleWidget {
    QuadoscWidget(engine::Module* module) {
#ifdef METAMODULE
        const float xLargeLeft = 12.19f, xMid = 20.32f, xLargeRight = 28.45f;
        const float xLeft = 8.13f, xRight = 32.51f;
        const float yCv = 57.2f, yIo = 72.7f;
#else
        const float panelW = 30.48f;
        const float xLargeLeft = 8.3f, xMid = 15.24f, xLargeRight = 22.18f;
        const float xLeft = 5.2f, xRight = 25.28f;
        const float yCv = 68.2f, yIo = 82.7f;
#endif
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Quadosc-light.svg"),
            asset::plugin(pluginInstance, "res/Quadosc.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, panelW * 0.5f, 5.6f, "Quadosc");
        homodyne::addSubtitle(this, panelW * 0.5f, 10.2f, "QUADRATURE OSCILLATOR");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xLargeLeft, 27.2f)), module, QuadoscModule::FREQ_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xLargeRight, 27.2f)), module, QuadoscModule::PHASE_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, xLargeLeft, 32.7f, "FREQ");
        homodyne::addKnobLabel(this, xLargeRight, 32.7f, "PHASE");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(xLeft, 40.2f)), module, QuadoscModule::SYMM_PARAM));
        addParam(createParamCentered<CKSS>(mm2px(Vec(xMid, 40.2f)), module, QuadoscModule::RANGE_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(xRight, 40.2f)), module, QuadoscModule::TZFM_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, xLeft, 44.9f, "SYMM");
        homodyne::addKnobLabel(this, xMid, 44.9f, "L/A");
        homodyne::addKnobLabel(this, xRight, 44.9f, "TZFM");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xLeft, yCv)), module, QuadoscModule::FREQ_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xMid, yCv)), module, QuadoscModule::PHASE_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xRight, yCv)), module, QuadoscModule::TZFM_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, 61.7f, "CV");
        homodyne::addCvLabel(this, xLeft,  72.7f, "V/OCT");
        homodyne::addCvLabel(this, xMid, 72.7f, "PHASE");
        homodyne::addCvLabel(this, xRight, 72.7f, "TZFM");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(xLeft, yIo)), module, QuadoscModule::I_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(xMid, yIo)), module, QuadoscModule::Q_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(xRight, yIo)), module, QuadoscModule::PITCH_OUTPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, 76.2f, "I / O");
        homodyne::addIoLabel(this, xLeft,  87.2f, "I");
        homodyne::addIoLabel(this, xMid, 87.2f, "Q");
        homodyne::addIoLabel(this, xRight, 87.2f, "PITCH");
        homodyne::addNormalHeading(this, xMid, 96.8f);
        homodyne::addNormalLabel(this, 5.0f, 104.7f, "I");
        homodyne::addNormalLabel(this, 15.24f, 109.2f, "TO DEMOD >");
        homodyne::addNormalLabel(this, 25.5f, 104.7f, "Q");
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(8.3f, 104.2f)), module, QuadoscModule::BUS_I_LIGHT_RED));
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(22.18f, 104.2f)), module, QuadoscModule::BUS_Q_LIGHT_RED));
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
