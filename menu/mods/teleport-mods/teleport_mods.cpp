#include "teleport_mods.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

namespace supermenu {

namespace {
float savedX, savedY, savedZ;
bool hasSavedPosition = false;
}

void registerTeleportMods() {
    auto& r = registry();
    r.add(makeSubmenu(
        "teleport.controls",
        "Teleport Controls",
        "Waypoint, saved positions, vehicles, and character restores.",
        Category::Teleport,
        "teleport.controls."
    ));
    r.add(makeAction("teleport.controls.waypoint", "Teleport to Waypoint",
        "Move to the active map waypoint.", Category::Teleport,
        [] { return game().teleportWaypoint(); }));
    r.add(makeAction("teleport.controls.save", "Save Current Position",
        "Save current position in memory.", Category::Teleport,
        [] {
            Entity ped = PLAYER::GET_PLAYER_PED(
                PLAYER::GET_PLAYER_INDEX()
            );
            if (!ped.valid()) return false;
            Vector3 position =
                ENTITY::GET_ENTITY_COORDS(ped, TRUE);
            savedX = position.x;
            savedY = position.y;
            savedZ = position.z;
            hasSavedPosition = true;
            return true;
        }));
    r.add(makeAction("teleport.controls.load", "Load Saved Position",
        "Restore the saved in-memory position.", Category::Teleport,
        [] {
            return hasSavedPosition &&
                game().setPlayerPosition(savedX, savedY, savedZ);
        }));
    r.add(makeAction("teleport.controls.to_vehicle", "Teleport to Current Vehicle",
        "Move the player into or onto the current vehicle.",
        Category::Teleport,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            Vehicle vehicle =
                PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);
            if (!vehicle.valid())
                return false;
            Vector3 position =
                ENTITY::GET_ENTITY_COORDS(vehicle, TRUE);
            return game().setPlayerPosition(
                position.x, position.y, position.z + 1.f
            );
        }));
    r.add(makeAction("teleport.controls.bring_vehicle", "Bring Current Vehicle",
        "Teleport the current vehicle next to the player.",
        Category::Teleport,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            Vehicle vehicle =
                PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);
            if (!vehicle.valid())
                return false;
            Vector3 position =
                ENTITY::GET_ENTITY_COORDS(ped, TRUE);
            Vector3 forward =
                ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);
            ENTITY::SET_ENTITY_COORDS(
                vehicle,
                Vector3{
                    position.x + forward.x * 5.f,
                    position.y + forward.y * 5.f,
                    position.z,
                    0.f
                },
                FALSE, FALSE, FALSE, TRUE, -1.f
            );
            VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(
                vehicle, TRUE, 0, TRUE
            );
            return true;
        }));
    r.add(makeAction("teleport.controls.to_nearest_vehicle", "Teleport to Nearest Vehicle",
        "Move the player to the nearest nearby vehicle.",
        Category::Teleport,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            Entity vehicles[32]{};
            PED::GET_PED_NEARBY_VEHICLES(
                ped, reinterpret_cast<Any>(vehicles)
            );
            for (Entity vehicle : vehicles) {
                if (vehicle.valid() &&
                    ENTITY::DOES_ENTITY_EXIST(vehicle)) {
                    Vector3 position =
                        ENTITY::GET_ENTITY_COORDS(vehicle, TRUE);
                    return game().setPlayerPosition(
                        position.x, position.y, position.z + 1.f
                    );
                }
            }
            return false;
        }));
    r.add(makeAction("teleport.controls.bring_nearest_vehicle", "Bring Nearest Vehicle",
        "Bring the nearest nearby vehicle to the player.",
        Category::Teleport,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            Entity vehicles[32]{};
            PED::GET_PED_NEARBY_VEHICLES(
                ped, reinterpret_cast<Any>(vehicles)
            );
            Vector3 position =
                ENTITY::GET_ENTITY_COORDS(ped, TRUE);
            Vector3 forward =
                ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);
            for (Entity vehicle : vehicles) {
                if (vehicle.valid() &&
                    ENTITY::DOES_ENTITY_EXIST(vehicle)) {
                    ENTITY::SET_ENTITY_COORDS(
                        vehicle,
                        Vector3{
                            position.x + forward.x * 5.f,
                            position.y + forward.y * 5.f,
                            position.z,
                            0.f
                        },
                        FALSE, FALSE, FALSE, TRUE, -1.f
                    );
                    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(
                        vehicle, TRUE, 0, TRUE
                    );
                    return true;
                }
            }
            return false;
        }));
    r.add(makeAction("teleport.controls.restore_main_character", "Restore Main Character",
        "Restore control to the saved Jason or Lucia ped.",
        Category::Teleport,
        [] { return game().restoreOriginalPlayer(); }));
}

} // namespace supermenu
