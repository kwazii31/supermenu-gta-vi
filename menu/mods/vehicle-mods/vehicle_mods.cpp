#include "vehicle_mods.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../spawners/vehicles_catalog.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

#include <algorithm>
#include <array>
#include <vector>

namespace {
int vehicleCategoryRank(const char* category) {
    const std::string value = category;
    if (value == "Super") return 0;
    if (value == "Sports") return 1;
    if (value == "Sports Classics") return 2;
    if (value == "Muscle") return 3;
    if (value == "Coupes & Sedans") return 4;
    if (value == "SUVs & Pickups") return 5;
    if (value == "Off-Road") return 6;
    if (value == "Motorcycles & Bicycles") return 7;
    if (value == "Emergency & Military") return 8;
    if (value == "Helicopters") return 9;
    if (value == "Planes") return 10;
    if (value == "Boats") return 11;
    return 12;
}
}

namespace supermenu {

namespace {
std::string vehicleCategorySlug(const char* category) {
    std::string result = category;
    std::transform(
        result.begin(),
        result.end(),
        result.begin(),
        [](unsigned char c) {
            c = static_cast<unsigned char>(std::tolower(c));
            return c == ' ' || c == '&'
                ? '_'
                : static_cast<char>(c);
        }
    );
    return result;
}
}


void registerVehicleMods() {
    auto& r = registry();
    r.add(makeAction("vehicle.repair", "Repair Vehicle",
        "Repair the current vehicle.", Category::Vehicles,
        [] { return game().repairVehicle(); }));
    r.add(makeAction("vehicle.clean", "Clean Vehicle",
        "Clean the current vehicle.", Category::Vehicles,
        [] { return game().cleanVehicle(); }));
    r.add(makeAction("vehicle.flip", "Flip Vehicle",
        "Reset the current vehicle orientation.", Category::Vehicles,
        [] { return game().flipVehicle(); }));
    r.add(makeToggle("vehicle.god", "Vehicle God Mode",
        "Protect the current vehicle.", Category::Vehicles,
        [](bool value) {
            return game().setVehicleInvulnerable(value);
        }));
    r.add(makeToggle("vehicle.invisible", "Vehicle Invisibility",
        "Hide the current vehicle.", Category::Vehicles,
        [](bool value) {
            return game().setVehicleVisible(!value);
        }));
    r.add(makeToggle("vehicle.gravity", "Vehicle Gravity",
        "Enable or disable gravity for the current vehicle.",
        Category::Vehicles,
        [](bool value) { return game().setVehicleGravity(value); }));
    r.add(makeToggle("vehicle.lock", "Lock Vehicle Doors",
        "Lock or unlock the current vehicle.",
        Category::Vehicles,
        [](bool value) { return game().setVehicleLocked(value); }));
    r.add(makeToggle("vehicle.seatbelt", "Seat Belt",
        "Keep the player secured inside the current vehicle.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid())
                return false;
            PED::SET_PED_CONFIG_FLAG(ped, 32, value);
            PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(
                ped, value ? 0 : 1
            );
            return true;
        }));
    r.add(makeToggle("vehicle.strong", "Strong Vehicle",
        "Reinforce the current vehicle and its axles.",
        Category::Vehicles,
        [](bool value) { return game().setVehicleStrong(value); }));
    r.add(makeSlider("vehicle.max_speed", "Vehicle Top Speed",
        "Maximum speed in meters per second.",
        Category::Vehicles, 10.f, 120.f,
        [](float value) {
            return game().setVehicleMaxSpeed(value);
        }));
    r.add(makeSlider("vehicle.power", "Vehicle Power",
        "Engine power multiplier for the current vehicle.",
        Category::Vehicles, 1.f, 5.f,
        [](float value) {
            return game().setVehiclePower(value);
        }));
    r.add(makeSlider("vehicle.acceleration", "Vehicle Acceleration",
        "Acceleration boost multiplier for the current vehicle.",
        Category::Vehicles, 1.f, 5.f,
        [](float value) {
            return game().setVehicleAcceleration(value);
        }));
    r.add(makeAction("vehicle.duplicate", "Duplicate Current Vehicle",
        "Spawn a copy using the current vehicle's verified model key.",
        Category::Vehicles,
        [] { return game().duplicateVehicle(); }));
    r.add(makeSubmenu(
        "vehicle.spawner",
        "Vehicle Spawner",
        "Browse verified vehicle classes and spawn a vehicle.",
        Category::Vehicles,
        "vehicle.spawner."
    ));
    const char* vehicleCategories[] = {
        "Super", "Sports", "Sports Classics", "Muscle",
        "Coupes & Sedans", "SUVs & Pickups", "Off-Road",
        "Motorcycles & Bicycles", "Emergency & Military",
        "Helicopters", "Planes", "Boats"
    };
    for (const char* category : vehicleCategories) {
        const std::string slug = vehicleCategorySlug(category);
        r.add(makeSubmenu(
            "vehicle.spawner." + slug,
            category,
            std::string(category) +
                " vehicle category.",
            Category::Vehicles,
            "vehicle.spawner." + slug + "."
        ));
    }
    r.add(makeGroupedAction(
        "vehicle.spawner.quick.buffalo", "Quick Spawn: Buffalo",
        "Spawn and enter the verified Buffalo model.",
        "Quick Spawns",
        Category::Vehicles,
        [] {
            return game().spawnVehicleByKey(
                0x4A107770FE63D53Aull
            );
        }));
    r.add(makeAction("vehicle.delete", "Delete Current Vehicle",
        "Delete the current vehicle after leaving it.",
        Category::Vehicles,
        [] { return game().deleteCurrentVehicle(); }));
    r.add(makeToggle("vehicle.extra.engine", "Engine On",
        "Start or stop the current vehicle engine.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid()
                ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE)
                : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_ENGINE_ON(vehicle, value, TRUE, FALSE);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.fullbeam", "Full Beam",
        "Enable or disable full beam lights.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_FULLBEAM(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.interior_light", "Interior Light",
        "Enable or disable vehicle interior light.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_INTERIORLIGHT(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.left_indicator", "Left Indicator",
        "Toggle the left vehicle indicator.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(vehicle, TRUE, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.right_indicator", "Right Indicator",
        "Toggle the right vehicle indicator.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(vehicle, FALSE, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.handbrake", "Handbrake",
        "Set or release the vehicle handbrake.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_HANDBRAKE(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.burnout", "Burnout",
        "Enable or disable vehicle burnout state.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_BURNOUT(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.undriveable", "Undriveable",
        "Disable or restore vehicle drivability.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_UNDRIVEABLE(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.tyres", "Tyres Can Burst",
        "Enable or disable tyre burst damage.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.unbreakable_lights", "Unbreakable Lights",
        "Prevent vehicle lights from breaking.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_HAS_UNBREAKABLE_LIGHTS(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.strong_axles", "Strong Axles",
        "Enable or disable strong vehicle axles.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_HAS_STRONG_AXLES(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.can_target", "Can Be Targeted",
        "Allow or block the vehicle as a target.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_CAN_BE_TARGETTED(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.can_damage", "Visible Damage",
        "Allow or disable visible vehicle damage.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.explode_damage", "Explosion Vulnerability",
        "Toggle explosion-based vehicle destruction.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.keep_engine", "Keep Engine On",
        "Keep the engine running when abandoned.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_KEEP_ENGINE_ON_WHEN_ABANDONED(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.muted_sirens", "Muted Sirens",
        "Enable or disable vehicle siren sound.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.racing", "Racing State",
        "Mark the vehicle as racing.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_IS_RACING(vehicle, value);
            return true;
        }));
    r.add(makeToggle("vehicle.extra.stolen", "Stolen State",
        "Mark or clear the vehicle stolen state.",
        Category::Vehicles,
        [](bool value) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_IS_STOLEN(vehicle, value);
            return true;
        }));
    r.add(makeAction("vehicle.extra.reset_wheels", "Reset Wheels",
        "Reset wheel state on the current vehicle.",
        Category::Vehicles,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::RESET_VEHICLE_WHEELS(vehicle, TRUE);
            return true;
        }));
    r.add(makeAction("vehicle.extra.dirt_reset", "Reset Dirt",
        "Remove all dirt from the current vehicle.",
        Category::Vehicles,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            Vehicle vehicle = ped.valid() ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
            if (!vehicle.valid()) return false;
            VEHICLE::SET_VEHICLE_DIRT_LEVEL(vehicle, 0.f);
            return true;
        }));
    r.add(makeAction("vehicle.spawner.stanier", "Spawn Stanier G2",
        "Spawn and enter the verified Stanier G2 model.",
        Category::Vehicles,
        [] {
            return game().spawnVehicleByKey(
                0xBF0A70C52349C98Full
            );
        }));
    std::vector<VehicleCatalogEntry> sortedVehicles(
        vehicleCatalog,
        vehicleCatalog +
            sizeof(vehicleCatalog) / sizeof(vehicleCatalog[0])
    );
    std::stable_sort(
        sortedVehicles.begin(),
        sortedVehicles.end(),
        [](const VehicleCatalogEntry& left,
           const VehicleCatalogEntry& right) {
            const int leftRank =
                vehicleCategoryRank(left.category);
            const int rightRank =
                vehicleCategoryRank(right.category);
            if (leftRank != rightRank)
                return leftRank < rightRank;
            return std::string(left.name) <
                   std::string(right.name);
        }
    );
    for (const VehicleCatalogEntry& entry : sortedVehicles) {
        const std::string categorySlug =
            vehicleCategorySlug(entry.category);
        r.add(makeGroupedAction(
            std::string("vehicle.spawner.") + categorySlug + "." +
                std::to_string(entry.key),
            entry.name,
            std::string(entry.category) +
                " - verified GTA VI model catalog",
            entry.category,
            Category::Vehicles,
            [key = entry.key] {
                return game().spawnVehicleByKey(key);
            }
        ));
    }
    r.add(makeSubmenu("vehicle.auto_drive", "Auto Drive",
        "Open auto-drive destination, speed, and style controls.",
        Category::Vehicles,
        "vehicle.auto_drive."));
    r.add(makeAction("vehicle.auto_drive.waypoint", "Auto Drive: Waypoint",
        "Drive the current car to the active waypoint.",
        Category::Vehicles,
        [] { return game().startAutoDriveWaypoint(); }));
    r.add(makeAction("vehicle.auto_drive.cruise", "Auto Drive: Cruise",
        "Drive around using the game driver AI.",
        Category::Vehicles,
        [] { return game().startAutoDriveCruise(); }));
    r.add(makeAction("vehicle.auto_drive.stop", "Stop Auto Drive",
        "Stop auto drive while keeping the player seated.",
        Category::Vehicles,
        [] { return game().stopAutoDrive(); }));
    r.add(makeSlider("vehicle.auto_drive.speed", "Auto Drive Speed",
        "Cruise speed in kilometers per hour.",
        Category::Vehicles, 30.f, 200.f,
        [](float value) {
            return game().setAutoDriveSpeed(value);
        }));
    const char* styles[] = {
        "Calm", "Fast", "Aggressive", "Off-Road"
    };
    for (int i = 0; i < 4; ++i) {
        r.add(makeAction(
            std::string("vehicle.auto_drive.style_") +
                std::to_string(i),
            std::string("Auto Drive Style: ") + styles[i],
            "Apply this verified driving style.",
            Category::Vehicles,
            [i] { return game().setAutoDriveStyle(i); }
        ));
    }

}

} // namespace supermenu
