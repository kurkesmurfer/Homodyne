// Shared "Bone" panel design system for the Homodyne plugin set.
// Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later
//
// Applies the Kurkesmurfer Bone palette/type system across all modules. See
// ~/Development/Kurkesmurfer/README.md for the source spec. Labels are drawn
// via NanoVG (PanelText, plugin.hpp)
// rather than SVG <text> because this build's NanoSVG parser doesn't render
// <text> or <image> elements at all -- confirmed against dep/include/nanosvg.h.

#pragma once
#include <rack.hpp>
#include "plugin.hpp"

using namespace rack;

namespace homodyne {

// ---- Color tokens (design_handoff README, "Colors" table) ----
inline NVGcolor colorTitle()      { return nvgRGB(0xd8, 0xcc, 0xb8); }
inline NVGcolor colorSubtitle()   { return nvgRGB(0x8a, 0x7e, 0x70); }
inline NVGcolor colorLabelPrimary() { return nvgRGB(0xb7, 0xac, 0x9d); }
inline NVGcolor colorLabelSection() { return nvgRGB(0x7b, 0x6f, 0x62); }
inline NVGcolor colorLabelCV()    { return nvgRGB(0x8a, 0x7e, 0x70); }
inline NVGcolor colorLabelIO()    { return nvgRGB(0xcf, 0xc2, 0xaf); }

// Light Bone palette. These values are shared with the SpaceTime panels so
// the Kurkesmurfer module families remain visually coherent in the same rack.
inline NVGcolor colorTitleLight()        { return nvgRGB(0x2b, 0x25, 0x20); }
inline NVGcolor colorSubtitleLight()     { return nvgRGB(0x5f, 0x56, 0x4d); }
inline NVGcolor colorLabelPrimaryLight() { return nvgRGB(0x33, 0x2d, 0x27); }
inline NVGcolor colorLabelSectionLight() { return nvgRGB(0x67, 0x5d, 0x53); }
inline NVGcolor colorLabelCVLight()      { return nvgRGB(0x5d, 0x55, 0x4d); }
inline NVGcolor colorLabelIOLight()      { return nvgRGB(0x20, 0x1c, 0x18); }

// ---- Fonts (bundled; Window::loadFont caches by filename, cheap to call repeatedly) ----
inline std::shared_ptr<rack::window::Font> fontTitle() {
    static std::shared_ptr<rack::window::Font> f =
        APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/Fraunces-SemiBold.ttf"));
    return f;
}
inline std::shared_ptr<rack::window::Font> fontLabelMedium() {
    static std::shared_ptr<rack::window::Font> f =
        APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/BarlowCondensed-Medium.ttf"));
    return f;
}
inline std::shared_ptr<rack::window::Font> fontLabelSemiBold() {
    static std::shared_ptr<rack::window::Font> f =
        APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/BarlowCondensed-SemiBold.ttf"));
    return f;
}
inline std::shared_ptr<rack::window::Font> fontLabelBold() {
    static std::shared_ptr<rack::window::Font> f =
        APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/BarlowCondensed-Bold.ttf"));
    return f;
}

// Qascade-derived five-lane vertical grid. Modules may assign different
// functions to a lane, but controls and jacks should not drift off these
// shared baselines.
namespace grid {
constexpr float PRIMARY_Y = 27.2f;
constexpr float SECONDARY_Y = 48.2f;
constexpr float TERTIARY_Y = 69.2f;
constexpr float IO_Y = 90.2f;
constexpr float NORMAL_Y = 111.2f;

constexpr float PRIMARY_LABEL_Y = 32.7f;
constexpr float SECONDARY_LABEL_Y = 52.9f;
constexpr float TERTIARY_LABEL_Y = 73.7f;
constexpr float IO_LABEL_Y = 94.7f;

constexpr float TERTIARY_HEADING_Y = 59.1f;
constexpr float IO_HEADING_Y = 80.1f;
constexpr float NORMAL_HEADING_Y = 101.1f;
}

#ifndef METAMODULE
struct ThemedPanel : app::SvgPanel {
    std::shared_ptr<window::Svg> lightSvg;
    std::shared_ptr<window::Svg> darkSvg;
    bool lastDark = false;
    bool initialized = false;

    void setBackgrounds(std::shared_ptr<window::Svg> light,
                        std::shared_ptr<window::Svg> dark) {
        lightSvg = light;
        darkSvg = dark;
        updateBackground();
    }

    void updateBackground() {
        bool dark = useDarkPanels();
        if (initialized && dark == lastDark)
            return;
        lastDark = dark;
        initialized = true;
        app::SvgPanel::setBackground(dark ? darkSvg : lightSvg);
    }

