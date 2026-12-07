// DEMOD — Quadrature Demodulator / Detector
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>
#include "../dsp/quadosc.hpp"
#include "../dsp/svf.hpp"
#include "homodyne_bus.hpp"
#include "paneltheme.hpp"

using namespace rack;

struct DemodModule : homodyne::HomodyneModule {
    enum ParamId {
        CARRIER_PARAM,
        TC_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        X_INPUT,
        Y_INPUT,        // Normalled to X (hardware "X=Y" switch position)
        I_INPUT,        // Normalled to internal oscillator I
        Q_INPUT,        // Normalled to internal oscillator Q
        CARRIER_CV_INPUT,
        TC_CV_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        X_OUTPUT,       // X' = X·I / 5V, post time-constant filter
        Y_OUTPUT,       // Y' = Y·Q / 5V, post time-constant filter
        DIFF_OUTPUT,    // X' − Y'  (frequency shifter: down)
        SUM_OUTPUT,     // X' + Y'  (frequency shifter: up)
        OUTPUTS_LEN
    };
    enum LightId {
        BUS_XY_LIGHT_RED,
        BUS_XY_LIGHT_BLUE,
        BUS_IQ_LIGHT_RED,
        BUS_IQ_LIGHT_BLUE,
        BUS_OUT_LIGHT_RED,
        BUS_OUT_LIGHT_BLUE,
        LIGHTS_LEN
    };

    homodyne::QUADOSC osc;
    homodyne::SVF lowpassX;
    homodyne::SVF lowpassY;

    DemodModule() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        // Both stored as log2(Hz): 22 Hz – 22 kHz, CV at 1V/oct
        configParam(CARRIER_PARAM, 4.4594f, 14.4253f, 9.9658f, "Carrier frequency", " Hz", 2.f);
        configParam(TC_PARAM, 4.4594f, 14.4253f, 14.4253f, "Time constant", " Hz", 2.f);
        configInput(X_INPUT, "X (normalled from HILBERT 0° or monitor bus)");
        configInput(Y_INPUT, "Y (normalled from HILBERT 90° or X)");
        configInput(I_INPUT, "I reference (normalled from QUADOSC or internal oscillator)");
        configInput(Q_INPUT, "Q reference (normalled from QUADOSC or internal oscillator)");
        configInput(CARRIER_CV_INPUT, "Carrier CV (1V/oct)");
        configInput(TC_CV_INPUT, "Time constant CV (1V/oct)");
        configOutput(X_OUTPUT, "X′ (X·I)");
        configOutput(Y_OUTPUT, "Y′ (Y·Q)");
        configOutput(DIFF_OUTPUT, "X′ − Y′ (shift down)");
        configOutput(SUM_OUTPUT, "X′ + Y′ (shift up)");
        configLight(BUS_XY_LIGHT_RED, "Monitor / Hilbert X/Y normal activity");
        configLight(BUS_IQ_LIGHT_RED, "QUADOSC I/Q normal activity");
        configLight(BUS_OUT_LIGHT_RED, "X′/Y′ normal output activity");
    }

    void onReset() override {
        osc.reset();
        lowpassX.reset();
        lowpassY.reset();
    }

    void process(const ProcessArgs& args) override;
};

struct DemodWidget : ModuleWidget {
    DemodWidget(engine::Module* module) {
#ifdef METAMODULE
        const float xLeft = 15.24f, xRight = 35.56f;
        const float x1 = 8.89f, x2 = 19.90f, x3 = 30.90f, x4 = 41.91f;
        const float yCv = 50.2f, yIn = 68.2f, yOut = 82.7f, yNormal = 104.2f;
#else
        const float panelW = 40.64f;
        const float xLeft = 11.5f, xMid = 20.32f, xRight = 29.14f;
        const float x1 = 5.4f, x2 = 15.35f, x3 = 25.29f, x4 = 35.24f;
        const float yCv = homodyne::grid::SECONDARY_Y;
        const float yIn = homodyne::grid::TERTIARY_Y;
        const float yOut = homodyne::grid::IO_Y;
        const float yNormal = homodyne::grid::NORMAL_Y;
#endif
        setModule(module);
        setPanel(homodyne::createThemedPanel(
            asset::plugin(pluginInstance, "res/Demod-light.svg"),
            asset::plugin(pluginInstance, "res/Demod.svg")));

#ifndef METAMODULE
        homodyne::addHeaderLockup(this, panelW, "Demod", 15.6f);
        homodyne::addSubtitle(this, panelW * 0.5f, 10.2f, "QUADRATURE DEMODULATOR");
#endif

        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xLeft, 27.20f)), module, DemodModule::CARRIER_PARAM));
        addParam(createParamCentered<homodyne::HomodyneKnobLarge>(mm2px(Vec(xRight, 27.20f)), module, DemodModule::TC_PARAM));
