#include "world_mods.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

namespace supermenu {

void registerWorldMods() {
    auto& r = registry();
    r.add(makeSlider("world.time_scale", "World Time Scale",
        "Adjust global time scale.", Category::World, 0.25f, 2.f,
        [](float value) { return game().setTimeScale(value); }));
    r.add(makeSlider("world.hour", "Set Hour",
        "Set the world clock hour.", Category::World, 0.f, 23.f,
        [](float value) { return game().setClock(int(value), 0); }));

    const char* weather[][2] = {
        {"Clear", "sunny"},
        {"Clouds", "am_mixed"},
        {"Overcast", "highpressure"},
        {"Rain", "am_heavyrain"},
        {"Thunder", "am_thunder_storm"},
        {"Fog", "fog"},
        {"Hurricane", "hurricane"}
    };
    for (const auto& item : weather)
        r.add(makeAction(
            std::string("world.weather.") + item[0],
            item[0], "Set the verified weather identifier.",
            Category::World,
            [id = std::string(item[1])] {
                return game().setWeather(id);
            }
        ));
    r.add(makeAction("world.reset", "Reset World",
        "Restore normal time scale.", Category::World,
        [] { return game().setTimeScale(1.f); }));
    r.add(makeSlider("world.extra.ped_density", "Ped Density",
        "Adjust ambient ped density.", Category::World, 0.f, 2.f,
        [](float value) {
            PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(value);
            return true;
        }));
    r.add(makeSlider("world.extra.vehicle_density", "Vehicle Density",
        "Adjust ambient vehicle density.", Category::World, 0.f, 2.f,
        [](float value) {
            VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(value);
            return true;
        }));
    r.add(makeAction("world.extra.gravity_low", "Low World Gravity",
        "Set the world gravity level low.", Category::World,
        [] { MISC::SET_GRAVITY_LEVEL(1); return true; }));
    r.add(makeAction("world.extra.gravity_normal", "Normal World Gravity",
        "Restore normal world gravity.", Category::World,
        [] { MISC::SET_GRAVITY_LEVEL(0); return true; }));
    r.add(makeAction("world.extra.gravity_high", "High World Gravity",
        "Set the world gravity level high.", Category::World,
        [] { MISC::SET_GRAVITY_LEVEL(2); return true; }));
    r.add(makeAction("world.extra.midnight", "Midnight",
        "Set clock to midnight.", Category::World,
        [] { return game().setClock(0, 0); }));
    r.add(makeAction("world.extra.dawn", "Dawn",
        "Set clock to 6 AM.", Category::World,
        [] { return game().setClock(6, 0); }));
    r.add(makeAction("world.extra.noon", "Noon",
        "Set clock to noon.", Category::World,
        [] { return game().setClock(12, 0); }));
    r.add(makeAction("world.extra.dusk", "Dusk",
        "Set clock to 18:30.", Category::World,
        [] { return game().setClock(18, 30); }));
    r.add(makeAction("world.extra.night", "Night",
        "Set clock to 22:00.", Category::World,
        [] { return game().setClock(22, 0); }));
    r.add(makeToggle("world.extra.stunt_jumps", "Stunt Jumps",
        "Enable or disable stunt jump triggers.",
        Category::World,
        [](bool value) {
            MISC::SET_STUNT_JUMPS_CAN_TRIGGER(value);
            return true;
        }));
    r.add(makeAction("world.extra.clear_area_small", "Clear Small Area",
        "Clear nearby entities in a small radius.", Category::World,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            MISC::CLEAR_AREA(
                ENTITY::GET_ENTITY_COORDS(ped, TRUE),
                25.f, 1);
            return true;
        }));
    r.add(makeAction("world.extra.clear_area_large", "Clear Large Area",
        "Clear nearby entities in a large radius.", Category::World,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            MISC::CLEAR_AREA(
                ENTITY::GET_ENTITY_COORDS(ped, TRUE),
                100.f, 1);
            return true;
        }));
    r.add(makeAction("world.extra.reset_timecycle", "Reset Timecycle",
        "Clear weather and timecycle strength.", Category::World,
        [] {
            GRAPHICS::SET_TIMECYCLE_MODIFIER_STRENGTH(0.f);
            return true;
        }));
    r.add(makeAction("world.extra.weather.drizzle", "Drizzle",
        "Set drizzle weather.", Category::World,
        [] { return game().setWeather("am_drizzle"); }));
    r.add(makeAction("world.extra.weather.snow", "Snow",
        "Set snow weather.", Category::World,
        [] { return game().setWeather("snow"); }));
    r.add(makeAction("world.extra.weather.blizzard", "Blizzard",
        "Set blizzard weather.", Category::World,
        [] { return game().setWeather("blizzard"); }));
    r.add(makeAction("world.extra.weather.smoke", "Smoke",
        "Set smoke weather.", Category::World,
        [] { return game().setWeather("smoke"); }));
    r.add(makeAction("world.extra.weather.sandstorm", "Sandstorm",
        "Set sandstorm weather.", Category::World,
        [] { return game().setWeather("sandstorm"); }));
    r.add(makeAction("world.extra.weather.neutral", "Neutral",
        "Set neutral weather.", Category::World,
        [] { return game().setWeather("neutral"); }));
}

} // namespace supermenu
