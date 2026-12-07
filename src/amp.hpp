// AMP — Input Amplifier (Homodyne 4 input-section gain stages)
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/vbf.hpp"
#include "homodyne_bus.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct AmpModule : homodyne::HomodyneModule {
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
        BUS_OUT_LIGHT_RED,
        BUS_OUT_LIGHT_BLUE,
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
        configLight(BUS_OUT_LIGHT_RED, "Normal chain output activity");
    }

    void onReset() override { acCouple.reset(); }

    void process(const ProcessArgs& args) override;
};

struct AmpWidget : ModuleWidget {
    AmpWidget(engine::Module* module) {
#ifdef METAMODULE
        const float xLeft = 15.24f, xMid = 25.40f, xRight = 35.56f;
        const float xIoLeft = 12.7f, xIoRight = 38.1f;
        const float ySecondary = 40.2f, yCv = 58.2f, yIo = 74.2f, yNormal = 104.2f;
#else
        const float panelW = 40.64f;
        const float xLeft = 11.5f, xMid = 20.32f, xRight = 29.14f;
        const float xIoLeft = 7.2f, xIoRight = 33.44f;
        const float ySecondary = homodyne::grid::SECONDARY_Y;
        const float yCv = homodyne::grid::TERTIARY_Y;
        const float yIo = homodyne::grid::IO_Y;
        const float yNormal = homodyne::grid::NORMAL_Y;
#endif
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Amp-light.svg"),
            asset::plugin(pluginInstance, "res/Amp.svg")));

#ifndef METAMODULE
        homodyne::addHeaderLockup(this, panelW, "Amp", 10.5f);
        homodyne::addSubtitle(this, panelW * 0.5f, 10.2f, "INPUT AMPLIFIER");
#endif

        addChild(createLightCentered<MediumLight<GreenRedLight>>(mm2px(Vec(xMid, 20.0f)), module, AmpModule::LEVEL_LIGHT_GREEN));

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xLeft, 27.20f)), module, AmpModule::PREAMP_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xRight, 27.20f)), module, AmpModule::GAIN_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, xLeft, 32.7f, "PREAMP");
        homodyne::addKnobLabel(this, xRight, 32.7f, "GAIN");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobSmall>(mm2px(Vec(xLeft, ySecondary)), module, AmpModule::GAIN_MOD_PARAM));
        addParam(createParamCentered<CKSS>(mm2px(Vec(xRight, ySecondary)), module, AmpModule::COUPLE_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, xLeft, homodyne::grid::SECONDARY_LABEL_Y, "GAIN MOD");
        homodyne::addKnobLabel(this, xRight, homodyne::grid::SECONDARY_LABEL_Y, "DC / AC");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xMid, yCv)), module, AmpModule::GAIN_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, homodyne::grid::TERTIARY_HEADING_Y, "CV");
        homodyne::addCvLabel(this, xMid, homodyne::grid::TERTIARY_LABEL_Y, "GAIN");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(xIoLeft, yIo)), module, AmpModule::IN_NEG_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(xMid, yIo)), module, AmpModule::IN_POS_INPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(xIoRight, yIo)), module, AmpModule::OUT_OUTPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, homodyne::grid::IO_HEADING_Y, "I / O");
        homodyne::addIoLabel(this, xIoLeft, homodyne::grid::IO_LABEL_Y, "IN−");
        homodyne::addIoLabel(this, xMid, homodyne::grid::IO_LABEL_Y, "IN+");
        homodyne::addIoLabel(this, xIoRight, homodyne::grid::IO_LABEL_Y, "OUT");
        homodyne::addNormalHeading(this, xMid, homodyne::grid::NORMAL_HEADING_Y);
        homodyne::addNormalLabel(this, 8.0f, 111.7f, "PRE");
        homodyne::addNormalLabel(this, 31.5f, 111.7f, "FILTER >");
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(xMid, yNormal)), module, AmpModule::BUS_OUT_LIGHT_RED));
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