#ifndef METAMODULE
        homodyne::addKnobLabel(this, xLeft, 32.7f, "CARRIER");
        homodyne::addKnobLabel(this, xRight, 32.7f, "TIME CONST");
#endif

        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xLeft, yCv)), module, DemodModule::CARRIER_CV_INPUT));
        addInput(createInputCentered<homodyne::CvJack>(mm2px(Vec(xRight, yCv)), module, DemodModule::TC_CV_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, 38.1f, "CV");
        homodyne::addCvLabel(this, xLeft, homodyne::grid::SECONDARY_LABEL_Y, "CARRIER");
        homodyne::addCvLabel(this, xRight, homodyne::grid::SECONDARY_LABEL_Y, "TC");
#endif

        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(x1, yIn)), module, DemodModule::X_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(x2, yIn)), module, DemodModule::Y_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(x3, yIn)), module, DemodModule::I_INPUT));
        addInput(createInputCentered<homodyne::IoJack>(mm2px(Vec(x4, yIn)), module, DemodModule::Q_INPUT));
#ifndef METAMODULE
        homodyne::addSectionHeading(this, xMid, homodyne::grid::TERTIARY_HEADING_Y, "I / O");
        homodyne::addIoLabel(this, x1, homodyne::grid::TERTIARY_LABEL_Y, "X");
        homodyne::addIoLabel(this, x2, homodyne::grid::TERTIARY_LABEL_Y, "Y");
        homodyne::addIoLabel(this, x3, homodyne::grid::TERTIARY_LABEL_Y, "I");
        homodyne::addIoLabel(this, x4, homodyne::grid::TERTIARY_LABEL_Y, "Q");
#endif

        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(x1, yOut)), module, DemodModule::X_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(x2, yOut)), module, DemodModule::Y_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(x3, yOut)), module, DemodModule::DIFF_OUTPUT));
        addOutput(createOutputCentered<homodyne::IoJack>(mm2px(Vec(x4, yOut)), module, DemodModule::SUM_OUTPUT));
#ifndef METAMODULE
        homodyne::addIoLabel(this, x1, homodyne::grid::IO_LABEL_Y, "X\xE2\x80\xB2");
        homodyne::addIoLabel(this, x2, homodyne::grid::IO_LABEL_Y, "Y\xE2\x80\xB2");
        homodyne::addIoLabel(this, x3, homodyne::grid::IO_LABEL_Y, "\xE2\x88\x92");
        homodyne::addIoLabel(this, x4, homodyne::grid::IO_LABEL_Y, "+");
        homodyne::addNormalHeading(this, xMid, homodyne::grid::NORMAL_HEADING_Y);
        homodyne::addNormalLabel(this, 5.8f, 111.7f, "X/Y");
        homodyne::addNormalLabel(this, 20.32f, 116.2f, "TO POLAR >");
        homodyne::addNormalLabel(this, 34.8f, 111.7f, "I/Q");
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(11.2f, yNormal)), module, DemodModule::BUS_XY_LIGHT_RED));
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(29.4f, yNormal)), module, DemodModule::BUS_IQ_LIGHT_RED));
        addChild(createLightCentered<MediumLight<homodyne::RedBlueLight>>(mm2px(Vec(xMid, yNormal)), module, DemodModule::BUS_OUT_LIGHT_RED));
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
