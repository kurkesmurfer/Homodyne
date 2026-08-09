// POLAR — Polar Computer (I/Q to magnitude and phase)
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/polar.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct PolarModule : Module {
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

    homodyne::Polar polar;

    PolarModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, 0);
        configInput(I_INPUT, "I (in-phase)");
        configInput(Q_INPUT, "Q (quadrature)");
        configOutput(MAG_OUTPUT,   "Magnitude (0–10V)");
        configOutput(PHASE_OUTPUT, "Phase (18°/V, ±10V = ±180°)");
    }

    void process(const ProcessArgs& args) override;
};

struct PolarWidget : ModuleWidget {
    PolarWidget(engine::Module* module) {
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Polar-light.svg"),
            asset::plugin(pluginInstance, "res/Polar.svg")));

#ifndef METAMODULE
        homodyne::addTitle(this, 10.16f, 5.6f, "Polar");
        homodyne::addSubtitle(this, 10.16f, 10.2f, "POLAR COMPUTER");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(5.5, 33.1f)), module, PolarModule::I_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(14.82, 33.1f)), module, PolarModule::Q_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, 10.16f, 27.2f, "I / O");
        homodyne::addIoLabel(this, 5.5f,  37.6f, "I");
        homodyne::addIoLabel(this, 14.82f, 37.6f, "Q");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(5.5, 49.1f)), module, PolarModule::MAG_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(14.82, 49.1f)), module, PolarModule::PHASE_OUTPUT));
#ifndef METAMODULE
        homodyne::addIoLabel(this, 5.5f,  53.6f, "MAG");
        homodyne::addIoLabel(this, 14.82f, 53.6f, "PHASE");
        addChild(new homodyne::CornerMark(20.32f, 128.5f, 0.70f, 3.21f, 4.f));
#endif
    }

#ifndef METAMODULE
    void appendContextMenu(Menu* menu) override {
        menu->addChild(new MenuSeparator);
        homodyne::appendPanelThemeMenu(menu);
    }
#endif
};
