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
    float accentRed = 1.f;
    float accentGreen = 0.36f;
    float accentBlue = 0.62f;
};

MenuAppearance& menuAppearance();
bool setMenuPreset(int preset);
bool setMenuSize(float size);
bool setMenuShape(int shape);
bool setMenuAccent(float red, float green, float blue);
}