    void step() override {
        updateBackground();
        app::SvgPanel::step();
    }
};

inline ThemedPanel* createThemedPanel(const std::string& lightPath,
                                      const std::string& darkPath) {
    ThemedPanel* panel = new ThemedPanel;
    panel->setBackgrounds(window::Svg::load(lightPath), window::Svg::load(darkPath));
    return panel;
}

inline void appendPanelThemeMenu(Menu* menu) {
    static const std::vector<std::string> labels = {"Follow Rack", "Light", "Dark"};
    menu->addChild(createIndexSubmenuItem("Panel theme", labels,
        []() { return panelThemePreference + 1; },
        [](int value) { setPanelThemePreference(value - 1); }));
}

// Convenience factory: positions a PanelText at an mm coordinate, centered.
inline PanelText* addLabel(ModuleWidget* w, float xmm, float ymm, const std::string& text,
                            std::shared_ptr<rack::window::Font> font, float fontSize,
                            NVGcolor color, float letterSpacing = 0.f,
                            NVGcolor lightColor = nvgRGBA(0, 0, 0, 0)) {
    auto* t = new PanelText;
    t->text = text;
    t->font = font;
    t->fontSize = fontSize;
    t->color = color;
    t->lightColor = lightColor.a > 0.f ? lightColor : color;
    t->themeAware = true;
    t->letterSpacing = letterSpacing;
    t->box.pos = mm2px(Vec(xmm, ymm));
    t->box.size = Vec(0, 0);
    w->addChild(t);
    return t;
}

struct RotatedPanelText : PanelText {
    float rotation = 0.f;

    void draw(const DrawArgs& args) override {
        nvgSave(args.vg);
        nvgRotate(args.vg, rotation);
        PanelText::draw(args);
        nvgRestore(args.vg);
    }
};

inline RotatedPanelText* addRotatedLabel(
        ModuleWidget* w, float xmm, float ymm, float rotation,
        const std::string& text, std::shared_ptr<rack::window::Font> font,
        float fontSize, NVGcolor color, float letterSpacing,
        NVGcolor lightColor) {
    auto* t = new RotatedPanelText;
    t->text = text;
    t->font = font;
    t->fontSize = fontSize;
    t->color = color;
    t->lightColor = lightColor;
    t->themeAware = true;
    t->letterSpacing = letterSpacing;
    t->rotation = rotation;
    t->box.pos = mm2px(Vec(xmm, ymm));
    t->box.size = Vec(0, 0);
    w->addChild(t);
    return t;
}

inline void addTitle(ModuleWidget* w, float xmm, float ymm, const std::string& text) {
    addLabel(w, xmm, ymm, text, fontTitle(), 16.f, colorTitle(), 0.4f, colorTitleLight());
}
inline void addSubtitle(ModuleWidget* w, float xmm, float ymm, const std::string& text) {
    addLabel(w, xmm, ymm, text, fontLabelMedium(), 7.f, colorSubtitle(), 0.6f, colorSubtitleLight());
}
inline void addKnobLabel(ModuleWidget* w, float xmm, float ymm, const std::string& text) {
    addLabel(w, xmm, ymm, text, fontLabelSemiBold(), 7.5f, colorLabelPrimary(), 0.5f, colorLabelPrimaryLight());
}
inline void addSectionHeading(ModuleWidget* w, float xmm, float ymm, const std::string& text) {
    addLabel(w, xmm, ymm, text, fontLabelSemiBold(), 7.f, colorLabelSection(), 0.7f, colorLabelSectionLight());
}
inline void addCvLabel(ModuleWidget* w, float xmm, float ymm, const std::string& text) {
    addLabel(w, xmm, ymm, text, fontLabelSemiBold(), 7.f, colorLabelCV(), 0.5f, colorLabelCVLight());
}
inline void addIoLabel(ModuleWidget* w, float xmm, float ymm, const std::string& text) {
    addLabel(w, xmm, ymm, text, fontLabelBold(), 7.5f, colorLabelIO(), 0.5f, colorLabelIOLight());
}
inline void addNormalHeading(ModuleWidget* w, float xmm, float ymm) {
    addLabel(w, xmm, ymm, "NORMAL CHAIN", fontLabelSemiBold(), 6.5f,
             nvgRGB(0xc1, 0x3c, 0x36), 0.8f, nvgRGB(0xa8, 0x32, 0x32));
}
inline void addNormalLabel(ModuleWidget* w, float xmm, float ymm, const std::string& text) {
    addLabel(w, xmm, ymm, text, fontLabelBold(), 6.5f,
             colorLabelIO(), 0.35f, colorLabelIOLight());
}

// titleWidthMm is the measured/optically verified width of the live title.
// The matching mark is embedded and clipped by generate_vcv_panels.py using
// Qascade's exact geometry; only the title remains live NanoVG lettering.
inline void addHeaderLockup(ModuleWidget* w, float panelWidthMm,
                            const std::string& title, float titleWidthMm) {
    constexpr float markHeightMm = 5.2f;
    constexpr float markWidthMm = markHeightMm * (5.41f / 10.94f);
    constexpr float gapMm = 1.2f;
    const float lockupWidthMm = markWidthMm + gapMm + titleWidthMm;
    const float leftMm = (panelWidthMm - lockupWidthMm) * 0.5f;
    addTitle(w, leftMm + markWidthMm + gapMm + titleWidthMm * 0.5f,
             5.8f, title);
}

// Compact profile: an upright canonical mark, a horizontal accent rule, then
// clockwise title/subtitle lettering on one vertical reading axis.
inline void addVerticalHeaderLockup(ModuleWidget* w, float panelWidthMm,
                                    const std::string& title,
                                    const std::string& subtitle) {
    constexpr float rotation = 0.5f * M_PI;
    const float centerX = panelWidthMm * 0.5f;
    addRotatedLabel(w, centerX, 18.2f, rotation, title, fontTitle(),
                    16.f, colorTitle(), 0.4f, colorTitleLight());
    addRotatedLabel(w, centerX, 33.5f, rotation, subtitle,
                    fontLabelMedium(), 7.f, colorSubtitle(), 0.6f,
                    colorSubtitleLight());
}

struct ManufacturerWordmark : PanelText {
    float panelWidthPx = 0.f;

