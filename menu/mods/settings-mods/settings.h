#pragma once

#include <string>

namespace supermenu {
std::string settingsPath();
bool saveRegistrySettings();
bool loadRegistrySettings();

struct MenuAppearance {
    float size = 1.f;
    int preset = 0;
    int shape = 0;
    float positionX = 0.295f;
    float positionY = 0.055f;
    float accentRed = 1.f;
    float accentGreen = 0.36f;
    float accentBlue = 0.62f;
    float opacity = 1.f;
    int fontIndex = 0;
    float fontScale = 1.f;
    int fontWeight = 1;
    float rowHeight = 1.f;
    float textSpacing = 1.f;
    float shadowStrength = 0.35f;
};

struct NavigationPreferences {
    float repeatInitialMs = 180.f;
    float repeatIntervalMs = 28.f;
    bool wrapAround = true;
    bool reducedMotion = false;
    float animationSpeed = 1.f;
};

MenuAppearance& menuAppearance();
NavigationPreferences& navigationPreferences();
bool setMenuPreset(int preset);
bool setMenuSize(float size);
bool setMenuShape(int shape);
bool setMenuPosition(float x, float y);
bool setMenuAccent(float red, float green, float blue);
bool setMenuOpacity(float opacity);
bool setMenuFont(int index);
bool setMenuFontScale(float scale);
bool setMenuFontWeight(int weight);
bool setMenuRowHeight(float value);
bool setMenuTextSpacing(float value);
bool setMenuShadow(float value);
}
