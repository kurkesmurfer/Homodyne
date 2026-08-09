// Homodyne VCV plugin — Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"

#include <settings.hpp>

Plugin* pluginInstance;

namespace homodyne {

int panelThemePreference = PANEL_THEME_FOLLOW_RACK;

bool useDarkPanels() {
    if (panelThemePreference == PANEL_THEME_LIGHT)
        return false;
    if (panelThemePreference == PANEL_THEME_DARK)
        return true;
    return settings::preferDarkPanels;
}

void setPanelThemePreference(int preference) {
    panelThemePreference = clamp(preference,
        (int)PANEL_THEME_FOLLOW_RACK, (int)PANEL_THEME_DARK);
}

} // namespace homodyne

void init(Plugin* p) {
    pluginInstance = p;
    p->addModel(modelAmp);
    p->addModel(modelBandf);
    p->addModel(modelQuadosc);
    p->addModel(modelDemod);
    p->addModel(modelHilbert);
    p->addModel(modelPolar);
}

json_t* settingsToJson() {
    json_t* root = json_object();
    json_object_set_new(root, "panelTheme",
        json_integer(homodyne::panelThemePreference));
    return root;
}

void settingsFromJson(json_t* root) {
    json_t* theme = json_object_get(root, "panelTheme");
    if (theme)
        homodyne::setPanelThemePreference((int)json_integer_value(theme));
}
