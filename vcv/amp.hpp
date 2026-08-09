// AMP — Input Amplifier (Homodyne 4 input-section gain stages)
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/vbf.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct AmpModule : Module {
    enum ParamId {
        PREAMP_PARAM,
        GAIN_PARAM,
        GAIN_MOD_PARAM,
        COUPLE_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        IN_POS_INPUT,
        IN_NEG_INPUT,
        GAIN_CV_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        OUT_OUTPUT,
        OUTPUTS_LEN
    };
    enum LightId {
        LEVEL_LIGHT_GREEN,
        LEVEL_LIGHT_RED,
        LIGHTS_LEN
    };

    homodyne::OnePole acCouple;
    float lastSampleRate = 0.f;

    AmpModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configSwitch(PREAMP_PARAM, 0.f, 6.f, 3.f, "Preamp range",
                     {"Off", "-20 dB", "-10 dB", "0 dB", "+10 dB", "+20 dB", "+30 dB"});
        configParam(GAIN_PARAM, 0.f, 60.f, 0.f, "Gain", " dB");
        configParam(GAIN_MOD_PARAM, -1.f, 1.f, 0.f, "Gain CV amount", " dB/V", 0.f, 12.f);
        configSwitch(COUPLE_PARAM, 0.f, 1.f, 1.f, "Input coupling", {"DC", "AC (16 Hz)"});
        configInput(IN_POS_INPUT, "Signal + (non-inverting)");
        configInput(IN_NEG_INPUT, "Signal − (inverting)");
        configInput(GAIN_CV_INPUT, "Gain CV (12 dB/V at full amount)");
        configOutput(OUT_OUTPUT, "Audio");
        configLight(LEVEL_LIGHT_GREEN, "Level / overload");
    }

    void onReset() override { acCouple.reset(); }

    void process(const ProcessArgs& args) override;
};

struct AmpWidget : ModuleWidget {
    AmpWidget(engine::Module* module) {
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Amp-light.svg"),
            asset::plugin(pluginInstance, "res/Amp.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, 25.4f, 5.6f, "Amp");
        homodyne::addSubtitle(this, 25.4f, 10.2f, "INPUT AMPLIFIER");
#endif

        addChild(createLightCentered<MediumLight<GreenRedLight>>(mm2px(Vec(25.40, 20.0f)), module, AmpModule::LEVEL_LIGHT_GREEN));

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(15.24, 27.20f)), module, AmpModule::PREAMP_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(35.56, 27.20f)), module, AmpModule::GAIN_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, 15.24f, 32.7f, "PREAMP");
        homodyne::addKnobLabel(this, 35.56f, 32.7f, "GAIN");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(15.24, 40.20f)), module, AmpModule::GAIN_MOD_PARAM));
        addParam(createParamCentered<CKSS>(mm2px(Vec(35.56, 40.20f)), module, AmpModule::COUPLE_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, 15.24f, 44.9f, "GAIN MOD");
        homodyne::addKnobLabel(this, 35.56f, 44.9f, "DC / AC");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(25.40, 58.2f)), module, AmpModule::GAIN_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 51.7f, "CV");
        homodyne::addCvLabel(this, 25.40f, 62.7f, "GAIN");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(12.7, 74.2f)), module, AmpModule::IN_NEG_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(25.4, 74.2f)), module, AmpModule::IN_POS_INPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(38.1, 74.2f)), module, AmpModule::OUT_OUTPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 25.4f, 66.2f, "I / O");
        homodyne::addIoLabel(this, 12.7f, 78.7f, "IN−");
        homodyne::addIoLabel(this, 25.4f, 78.7f, "IN+");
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
