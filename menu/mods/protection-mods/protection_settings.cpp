#include "protection_settings.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../settings-mods/settings.h"
#include "../../spawners/font_catalog.h"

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
    r.add(makeSlider("settings.menu.opacity", "Menu Opacity",
        "Adjust opacity for the entire menu.",
        Category::Settings, 0.20f, 1.f,
        [](float value) { return setMenuOpacity(value); }));
    r.add(makeSlider("settings.font.index", "Global Font",
        "Choose a system font family.",
        Category::Settings, 0.f,
        static_cast<float>(fontCatalogCount - 1),
        [](float value) {
            return setMenuFont(static_cast<int>(value));
        }));
    r.add(makeSlider("settings.font.scale", "Global Text Size",
        "Scale all overlay text.",
        Category::Settings, 0.75f, 1.50f,
        [](float value) { return setMenuFontScale(value); }));
    r.add(makeSlider("settings.font.weight", "Font Weight",
        "0=Light, 1=Normal, 2=Semibold, 3=Bold.",
        Category::Settings, 0.f, 3.f,
        [](float value) {
            return setMenuFontWeight(static_cast<int>(value));
        }));
    r.add(makeSlider("settings.menu.row_height", "Row Height",
        "Adjust feature row spacing.",
        Category::Settings, 0.75f, 1.50f,
        [](float value) { return setMenuRowHeight(value); }));
    r.add(makeSlider("settings.menu.text_spacing", "Text Spacing",
        "Adjust letter and content spacing.",
        Category::Settings, 0.75f, 1.50f,
        [](float value) { return setMenuTextSpacing(value); }));
    r.add(makeSlider("settings.menu.shadow", "Shadow Strength",
        "Adjust the menu drop shadow.",
        Category::Settings, 0.f, 1.f,
        [](float value) { return setMenuShadow(value); }));
    r.add(makeSlider("settings.menu.position_x", "Menu Position X",
        "Move the menu horizontally.",
        Category::Settings, 0.02f, 0.98f,
        [](float value) {
            MenuAppearance& appearance = menuAppearance();
            return setMenuPosition(value, appearance.positionY);
        }));
    r.add(makeSlider("settings.menu.position_y", "Menu Position Y",
        "Move the menu vertically.",
        Category::Settings, 0.02f, 0.75f,
        [](float value) {
            MenuAppearance& appearance = menuAppearance();
            return setMenuPosition(appearance.positionX, value);
        }));
    r.add(makeSlider("settings.menu.shape", "Menu Shape",
        "0=Square, 1=Rounded, 2=Pill.",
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
    r.add(makeSlider("settings.nav.initial", "Navigation Repeat Delay",
        "Delay before held navigation starts repeating.",
        Category::Settings, 100.f, 1000.f,
        [](float value) {
            navigationPreferences().repeatInitialMs = value;
            return true;
        }));
    r.add(makeSlider("settings.nav.interval", "Navigation Repeat Speed",
        "Time between held navigation repeats.",
        Category::Settings, 20.f, 250.f,
        [](float value) {
            navigationPreferences().repeatIntervalMs = value;
            return true;
        }));
    r.add(makeSlider("settings.anim.speed", "Animation Speed",
        "Adjust menu transition and feedback speed.",
        Category::Settings, 0.25f, 2.f,
        [](float value) {
            navigationPreferences().animationSpeed = value;
            return true;
        }));
    r.add(makeToggle("settings.nav.wrap", "Navigation Wraparound",
        "Wrap navigation at the beginning and end.",
        Category::Settings,
        [](bool value) {
            navigationPreferences().wrapAround = value;
            return true;
        }));
    r.add(makeToggle("settings.anim.reduced", "Reduced Motion",
        "Minimize menu transitions and pulse effects.",
        Category::Settings,
        [](bool value) {
            navigationPreferences().reducedMotion = value;
            return true;
        }));

    r.add(makeSubmenu(
        "settings.font.presets",
        "Font Presets",
        "Browse 100+ system font families.",
        Category::Settings,
        "settings.font.presets."
    ));
    for (int i = 0; i < fontCatalogCount; ++i) {
        r.add(makeGroupedAction(
            "settings.font.presets." + std::to_string(i),
            fontCatalog[i].name,
            "Set the global menu font family.",
            "Fonts",
            Category::Settings,
            [i] { return setMenuFont(i); }
        ));
    }

    const char* presets[] = {
        "Neon Rose", "Vice Mint", "Royal Purple",
        "Miami Orange", "Cyber Lime", "Redline",
        "Electric Blue", "Sunburst", "Hot Pink",
        "Moonlight", "Crimson", "Cobalt",
        "Emerald", "Bubblegum", "Gold",
        "Ultraviolet", "Ice", "Silver",
        "Obsidian", "Snow"
    };
    for (int i = 0; i < 20; ++i) {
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
