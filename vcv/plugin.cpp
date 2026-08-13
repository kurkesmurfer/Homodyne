// Homodyne VCV plugin — Kurkesmurfer
// Author: Peet van Tooren (kurkesmurfer)
// License: GPL-3.0-or-later

#include "plugin.hpp"

#ifndef METAMODULE
#include <settings.hpp>
#endif

#ifdef METAMODULE_BUILTIN
extern Plugin* pluginInstance;
#else
Plugin* pluginInstance;
#endif

namespace homodyne {

int panelThemePreference = PANEL_THEME_FOLLOW_RACK;

bool useDarkPanels() {
#ifdef METAMODULE
    return true;
#else
    if (panelThemePreference == PANEL_THEME_LIGHT)
        return false;
    if (panelThemePreference == PANEL_THEME_DARK)
        return true;
    return settings::preferDarkPanels;
#endif
}

void setPanelThemePreference(int preference) {
    panelThemePreference = clamp(preference,
        (int)PANEL_THEME_FOLLOW_RACK, (int)PANEL_THEME_DARK);
}

} // namespace homodyne

#ifdef METAMODULE_BUILTIN
void init_homodyne(Plugin* p) {
#else
void init(Plugin* p) {
#endif
    pluginInstance = p;
    p->addModel(modelAmp);
    p->addModel(modelBandf);
    p->addModel(modelQuadosc);
    p->addModel(modelHilbert);
    p->addModel(modelDemod);
    p->addModel(modelPolar);
}

#if !defined(METAMODULE) && !defined(METAMODULE_BUILTIN)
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
#endif
