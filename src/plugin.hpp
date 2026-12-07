// Homodyne VCV plugin — Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#pragma once
#include <rack.hpp>

using namespace rack;

namespace homodyne {

enum PanelThemePreference {
    PANEL_THEME_FOLLOW_RACK = -1,
    PANEL_THEME_LIGHT = 0,
    PANEL_THEME_DARK = 1
};

extern int panelThemePreference;
bool useDarkPanels();
void setPanelThemePreference(int preference);

} // namespace homodyne

// Panel text label — drawn via NanoVG since NanoSVG ignores <text> elements
// in panel SVGs. Not compiled for MetaModule: labels should be baked into
// the panel PNG there instead (same convention as the Muse plugin).
#ifndef METAMODULE
struct PanelText : Widget {
    std::string text;
    float fontSize = 11.0f;
    float letterSpacing = 0.f;
    NVGcolor color = nvgRGB(0xb0, 0xb0, 0xcc);
    NVGcolor lightColor = nvgRGB(0xb0, 0xb0, 0xcc);
    bool themeAware = false;
    int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE;
    std::shared_ptr<rack::window::Font> font;

    void draw(const DrawArgs& args) override {
        auto f = font ? font : APP->window->uiFont;
        if (!f || !f->handle) return;
        nvgFontFaceId(args.vg, f->handle);
        nvgFontSize(args.vg, fontSize);
        nvgTextLetterSpacing(args.vg, letterSpacing);
        nvgTextAlign(args.vg, align);
        nvgFillColor(args.vg,
            themeAware && !homodyne::useDarkPanels() ? lightColor : color);
        nvgText(args.vg, 0, 0, text.c_str(), nullptr);
    }
};
#endif

// Denormal flush-to-zero for the MetaModule Cortex-A7 target. Call
// unconditionally as the first line of every process() -- do not guard with
// a static bool, the FPSCR register is per-thread and can reset between
// patch loads. No-op (compiles to nothing) on VCV/simulator builds, which
// aren't __arm__. See Schlappi_MetaModule_Lessons / dsp-targets skill.
inline void homodyneFlushDenormals() {
#if defined(METAMODULE) && defined(__arm__)
    uint32_t fpscr;
    asm volatile("vmrs %0, fpscr" : "=r"(fpscr));
    fpscr |= (1u << 24);
    asm volatile("vmsr fpscr, %0" : : "r"(fpscr));
#endif
}

extern Plugin* pluginInstance;

extern Model* modelAmp;
extern Model* modelBandf;
extern Model* modelQuadosc;
extern Model* modelDemod;
extern Model* modelHilbert;
extern Model* modelPolar;
