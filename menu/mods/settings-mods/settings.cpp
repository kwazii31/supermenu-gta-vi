#include "settings.h"

#include "../../core/feature_registry.h"
#include "../../../../vicemenu/sdk/inc/main.h"
#include "../../spawners/font_catalog.h"

#include <fstream>
#include <algorithm>
#include <iomanip>
#include <shlobj.h>
#include <sstream>
#include <string>
#include <windows.h>

namespace supermenu {

namespace {
MenuAppearance g_menuAppearance;
NavigationPreferences g_navigationPreferences{
    180.f,
    28.f,
    true,
    false,
    1.f
};
}

MenuAppearance& menuAppearance() {
    return g_menuAppearance;
}

NavigationPreferences& navigationPreferences() {
    return g_navigationPreferences;
}

bool setMenuPreset(int preset) {
    preset = std::clamp(preset, 0, 19);
    g_menuAppearance.preset = preset;
    static const float presets[20][3] = {
        {0.66f, 0.12f, 0.20f},
        {0.31f, 0.86f, 0.77f},
        {0.65f, 0.34f, 0.96f},
        {1.f, 0.61f, 0.34f},
        {0.35f, 0.91f, 0.53f},
        {0.96f, 0.29f, 0.36f},
        {0.25f, 0.48f, 1.f},
        {1.f, 0.85f, 0.24f},
        {0.91f, 0.27f, 0.73f},
        {0.88f, 0.88f, 0.95f},
        {1.f, 0.20f, 0.20f},
        {0.20f, 0.55f, 1.f},
        {0.15f, 0.95f, 0.55f},
        {1.f, 0.40f, 0.75f},
        {0.95f, 0.75f, 0.20f},
        {0.55f, 0.20f, 1.f},
        {0.20f, 0.95f, 0.95f},
        {0.75f, 0.75f, 0.75f},
        {0.10f, 0.10f, 0.10f},
        {0.92f, 0.92f, 0.98f}
    };
    g_menuAppearance.accentRed = presets[preset][0];
    g_menuAppearance.accentGreen = presets[preset][1];
    g_menuAppearance.accentBlue = presets[preset][2];
    return true;
}

bool setMenuSize(float size) {
    g_menuAppearance.size = std::clamp(size, 0.75f, 1.35f);
    return true;
}

bool setMenuShape(int shape) {
    g_menuAppearance.shape = std::clamp(shape, 0, 2);
    return true;
}

bool setMenuPosition(float x, float y) {
    g_menuAppearance.positionX = std::clamp(x, 0.02f, 0.98f);
    g_menuAppearance.positionY = std::clamp(y, 0.02f, 0.75f);
    return true;
}

bool setMenuAccent(float red, float green, float blue) {
    g_menuAppearance.accentRed = std::clamp(red, 0.f, 1.f);
    g_menuAppearance.accentGreen = std::clamp(green, 0.f, 1.f);
    g_menuAppearance.accentBlue = std::clamp(blue, 0.f, 1.f);
    g_menuAppearance.preset = -1;
    return true;
}

bool setMenuOpacity(float opacity) {
    g_menuAppearance.opacity =
        std::clamp(opacity, 0.20f, 1.f);
    return true;
}

bool setMenuFont(int index) {
    index = std::clamp(index, 0, fontCatalogCount - 1);
    g_menuAppearance.fontIndex = index;
    setOverlayFont(fontCatalog[index].name);
    return true;
}

bool setMenuFontScale(float scale) {
    g_menuAppearance.fontScale =
        std::clamp(scale, 0.75f, 1.50f);
    setOverlayFontScale(g_menuAppearance.fontScale);
    return true;
}

bool setMenuFontWeight(int weight) {
    g_menuAppearance.fontWeight =
        std::clamp(weight, 0, 3);
    setOverlayFontWeight(g_menuAppearance.fontWeight);
    return true;
}

bool setMenuRowHeight(float value) {
    g_menuAppearance.rowHeight =
        std::clamp(value, 0.75f, 1.50f);
    return true;
}

bool setMenuTextSpacing(float value) {
    g_menuAppearance.textSpacing =
        std::clamp(value, 0.75f, 1.50f);
    return true;
}

bool setMenuShadow(float value) {
    g_menuAppearance.shadowStrength =
        std::clamp(value, 0.f, 1.f);
    return true;
}

std::string settingsPath() {
    char path[MAX_PATH]{};
    if (FAILED(SHGetFolderPathA(
            nullptr, CSIDL_LOCAL_APPDATA, nullptr,
            SHGFP_TYPE_CURRENT, path))) {
        return {};
    }

    std::string result = std::string(path) + "\\larp\\mods";
    CreateDirectoryA(result.c_str(), nullptr);
    return result + "\\SuperMenu.settings";
}

bool saveRegistrySettings() {
    std::ofstream output(
        settingsPath(), std::ios::trunc
    );
    if (!output) return false;

    output << "#appearance|" << g_menuAppearance.size << '|'
           << g_menuAppearance.preset << '|'
           << g_menuAppearance.shape << '|'
           << g_menuAppearance.accentRed << '|'
           << g_menuAppearance.accentGreen << '|'
           << g_menuAppearance.accentBlue << '|'
           << g_menuAppearance.positionX << '|'
           << g_menuAppearance.positionY << '|'
           << g_menuAppearance.opacity << '|'
           << g_menuAppearance.fontIndex << '|'
           << g_menuAppearance.fontScale << '|'
           << g_menuAppearance.fontWeight << '|'
           << g_menuAppearance.rowHeight << '|'
           << g_menuAppearance.textSpacing << '|'
           << g_menuAppearance.shadowStrength << '\n';
    output << "#navigation|" << g_navigationPreferences.repeatInitialMs << '|'
           << g_navigationPreferences.repeatIntervalMs << '|'
           << (g_navigationPreferences.wrapAround ? 1 : 0) << '|'
           << (g_navigationPreferences.reducedMotion ? 1 : 0) << '|'
           << g_navigationPreferences.animationSpeed << '\n';

    for (const Feature& feature : registry().all()) {
        output
            << feature.id << '|'
            << (feature.enabled ? 1 : 0) << '|'
            << (feature.favorite ? 1 : 0) << '|'
            << feature.value << '\n';
    }
    return output.good();
}

bool loadRegistrySettings() {
    std::ifstream input(settingsPath());
    if (!input) return false;

    std::string line;
    while (std::getline(input, line)) {
        if (line.rfind("#appearance|", 0) == 0) {
            std::istringstream fields(line.substr(12));
            float size = 1.f, red = 1.f, green = 0.36f, blue = 0.62f;
            float positionX = 0.295f, positionY = 0.055f;
            float opacity = 1.f;
            float fontScale = 1.f;
            float rowHeight = 1.f, textSpacing = 1.f, shadowStrength = 0.35f;
            int preset = 0, shape = 0;
            int fontIndex = 0, fontWeight = 1;
            char separator = '|';
            fields >> size >> separator >> preset >> separator >> shape
                   >> separator >> red >> separator >> green >> separator >> blue
                   >> separator >> positionX >> separator >> positionY
                   >> separator >> opacity >> separator >> fontIndex
                   >> separator >> fontScale >> separator >> fontWeight
                   >> separator >> rowHeight >> separator >> textSpacing
                   >> separator >> shadowStrength;
            g_menuAppearance.size = std::clamp(size, 0.75f, 1.35f);
            g_menuAppearance.preset = std::clamp(preset, -1, 19);
            g_menuAppearance.shape = std::clamp(shape, 0, 2);
            g_menuAppearance.accentRed = std::clamp(red, 0.f, 1.f);
            g_menuAppearance.accentGreen = std::clamp(green, 0.f, 1.f);
            g_menuAppearance.accentBlue = std::clamp(blue, 0.f, 1.f);
            g_menuAppearance.positionX =
                positionX > 0.7f
                    ? 0.295f
                    : std::clamp(positionX, 0.02f, 0.98f);
            g_menuAppearance.positionY = std::clamp(positionY, 0.02f, 0.75f);
            g_menuAppearance.opacity = std::clamp(opacity, 0.20f, 1.f);
            g_menuAppearance.fontIndex =
                std::clamp(fontIndex, 0, fontCatalogCount - 1);
            g_menuAppearance.fontScale =
                std::clamp(fontScale, 0.75f, 1.50f);
            g_menuAppearance.fontWeight =
                std::clamp(fontWeight, 0, 3);
            g_menuAppearance.rowHeight =
                std::clamp(rowHeight, 0.75f, 1.50f);
            g_menuAppearance.textSpacing =
                std::clamp(textSpacing, 0.75f, 1.50f);
            g_menuAppearance.shadowStrength =
                std::clamp(shadowStrength, 0.f, 1.f);
            setMenuFont(g_menuAppearance.fontIndex);
            setMenuFontScale(g_menuAppearance.fontScale);
            setMenuFontWeight(g_menuAppearance.fontWeight);
            continue;
        }
        if (line.rfind("#navigation|", 0) == 0) {
            std::istringstream fields(line.substr(12));
            float initial = 350.f, interval = 70.f, speed = 1.f;
            int wrap = 1, reduced = 0;
            char separator = '|';
            fields >> initial >> separator >> interval >> separator >> wrap
                   >> separator >> reduced >> separator >> speed;
            g_navigationPreferences.repeatInitialMs =
                std::clamp(initial, 100.f, 1000.f);
            g_navigationPreferences.repeatIntervalMs =
                std::clamp(interval, 20.f, 250.f);
            g_navigationPreferences.wrapAround = wrap != 0;
            g_navigationPreferences.reducedMotion = reduced != 0;
            g_navigationPreferences.animationSpeed =
                std::clamp(speed, 0.25f, 2.f);
            continue;
        }
        std::istringstream fields(line);
        std::string id, enabledText, favoriteText, valueText;
        int enabled = 0;
        int favorite = 0;
        float value = 0.f;
        if (!std::getline(fields, id, '|') ||
            !std::getline(fields, enabledText, '|') ||
            !std::getline(fields, favoriteText, '|') ||
            !std::getline(fields, valueText)) {
            continue;
        }
        try {
            enabled = std::stoi(enabledText);
            favorite = std::stoi(favoriteText);
            value = std::stof(valueText);
        } catch (...) {
            continue;
        }

        Feature* feature = registry().find(id);
        if (!feature || !feature->available)
            continue;

        feature->favorite = favorite != 0;
        if (feature->type == FeatureType::Toggle &&
            feature->enabled != (enabled != 0)) {
            registry().toggle(*feature);
        } else if (feature->type == FeatureType::Slider) {
            registry().setValue(*feature, value);
        }
    }
    return true;
}

} // namespace supermenu
