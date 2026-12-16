#include "protection_settings.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../settings-mods/settings.h"

namespace supermenu {

void registerProtectionMods() {
    auto& r = registry();
    r.add(makeAction("protection.reset", "Reset All Features",
        "Restore all supported feature states.", Category::Protection,
        [] {
            registry().reset();
            game().reset();
            return true;
        }));
}

void registerSettingsMods() {
    auto& r = registry();
    r.add(makeAction("settings.reset", "Reset Menu",
        "Reset feature states without uninstalling modules.",
        Category::Settings,
        [] {
            registry().reset();
            return true;
        }));
    r.add(makeAction("settings.save", "Save Settings",
        "Persist enabled toggles, values, and favorites.",
        Category::Settings,
        [] { return saveRegistrySettings(); }));
    r.add(makeAction("settings.load", "Load Settings",
        "Restore persisted feature settings.",
        Category::Settings,
        [] { return loadRegistrySettings(); }));
    r.add(makeSlider("settings.menu.size", "Menu Size",
        "Scale the complete menu from 75 to 135 percent.",
        Category::Settings, 0.75f, 1.35f,
        [](float value) { return setMenuSize(value); }));
    r.add(makeSlider("settings.menu.shape", "Menu Shape",
        "0=Rounded, 1=Soft, 2=Angular.",
        Category::Settings, 0.f, 2.f,
        [](float value) {
            return setMenuShape(static_cast<int>(value));
        }));
    r.add(makeSlider("settings.menu.red", "Accent Red",
        "Custom accent red channel.",
        Category::Settings, 0.f, 1.f,
        [](float value) {
            MenuAppearance& appearance = menuAppearance();
            return setMenuAccent(
                value,
                appearance.accentGreen,
                appearance.accentBlue
            );
        }));
    r.add(makeSlider("settings.menu.green", "Accent Green",
        "Custom accent green channel.",
        Category::Settings, 0.f, 1.f,
        [](float value) {
            MenuAppearance& appearance = menuAppearance();
            return setMenuAccent(
                appearance.accentRed,
                value,
                appearance.accentBlue
            );
        }));
    r.add(makeSlider("settings.menu.blue", "Accent Blue",
        "Custom accent blue channel.",
        Category::Settings, 0.f, 1.f,
        [](float value) {
            MenuAppearance& appearance = menuAppearance();
            return setMenuAccent(
                appearance.accentRed,
                appearance.accentGreen,
                value
            );
        }));

    const char* presets[] = {
        "Neon Rose", "Vice Mint", "Royal Purple",
        "Miami Orange", "Cyber Lime", "Redline",
        "Electric Blue", "Sunburst", "Hot Pink",
        "Moonlight"
    };
    for (int i = 0; i < 10; ++i) {
        r.add(makeAction(
            "settings.preset." + std::to_string(i),
            std::string("Preset: ") + presets[i],
            "Apply this menu color and top-art preset.",
            Category::Settings,
            [i] { return setMenuPreset(i); }
        ));
    }
}

} // namespace supermenu
