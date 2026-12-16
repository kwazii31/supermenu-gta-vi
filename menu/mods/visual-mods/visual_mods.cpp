#include "visual_mods.h"
#include "../../core/feature_registry.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

namespace supermenu {

void registerVisualMods() {
    auto& r = registry();
    r.add(makeSlider("visual.extra.fov", "Camera FOV",
        "Adjust gameplay camera field of view.",
        Category::Visuals, 40.f, 120.f,
        [](float value) {
            CAM::SET_CAM_FOV(
                CAM::GET_GAMEPLAY_CAM_FOV() > 0.f
                    ? 0 : 0,
                value
            );
            return true;
        }));
    r.add(makeSlider("visual.extra.timecycle", "Timecycle Strength",
        "Adjust active timecycle modifier strength.",
        Category::Visuals, 0.f, 1.f,
        [](float value) {
            GRAPHICS::SET_TIMECYCLE_MODIFIER_STRENGTH(value);
            return true;
        }));
    r.add(makeAction("visual.extra.minimap_unlock", "Unlock Minimap",
        "Unlock minimap angle.", Category::Visuals,
        [] { HUD::UNLOCK_MINIMAP_ANGLE(); return true; }));
    r.add(makeAction("visual.extra.minimap_reset", "Reset Minimap FOW",
        "Reset fog of war on the minimap.",
        Category::Visuals,
        [] { MAP::RESET_MINIMAP_FOW(0); return true; }));
    r.add(makeAction("visual.extra.map_update", "Update Minimap",
        "Enable minimap FOW updates.",
        Category::Visuals,
        [] {
            MAP::_SET_MINIMAP_FOW_SHOULD_UPDATE(TRUE, 0);
            return true;
        }));
    const char* unavailable[] = {
        "HUD Visible", "Radar Visible", "Camera FOV",
        "Camera Effects", "Player Visibility",
        "Vehicle Visibility", "World Visual Effects",
        "Timecycle Effects", "Screen Filters"
    };
    for (const char* name : unavailable)
        registry().add(makeAction(
            std::string("visual.unavailable.") + name,
            name, "Feature is listed but not verified in this SDK.",
            Category::Visuals
        ));
}

} // namespace supermenu
