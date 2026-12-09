// POLAR — Polar Computer (I/Q to magnitude and phase)
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/polar.hpp"
#include "homodyne_bus.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct PolarModule : homodyne::HomodyneModule {
    enum ParamId {
        PARAMS_LEN
    };
    enum InputId {
        I_INPUT,
        Q_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        MAG_OUTPUT,
        PHASE_OUTPUT,
        OUTPUTS_LEN
    };
    enum LightId {
        BUS_IN_LIGHT_RED,
        BUS_IN_LIGHT_BLUE,
        BUS_OUT_LIGHT_RED,
        BUS_OUT_LIGHT_BLUE,
        LIGHTS_LEN
    };

    homodyne::Polar polar;

    PolarModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configInput(I_INPUT, "I / X′ (normalled from DEMOD through Homodyne bus)");
        configInput(Q_INPUT, "Q / Y′ (normalled from DEMOD through Homodyne bus)");
        configOutput(MAG_OUTPUT,   "Magnitude (0–10V)");
        configOutput(PHASE_OUTPUT, "Phase (18°/V, ±10V = ±180°)");
        configLight(BUS_IN_LIGHT_RED, "DEMOD X′/Y′ normal activity");
        configLight(BUS_OUT_LIGHT_RED, "Polar output activity");
    }

    void process(const ProcessArgs& args) override;
};

struct PolarWidget : ModuleWidget {
    PolarWidget(engine::Module* module) {
        const float panelW = 20.32f;
        const float yIn = homodyne::grid::TERTIARY_Y;
        const float yOut = homodyne::grid::IO_Y;
        const float yNormal = homodyne::grid::NORMAL_Y;
#ifdef METAMODULE
        (void)panelW; (void)yNormal;  // VCV-only: header, wordmark, bus row
#endif
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Polar-light.svg"),
            asset::plugin(pluginInstance, "res/Polar.svg")));

#ifndef METAMODULE
        homodyne::addVerticalHeaderLockup(this, panelW, "Polar",
                                          "POLAR COMPUTER");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(5.5, yIn)), module, PolarModule::I_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(14.82, yIn)), module, PolarModule::Q_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 10.16f, homodyne::grid::TERTIARY_HEADING_Y, "I / O");
        homodyne::addIoLabel(this, 5.5f, homodyne::grid::TERTIARY_LABEL_Y, "I");
        homodyne::addIoLabel(this, 14.82f, homodyne::grid::TERTIARY_LABEL_Y, "Q");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(5.5, yOut)), module, PolarModule::MAG_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(14.82, yOut)), module, PolarModule::PHASE_OUTPUT));
#ifndef METAMODULE
        homodyne::addIoLabel(this, 5.5f, homodyne::grid::IO_LABEL_Y, "MAG");
        homodyne::addIoLabel(this, 14.82f, homodyne::grid::IO_LABEL_Y, "PHASE");
        homodyne::addNormalHeading(this, 10.16f, homodyne::grid::NORMAL_HEADING_Y);
        homodyne::addNormalLabel(this, 10.16f, 107.5f, "< X\xE2\x80\xB2/Y\xE2\x80\xB2");
        homodyne::addNormalLabel(this, 10.16f, 116.2f, "MAG/PH");
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(6.5f, yNormal)), module, PolarModule::BUS_IN_LIGHT_RED));
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(13.8f, yNormal)), module, PolarModule::BUS_OUT_LIGHT_RED));
#endif
    }

#ifndef METAMODULE
    void appendContextMenu(Menu* menu) override {
        menu->addChild(new MenuSeparator);
        homodyne::appendPanelThemeMenu(menu);
    }
#endif
};