    void draw(const DrawArgs& args) override {
        auto f = font ? font : APP->window->uiFont;
        if (!f || !f->handle)
            return;

        nvgFontFaceId(args.vg, f->handle);
        nvgFontSize(args.vg, fontSize);
        nvgTextLetterSpacing(args.vg, letterSpacing);
        const float wordWidth = nvgTextBounds(
            args.vg, 0.f, 0.f, text.c_str(), nullptr, nullptr);
        const float characterSpace = nvgTextBounds(
            args.vg, 0.f, 0.f, " ", nullptr, nullptr);

        // The lower screws are centered 3 mm from the panel edge and have a
        // 1.5 mm radius. Require one font-space beyond each inner screw edge.
        const float screwInnerEdgePx = mm2px(Vec(4.5f, 0.f)).x;
        const float availableWidth = panelWidthPx - 2.f * screwInnerEdgePx;
        if (wordWidth + 2.f * characterSpace > availableWidth)
            return;

        PanelText::draw(args);
    }
};

inline void addManufacturerWordmark(ModuleWidget* w, float panelWidthMm) {
    // Barlow's visible ascender height is about 58% of NanoVG's nominal
    // pixel-height size, so 15.2 Rack units produces the required 3 mm mark.
    auto* t = new ManufacturerWordmark;
    t->text = "kurkesmurfer";
    t->font = fontLabelSemiBold();
    t->fontSize = 15.2f;
    t->color = colorLabelPrimary();
    t->lightColor = colorLabelPrimaryLight();
    t->themeAware = true;
    t->letterSpacing = 0.75f;
    t->panelWidthPx = mm2px(Vec(panelWidthMm, 0.f)).x;
    t->box.pos = mm2px(Vec(panelWidthMm * 0.5f, 125.f));
    t->box.size = Vec(0, 0);
    w->addChild(t);
}

// Collide-style bipolar activity indicator: red for positive voltage, blue for
// negative voltage. Two adjacent LightIds are consumed by this widget.
template <typename TBase = GrayModuleLightWidget>
struct TRedBlueLight : TBase {
    TRedBlueLight() {
        this->addBaseColor(SCHEME_RED);
        this->addBaseColor(SCHEME_BLUE);
    }
};
using RedBlueLight = TRedBlueLight<>;

#else
inline app::SvgPanel* createThemedPanel(const std::string&,
                                        const std::string& darkPath) {
    return createPanel(darkPath);
}
#endif

// ---- Custom knobs: static gradient+ring body (bg), rotating indicator (fg) ----
struct HomodyneKnobLarge : app::SvgKnob {
    widget::SvgWidget* bg;
    HomodyneKnobLarge() {
        minAngle = -0.83f * M_PI;
        maxAngle = 0.83f * M_PI;
        bg = new widget::SvgWidget;
        fb->addChildBelow(bg, tw);
        bg->setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/components/knob-large-bg.svg")));
        setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/components/knob-large-fg.svg")));
    }
};

struct HomodyneKnobSmall : app::SvgKnob {
    widget::SvgWidget* bg;
    HomodyneKnobSmall() {
        minAngle = -0.83f * M_PI;
        maxAngle = 0.83f * M_PI;
        bg = new widget::SvgWidget;
        fb->addChildBelow(bg, tw);
        bg->setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/components/knob-small-bg.svg")));
        setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/components/knob-small-fg.svg")));
    }
};

// ---- Custom jacks: neutral ring for CV/modulation, red ring for signal I/O ----
struct CvJack : app::SvgPort {
    CvJack() {
        setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/components/jack-cv.svg")));
    }
};

struct IoJack : app::SvgPort {
    IoJack() {
        setSvg(window::Svg::load(asset::plugin(pluginInstance, "res/components/jack-io.svg")));
    }
};

} // namespace homodyne
