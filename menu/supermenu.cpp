#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

#include "../../vicemenu/menu/run_speed.h"
#include "../../vicemenu/sdk/inc/main.h"
#include "../../vicemenu/sdk/inc/natives.h"
#include "spawners/player/player_mods.h"
#include "core/feature_registry.h"
#include "core/game_adapter.h"
#include "mods/player-mods/player_registry.h"
#include "mods/vehicle-mods/vehicle_mods.h"
#include "mods/weapon-mods/weapon_mods.h"
#include "mods/world-mods/world_mods.h"
#include "mods/visual-mods/visual_mods.h"
#include "mods/teleport-mods/teleport_mods.h"
#include "mods/protection-mods/protection_settings.h"
#include "mods/settings-mods/wardrobe.h"
#include "mods/settings-mods/settings.h"
#include "ui/theme.h"
#include "ui/components.h"
#include "ui/slider_input.h"
#include "spawners/font_catalog.h"

namespace {

// ============================================================
// CONFIGURATION
// ============================================================

constexpr DWORD KEY_MENU   = VK_F4;
constexpr DWORD KEY_UP     = VK_UP;
constexpr DWORD KEY_DOWN   = VK_DOWN;
constexpr DWORD KEY_LEFT   = VK_LEFT;
constexpr DWORD KEY_RIGHT  = VK_RIGHT;
constexpr DWORD KEY_SELECT = VK_RETURN;
constexpr DWORD KEY_SEARCH = VK_OEM_2;
constexpr DWORD KEY_FAVORITE = 'F';
constexpr DWORD KEY_FAVORITES_VIEW = VK_F6;
constexpr DWORD KEY_CATEGORY_PREV = VK_PRIOR;
constexpr DWORD KEY_CATEGORY_NEXT = VK_NEXT;

constexpr float RUN_MULTIPLIER = 10.f;
constexpr int MAX_VISIBLE = 10;

constexpr float MENU_X = 0.045f;
constexpr float MENU_Y = 0.055f;
constexpr float MENU_W = 0.305f;

constexpr uint32_t COL_BG       = 0x11141CF2;
constexpr uint32_t COL_ACCENT   = 0xF04550FF;
constexpr uint32_t COL_SELECTED = 0x382638F4;
constexpr uint32_t COL_TEXT     = 0xFFFFFFFF;
constexpr uint32_t COL_MUTED    = 0xAEB4C4FF;
constexpr uint32_t COL_ON       = 0x69E1AFFF;
constexpr uint32_t COL_OFF      = 0xAEB4C4FF;

// ============================================================
// STATE
// ============================================================

bool g_menuOpen = false;

bool g_godMode = false;
bool g_neverWanted = false;
bool g_superRun = false;
bool g_superJump = false;
bool g_infiniteStamina = false;
bool g_noRagdoll = false;
bool g_invisible = false;

bool g_vehicleGod = false;
bool g_npcEsp = false;
bool g_npcLabels = true;
Entity g_nearbyPeds[32]{};
Entity g_nearbyVehicles[32]{};

bool g_slowMotion = false;
bool g_pressUp = false;
bool g_pressDown = false;
bool g_pressLeft = false;
bool g_pressRight = false;
bool g_pressSelect = false;
bool g_pressFavorite = false;
bool g_pressSearch = false;
bool g_menuDirty = true;
std::string g_submenuPrefix;
bool g_navUpHeld = false;
bool g_navDownHeld = false;
bool g_navLeftHeld = false;
bool g_navRightHeld = false;
bool g_sliderEditMode = false;
bool g_viewHeld = false;
bool g_yHeld = false;
ULONGLONG g_navRepeatAt[4]{};
ULONGLONG g_lastTabSwitch = 0;
ULONGLONG g_sliderHoldStart = 0;
ULONGLONG g_lastOpenToggle = 0;
bool g_scriptF4WasDown = false;
bool g_scriptBackspaceWasDown = false;
supermenu::ui::SliderInput g_sliderLeftRepeat;
supermenu::ui::SliderInput g_sliderRightRepeat;
bool g_leftWasHeld = false;
bool g_rightWasHeld = false;

int g_selected = 0;
int g_tab = 0;
int g_scroll = 0;
int g_playerCategory = 0;

bool g_searchMode = false;
bool g_favoritesOnly = false;
std::string g_searchQuery;
std::unordered_set<std::string> g_favorites;
std::vector<size_t> g_playerItems;
std::vector<supermenu::Feature*> g_registryItems;
std::vector<int> g_categoryCursor(16, 0);
std::vector<int> g_categoryScroll(16, 0);
std::vector<std::string> g_submenuStack;
std::vector<std::string> g_recentFeatureIds;
std::vector<std::string> g_searchHistory;
Vector3 g_savedPosition{};
bool g_hasSavedPosition = false;

float g_animatedSelected = 0.f;
float g_menuOpenAnim = 0.f;
ULONGLONG g_lastFrame = 0;

run_speed::State g_runState;
Ped g_runPed{};
Vehicle g_vehicleGodVehicle{};

HMODULE g_module{};

bool g_jumpBoosted = false;

void teleportWaypoint();

Vector3 vec(float x, float y, float z) {
    return Vector3{x, y, z, 0.f};
}

uint32_t joaat(const char* value) {
    uint32_t hash = 0;

    for (; *value; ++value) {
        char c = *value;

        if (c >= 'A' && c <= 'Z')
            c = char(c - 'A' + 'a');

        hash += uint8_t(c);
        hash += hash << 10;
        hash ^= hash >> 6;
    }

    hash += hash << 3;
    hash ^= hash >> 11;
    hash += hash << 15;

    return hash;
}

// ============================================================
// MOD SYSTEM
// ============================================================

enum class ModType {
    Toggle,
    Action
};

struct Mod {
    const char* name;
    const char* description;
    ModType type;

    bool* state = nullptr;

    void (*toggle)(bool) = nullptr;
    void (*action)() = nullptr;
};

struct Tab {
    const char* name;
    Mod* mods;
    int count;
    supermenu::Category category;
    bool player = false;
    bool registry = false;
};

// ============================================================
// PLAYER MODS
// ============================================================

void toggleGodMode(bool enabled) {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    ENTITY::SET_ENTITY_INVINCIBLE(
        ped, enabled ? TRUE : FALSE
    );

    ENTITY::SET_ENTITY_CAN_BE_DAMAGED(
        ped, enabled ? FALSE : TRUE
    );
}

void toggleNeverWanted(bool enabled) {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    if (enabled) {
        PLAYER::SET_MAX_WANTED_LEVEL(0);

        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(
            ped, TRUE
        );

        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
    } else {
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(
            ped, FALSE
        );

        PLAYER::SET_MAX_WANTED_LEVEL(5);
    }
}

void toggleSuperRun(bool enabled) {
    if (!enabled) {
        if (g_runPed.valid() &&
            ENTITY::DOES_ENTITY_EXIST(g_runPed)) {
            PED::SET_PED_MOVE_RATE_OVERRIDE(
                g_runPed, 1.f
            );
        }

        g_runPed = Ped{};
        g_runState = run_speed::State{};
    }
}

void toggleNoRagdoll(bool enabled) {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    PED::SET_PED_CAN_RAGDOLL(
        ped, enabled ? FALSE : TRUE
    );
}

void toggleInvisible(bool enabled) {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    ENTITY::SET_ENTITY_VISIBLE(
        ped, enabled ? FALSE : TRUE
    );
}

bool playerToggleCallback(
    const std::string& id,
    bool enabled
) {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid())
        return false;

    if (id == "god_mode") {
        g_godMode = enabled;
        toggleGodMode(enabled);
    } else if (id == "infinite_health" ||
               id == "auto_health") {
        if (enabled) {
            ENTITY::SET_ENTITY_HEALTH(
                ped,
                ENTITY::GET_ENTITY_MAX_HEALTH(ped, FALSE),
                Entity{},
                FALSE,
                FALSE
            );
        }
    } else if (id == "infinite_stamina") {
        g_infiniteStamina = enabled;
        if (enabled)
            PED::_RESTORE_PED_STAMINA(ped, 100.f);
    } else if (id == "no_ragdoll") {
        g_noRagdoll = enabled;
        toggleNoRagdoll(enabled);
    } else if (id == "super_run") {
        g_superRun = enabled;
        toggleSuperRun(enabled);
    } else if (id == "super_sprint") {
        g_superRun = enabled;
        toggleSuperRun(enabled);
    } else if (id == "aim_stability") {
        PED::SET_PED_ACCURACY(ped, enabled ? 100 : 50);
    } else if (id == "weapon_damage") {
        PED::SET_PED_TO_PLAYER_WEAPON_DAMAGE_MODIFIER(
            ped, enabled ? 3.f : 1.f
        );
    } else if (id == "invisibility") {
        g_invisible = enabled;
        toggleInvisible(enabled);
    } else if (id == "transparency") {
        if (enabled)
            ENTITY::SET_ENTITY_ALPHA(ped, 120, FALSE);
        else
            ENTITY::RESET_ENTITY_ALPHA(ped);
    } else if (id == "infinite_ammo") {
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(
            ped, enabled ? TRUE : FALSE
        );
    } else if (id == "never_wanted") {
        g_neverWanted = enabled;
        toggleNeverWanted(enabled);
    } else if (id == "lock_wanted" ||
               id == "disable_dispatch") {
        if (enabled) {
            PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ped, TRUE);
            PLAYER::SET_MAX_WANTED_LEVEL(
                id == "lock_wanted"
                    ? PLAYER::GET_PLAYER_WANTED_LEVEL(ped)
                    : 0
            );
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
        } else {
            PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(ped, FALSE);
            PLAYER::SET_MAX_WANTED_LEVEL(5);
        }
    } else if (id == "disable_helicopters" ||
               id == "disable_search") {
        PLAYER::SET_POLICE_IGNORE_PLAYER(ped, enabled);
    } else if (id == "freeze_player") {
        ENTITY::FREEZE_ENTITY_POSITION(
            ped, enabled ? TRUE : FALSE
        );
    } else if (id == "super_jump") {
        g_superJump = enabled;
        g_jumpBoosted = false;
    } else {
        return false;
    }

    return true;
}

bool playerActionCallback(const std::string& id) {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid())
        return false;

    if (id == "remove_wanted" || id == "clear_pursuit") {
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
    } else if (id == "custom_wanted") {
        PLAYER::SET_MAX_WANTED_LEVEL(5);
        PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(ped, 3);
    } else if (id == "waypoint_tp") {
        teleportWaypoint();
    } else if (id == "heal_player") {
        ENTITY::SET_ENTITY_HEALTH(
            ped,
            ENTITY::GET_ENTITY_MAX_HEALTH(ped, FALSE),
            Entity{},
            FALSE,
            FALSE
        );
    } else if (id == "restore_armor") {
        for (int i = 0; i < 6; ++i) {
            const float max =
                PED::VI_GET_PED_VITAL_MAX(ped, i);

            if (max > 0.f)
                PED::VI_SET_PED_VITAL(ped, max, i);
        }
    } else if (id == "launch_up") {
        ENTITY::SET_ENTITY_VELOCITY(
            ped, vec(0.f, 0.f, 25.f)
        );
    } else if (id == "launch_forward") {
        Vector3 forward =
            ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);

        ENTITY::SET_ENTITY_VELOCITY(
            ped,
            vec(forward.x * 30.f, forward.y * 30.f, 8.f)
        );
    } else if (id == "save_position") {
        g_savedPosition =
            ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        g_hasSavedPosition = true;
        showNotification("Player position saved");
    } else if (id == "load_position") {
        if (!g_hasSavedPosition) {
            showNotification("No saved position");
            return false;
        }

        ENTITY::SET_ENTITY_COORDS(
            ped,
            g_savedPosition,
            FALSE,
            FALSE,
            FALSE,
            FALSE,
            -1.f
        );
        showNotification("Player position restored");
    } else if (id == "reset_all") {
        return true;
    } else {
        return false;
    }

    return true;
}

// ============================================================
// VEHICLE MODS
// ============================================================

void toggleVehicleGod(bool enabled) {
    if (!enabled) {
        if (g_vehicleGodVehicle.valid() &&
            ENTITY::DOES_ENTITY_EXIST(g_vehicleGodVehicle)) {
            ENTITY::SET_ENTITY_INVINCIBLE(
                g_vehicleGodVehicle, FALSE
            );
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(
                g_vehicleGodVehicle, TRUE
            );
        }

        g_vehicleGodVehicle = Vehicle{};
        return;
    }

    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    Vehicle vehicle =
        PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);

    if (!ENTITY::DOES_ENTITY_EXIST(vehicle)) {
        if (g_vehicleGodVehicle.valid() &&
            g_vehicleGodVehicle != vehicle &&
            ENTITY::DOES_ENTITY_EXIST(g_vehicleGodVehicle)) {
            ENTITY::SET_ENTITY_INVINCIBLE(
                g_vehicleGodVehicle, FALSE
            );
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(
                g_vehicleGodVehicle, TRUE
            );
        }

        g_vehicleGodVehicle = Vehicle{};
        return;
    }

    if (g_vehicleGodVehicle.valid() &&
        g_vehicleGodVehicle != vehicle &&
        ENTITY::DOES_ENTITY_EXIST(g_vehicleGodVehicle)) {
        ENTITY::SET_ENTITY_INVINCIBLE(
            g_vehicleGodVehicle, FALSE
        );
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(
            g_vehicleGodVehicle, TRUE
        );
    }

    g_vehicleGodVehicle = vehicle;
    ENTITY::SET_ENTITY_INVINCIBLE(
        vehicle, enabled ? TRUE : FALSE
    );
    ENTITY::SET_ENTITY_CAN_BE_DAMAGED(
        vehicle, enabled ? FALSE : TRUE
    );
}

void repairVehicle() {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    Vehicle vehicle =
        PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);

    if (!ENTITY::DOES_ENTITY_EXIST(vehicle)) {
        showNotification("You aren't in a vehicle!");
        return;
    }

    VEHICLE::SET_VEHICLE_FIXED(vehicle);
    VEHICLE::SET_VEHICLE_ENGINE_HEALTH(vehicle, 1000.f);
    VEHICLE::SET_VEHICLE_BODY_HEALTH(vehicle, 1000.f);
    VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(vehicle, 1000.f);

    showNotification("Vehicle repaired!");
}

void cleanVehicle() {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    Vehicle vehicle =
        PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);

    if (!ENTITY::DOES_ENTITY_EXIST(vehicle)) return;

    VEHICLE::SET_VEHICLE_DIRT_LEVEL(
        vehicle, 0.f
    );

    showNotification("Vehicle cleaned!");
}

void flipVehicle() {
    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    Vehicle vehicle =
        PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);

    if (!ENTITY::DOES_ENTITY_EXIST(vehicle)) return;

    Vector3 pos = ENTITY::GET_ENTITY_COORDS(
        vehicle, TRUE
    );

    ENTITY::SET_ENTITY_ROTATION(
        vehicle,
        vec(0.f, 0.f, ENTITY::GET_ENTITY_HEADING(vehicle)),
        2, TRUE
    );

    ENTITY::SET_ENTITY_COORDS(
        vehicle,
        vec(pos.x, pos.y, pos.z + 1.f),
        FALSE, FALSE, FALSE, FALSE, -1.f
    );

    showNotification("Vehicle flipped!");
}

// ============================================================
// WORLD MODS
// ============================================================

void weatherClear() {
    MISC::SET_WEATHER_TYPE(
        joaat("sunny"), TRUE, FALSE, TRUE, 0.f, FALSE, FALSE
    );
    showNotification("Weather: Clear");
}

void weatherSunny() {
    MISC::SET_WEATHER_TYPE(
        joaat("highpressure"), TRUE, FALSE, TRUE, 0.f, FALSE, FALSE
    );
    showNotification("Weather: Extra Sunny");
}

void weatherRain() {
    MISC::SET_WEATHER_TYPE(
        joaat("am_heavyrain"), TRUE, FALSE, TRUE, 0.f, FALSE, FALSE
    );
    showNotification("Weather: Rain");
}

void weatherThunder() {
    MISC::SET_WEATHER_TYPE(
        joaat("am_thunder_storm"), TRUE, FALSE, TRUE, 0.f, FALSE, FALSE
    );
    showNotification("Weather: Thunder");
}

void weatherSnow() {
    MISC::SET_WEATHER_TYPE(
        joaat("hurricane"), TRUE, FALSE, TRUE, 0.f, FALSE, FALSE
    );
    showNotification("Weather: Hurricane");
}

void weatherFog() {
    MISC::SET_WEATHER_TYPE(
        joaat("fog"), TRUE, FALSE, TRUE, 0.f, FALSE, FALSE
    );
    showNotification("Weather: Foggy");
}

void toggleSlowMotion(bool enabled) {
    MISC::SET_TIME_SCALE(
        enabled ? 0.5f : 1.f
    );
}

// ============================================================
// TELEPORT
// ============================================================

void teleportWaypoint() {
    if (!HUD::IS_WAYPOINT_ACTIVE()) {
        showNotification("No waypoint found!");
        return;
    }

    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    Vector3 pos = MAP::_GET_WAYPOINT_COORDS();

    ENTITY::SET_ENTITY_COORDS(
        ped,
        vec(pos.x, pos.y, std::max(pos.z, 10.f)),
        FALSE, FALSE, FALSE, FALSE, -1.f
    );

    showNotification("Waypoint teleport requested");
}

// ============================================================
// MOD REGISTRATION
// ============================================================

#define TOGGLE(name, desc, state, callback) \
    { name, desc, ModType::Toggle, &state, callback, nullptr }

#define ACTION(name, desc, callback) \
    { name, desc, ModType::Action, nullptr, nullptr, callback }

// PLAYER

// VEHICLE

Mod vehicleMods[] = {
    TOGGLE("Vehicle God Mode", "Protect your current vehicle.", g_vehicleGod, toggleVehicleGod),
    ACTION("Repair Vehicle", "Repair your current vehicle.", repairVehicle),
    ACTION("Clean Vehicle", "Remove vehicle dirt.", cleanVehicle),
    ACTION("Flip Vehicle", "Reset vehicle orientation.", flipVehicle),
};

// WORLD

Mod worldMods[] = {
    TOGGLE("Slow Motion", "Slow down game time.", g_slowMotion, toggleSlowMotion),
    ACTION("Clear Weather", "Set clear weather.", weatherClear),
    ACTION("Extra Sunny", "Set sunny weather.", weatherSunny),
    ACTION("Rain", "Set rainy weather.", weatherRain),
    ACTION("Thunder", "Set thunder weather.", weatherThunder),
    ACTION("Snow", "Set snowy weather.", weatherSnow),
    ACTION("Fog", "Set foggy weather.", weatherFog),
};

// FUN

Mod funMods[] = {
    ACTION("Flip Vehicle", "Flip your current vehicle.", flipVehicle),
    ACTION("Repair Vehicle", "Instant vehicle repair.", repairVehicle),
    ACTION("Clean Vehicle", "Clean your vehicle.", cleanVehicle),
};

// TELEPORT

Mod teleportMods[] = {
    ACTION("Waypoint", "Teleport to your map waypoint.", teleportWaypoint),
};

// SETTINGS

Mod settingsMods[] = {
    ACTION("Reset Menu", "Restore menu defaults.", []() {
        g_godMode = false;
        g_neverWanted = false;
        g_superRun = false;
        g_superJump = false;
        g_infiniteStamina = false;
        g_noRagdoll = false;
        g_invisible = false;
        g_vehicleGod = false;
        g_slowMotion = false;
        toggleGodMode(false);
        toggleNeverWanted(false);
        toggleSuperRun(false);
        toggleNoRagdoll(false);
        toggleInvisible(false);
        toggleVehicleGod(false);
        toggleSlowMotion(false);
        showNotification("Menu settings reset");
    }),
};

// ============================================================
// TAB REGISTRY
// ============================================================

#define COUNT(a) (sizeof(a) / sizeof(a[0]))

Tab tabs[] = {
    { "PLAYER", nullptr, 0, supermenu::Category::Player, true },
    { "VEHICLES", nullptr, 0, supermenu::Category::Vehicles, false, true },
    { "WEAPONS", nullptr, 0, supermenu::Category::Weapons, false, true },
    { "WORLD", nullptr, 0, supermenu::Category::World, false, true },
    { "VISUALS", nullptr, 0, supermenu::Category::Visuals, false, true },
    { "TELEPORT", nullptr, 0, supermenu::Category::Teleport, false, true },
    { "PROTECTION", nullptr, 0, supermenu::Category::Protection, false, true },
    { "SETTINGS", nullptr, 0, supermenu::Category::Settings, false, true },
    { "NPC", nullptr, 0, supermenu::Category::NPC, false, true },
};

constexpr int TAB_COUNT = (int)COUNT(tabs);

void registerFeatureModules() {
    supermenu::registry().clear();
    supermenu::registerPlayerMods();
    supermenu::registerVehicleMods();
    supermenu::registerWeaponMods();
    supermenu::registerWorldMods();
    supermenu::registerVisualMods();
    supermenu::registerTeleportMods();
    supermenu::registerProtectionMods();
    supermenu::registerSettingsMods();
    supermenu::registerWardrobeMods();
    auto& r = supermenu::registry();
    r.add(supermenu::makeToggle(
        "npc.esp", "NPC ESP",
        "Draw distance and labels for nearby NPCs.",
        supermenu::Category::NPC,
        [](bool value) {
            g_npcEsp = value;
            return true;
        }
    ));
    r.add(supermenu::makeToggle(
        "npc.labels", "NPC Name Labels",
        "Show nearby NPC labels and model information.",
        supermenu::Category::NPC,
        [](bool value) {
            g_npcLabels = value;
            return true;
        }
    ));
    r.add(supermenu::makeAction(
        "npc.bring_nearest", "Bring Nearest NPC",
        "Teleport the nearest nearby ped to the player.",
        supermenu::Category::NPC,
        [] {
            Ped player = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!player.valid()) return false;
            PED::GET_PED_NEARBY_PEDS(
                player,
                reinterpret_cast<Any>(g_nearbyPeds),
                -1
            );
            Vector3 playerPos = ENTITY::GET_ENTITY_COORDS(player, TRUE);
            for (Entity ped : g_nearbyPeds) {
                if (ped.valid() && ped != player &&
                    ENTITY::DOES_ENTITY_EXIST(ped)) {
                    ENTITY::SET_ENTITY_COORDS(
                        ped,
                        Vector3{playerPos.x + 2.f, playerPos.y, playerPos.z, 0.f},
                        FALSE, FALSE, FALSE, TRUE, -1.f
                    );
                    return true;
                }
            }
            return false;
        }
    ));
    r.add(supermenu::makeAction(
        "npc.teleport_nearest", "Teleport to Nearest NPC",
        "Move the player to the nearest nearby ped.",
        supermenu::Category::NPC,
        [] {
            Ped player = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!player.valid()) return false;
            PED::GET_PED_NEARBY_PEDS(
                player,
                reinterpret_cast<Any>(g_nearbyPeds),
                -1
            );
            for (Entity ped : g_nearbyPeds) {
                if (ped.valid() && ped != player &&
                    ENTITY::DOES_ENTITY_EXIST(ped)) {
                    Vector3 position = ENTITY::GET_ENTITY_COORDS(ped, TRUE);
                    ENTITY::SET_ENTITY_COORDS(
                        player, position,
                        FALSE, FALSE, FALSE, TRUE, -1.f
                    );
                    return true;
                }
            }
            return false;
        }
    ));
    r.add(supermenu::makeAction(
        "npc.kill_nearest", "Kill Nearest NPC",
        "Set health of the nearest nearby ped to zero.",
        supermenu::Category::NPC,
        [] {
            Ped player = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!player.valid()) return false;
            PED::GET_PED_NEARBY_PEDS(
                player,
                reinterpret_cast<Any>(g_nearbyPeds),
                -1
            );
            for (Entity ped : g_nearbyPeds) {
                if (ped.valid() && ped != player &&
                    ENTITY::DOES_ENTITY_EXIST(ped)) {
                    ENTITY::SET_ENTITY_HEALTH(ped, 0, Entity{}, FALSE, FALSE);
                    return true;
                }
            }
            return false;
        }
    ));
    r.add(supermenu::makeAction(
        "npc.freeze_nearest", "Freeze Nearest NPC",
        "Freeze the nearest nearby ped.",
        supermenu::Category::NPC,
        [] {
            Ped player = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!player.valid()) return false;
            PED::GET_PED_NEARBY_PEDS(
                player,
                reinterpret_cast<Any>(g_nearbyPeds),
                -1
            );
            for (Entity ped : g_nearbyPeds) {
                if (ped.valid() && ped != player &&
                    ENTITY::DOES_ENTITY_EXIST(ped)) {
                    ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
                    return true;
                }
            }
            return false;
        }
    ));
    supermenu::loadRegistrySettings();
    supermenu::MenuAppearance& appearance =
        supermenu::menuAppearance();
    setOverlayFont(
        appearance.fontIndex >= 0 &&
        appearance.fontIndex < fontCatalogCount
            ? fontCatalog[appearance.fontIndex].name
            : "Segoe UI"
    );
    setOverlayFontScale(appearance.fontScale);
    setOverlayFontWeight(appearance.fontWeight);
}

void initializePlayerMods() {
    player_mods::initialize();
    player_mods::setToggleCallback(playerToggleCallback);
    player_mods::setActionCallback(playerActionCallback);

    const char* supported[] = {
        "god_mode",
        "infinite_health",
        "infinite_stamina",
        "aim_stability",
        "weapon_damage",
        "auto_health",
        "super_sprint",
        "no_ragdoll",
        "super_run",
        "super_jump",
        "invisibility",
        "transparency",
        "infinite_ammo",
        "never_wanted",
        "remove_wanted",
        "lock_wanted",
        "custom_wanted",
        "disable_dispatch",
        "disable_helicopters",
        "disable_search",
        "freeze_player",
        "launch_up",
        "launch_forward",
        "waypoint_tp",
        "save_position",
        "load_position",
        "heal_player",
        "restore_armor",
        "clear_pursuit",
        "reset_all"
    };

    for (const char* id : supported)
        player_mods::setAvailable(id, true);
}

void rebuildPlayerItems() {
    if (g_searchMode) {
        if (!g_searchQuery.empty()) {
            g_searchHistory.erase(
                std::remove(
                    g_searchHistory.begin(),
                    g_searchHistory.end(),
                    g_searchQuery
                ),
                g_searchHistory.end()
            );
            g_searchHistory.insert(
                g_searchHistory.begin(),
                g_searchQuery
            );
            if (g_searchHistory.size() > 20)
                g_searchHistory.resize(20);
        }
        g_playerItems = player_mods::search(g_searchQuery);
        g_playerItems.erase(
            std::remove_if(
                g_playerItems.begin(),
                g_playerItems.end(),
                [](size_t index) {
                    return !player_mods::getMods()[index].available;
                }
            ),
            g_playerItems.end()
        );
        return;
    }

    g_playerItems.clear();
    for (size_t i = 0;
         i < player_mods::getMods().size();
         ++i) {
        g_playerItems.push_back(i);
    }

    if (g_favoritesOnly) {
        g_playerItems.erase(
            std::remove_if(
                g_playerItems.begin(),
                g_playerItems.end(),
                [](size_t index) {
                    return g_favorites.find(
                        player_mods::getMods()[index].id
                    ) == g_favorites.end();
                }
            ),
            g_playerItems.end()
        );
    }

    g_playerItems.erase(
        std::remove_if(
            g_playerItems.begin(),
            g_playerItems.end(),
            [](size_t index) {
                return !player_mods::getMods()[index].available;
            }
        ),
        g_playerItems.end()
    );
}

void rebuildRegistryItems(const Tab& tab) {
    if (g_searchMode) {
        g_registryItems.clear();
        for (supermenu::Feature& feature : supermenu::registry().all()) {
            g_registryItems.push_back(&feature);
        }
    } else {
        g_registryItems =
            supermenu::registry().byCategory(tab.category);
    }

    if (!g_searchMode) {
        std::vector<std::string> submenuPrefixes;
        for (supermenu::Feature& feature :
             supermenu::registry().all()) {
            if (!feature.submenuPrefix.empty())
                submenuPrefixes.push_back(feature.submenuPrefix);
        }

        g_registryItems.erase(
            std::remove_if(
                g_registryItems.begin(),
                g_registryItems.end(),
                [&](supermenu::Feature* feature) {
                    if (g_submenuPrefix.empty())
                        return false;

                    if (feature->id.rfind(g_submenuPrefix, 0) != 0)
                        return true;
                    const std::string rest =
                        feature->id.substr(g_submenuPrefix.size());
                    return rest.find('.') != std::string::npos;
                }
            ),
            g_registryItems.end()
        );

        if (g_submenuPrefix.empty()) {
            g_registryItems.erase(
                std::remove_if(
                    g_registryItems.begin(),
                    g_registryItems.end(),
                    [&](supermenu::Feature* feature) {
                        for (const std::string& prefix :
                             submenuPrefixes) {
                            if (feature->id.rfind(prefix, 0) == 0)
                                return true;
                        }
                        return false;
                    }
                ),
                g_registryItems.end()
            );
        }
    }

    if (g_searchMode && !g_searchQuery.empty()) {
        auto lower = [](std::string text) {
            std::transform(
                text.begin(),
                text.end(),
                text.begin(),
                [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                }
            );
            return text;
        };
        const std::string query = lower(g_searchQuery);
        g_registryItems.erase(
            std::remove_if(
                g_registryItems.begin(),
                g_registryItems.end(),
                [&](supermenu::Feature* feature) {
                    if (lower(feature->name).find(query) !=
                        std::string::npos ||
                        lower(feature->description).find(query) !=
                            std::string::npos ||
                        lower(feature->id).find(query) !=
                            std::string::npos)
                        return false;
                    for (const std::string& alias : feature->aliases)
                        if (lower(alias).find(query) != std::string::npos)
                            return false;
                    return true;
                }
            ),
            g_registryItems.end()
        );
        std::stable_sort(
            g_registryItems.begin(),
            g_registryItems.end(),
            [&](supermenu::Feature* left,
                supermenu::Feature* right) {
                const std::string l = lower(left->name);
                const std::string r = lower(right->name);
                const bool le = l == query;
                const bool re = r == query;
                if (le != re) return le;
                const bool lp = l.find(query) == 0;
                const bool rp = r.find(query) == 0;
                if (lp != rp) return lp;
                return l < r;
            }
        );
    }

    if (g_favoritesOnly) {
        g_registryItems.erase(
            std::remove_if(
                g_registryItems.begin(),
                g_registryItems.end(),
                [](supermenu::Feature* feature) {
                    return !feature->favorite;
                }
            ),
            g_registryItems.end()
        );
    }

    g_registryItems.erase(
        std::remove_if(
            g_registryItems.begin(),
            g_registryItems.end(),
            [](supermenu::Feature* feature) {
                return !feature->available;
            }
        ),
        g_registryItems.end()
    );

    if (!g_searchMode) {
        std::vector<std::string> groupOrder;
        for (const supermenu::Feature* feature : g_registryItems) {
            if (!feature->group.empty() &&
                std::find(groupOrder.begin(), groupOrder.end(), feature->group) ==
                    groupOrder.end()) {
                groupOrder.push_back(feature->group);
            }
        }
        auto groupRank = [&](const std::string& group) -> size_t {
            if (group.empty()) return 0;
            auto it = std::find(groupOrder.begin(), groupOrder.end(), group);
            return it == groupOrder.end()
                ? groupOrder.size() + 1
                : static_cast<size_t>(it - groupOrder.begin()) + 1;
        };
        std::stable_sort(
            g_registryItems.begin(),
            g_registryItems.end(),
            [&](const supermenu::Feature* left,
                const supermenu::Feature* right) {
                const size_t lr = groupRank(left->group);
                const size_t rr = groupRank(right->group);
                if (lr != rr)
                    return lr < rr;
                return left->name < right->name;
            }
        );
    }
}

int currentItemCount(const Tab& tab) {
    if (tab.registry)
        return static_cast<int>(g_registryItems.size());

    return tab.player
        ? static_cast<int>(g_playerItems.size())
        : tab.count;
}

const char* currentItemName(const Tab& tab, int index) {
    if (tab.registry)
        return g_registryItems[index]->name.c_str();

    if (!tab.player)
        return tab.mods[index].name;

    return player_mods::getMods()[
        g_playerItems[index]
    ].name.c_str();
}

const char* currentItemDescription(const Tab& tab, int index) {
    if (tab.registry)
        return g_registryItems[index]->description.c_str();

    if (!tab.player)
        return tab.mods[index].description;

    return player_mods::getMods()[
        g_playerItems[index]
    ].description.c_str();
}

bool currentItemAvailable(const Tab& tab, int index) {
    if (tab.registry)
        return g_registryItems[index]->available;

    if (!tab.player)
        return true;

    return player_mods::getMods()[
        g_playerItems[index]
    ].available;
}

bool currentItemFavorite(const Tab& tab, int index) {
    if (tab.registry)
        return g_registryItems[index]->favorite;

    if (!tab.player)
        return false;

    const auto& mod =
        player_mods::getMods()[g_playerItems[index]];

    return g_favorites.find(mod.id) != g_favorites.end();
}

bool currentItemToggle(
    const Tab& tab,
    int index,
    bool& enabled
) {
    if (tab.registry) {
        auto* feature = g_registryItems[index];
        if (feature->type != supermenu::FeatureType::Toggle)
            return false;
        enabled = feature->enabled;
        return true;
    }

    if (!tab.player)
        return false;

    const auto& mod =
        player_mods::getMods()[g_playerItems[index]];

    if (mod.type != player_mods::Type::Toggle)
        return false;

    enabled = mod.enabled;
    return true;
}

// ============================================================
// INPUT
// ============================================================

void menuKeyHandler(
    DWORD key, WORD, BYTE, BOOL,
    BOOL, BOOL wasDownBefore, BOOL isUpNow
) {
    if (key == KEY_MENU) {
        if (isUpNow)
            return;
        if (wasDownBefore)
            return;
        g_menuOpen = !g_menuOpen;
        g_menuDirty = true;
        g_menuOpenAnim = g_menuOpen ? 0.f : g_menuOpenAnim;
        return;
    }

    if (key == VK_GAMEPAD_VIEW) {
        g_viewHeld = !isUpNow;
        return;
    }
    if (key == VK_GAMEPAD_Y && g_viewHeld) {
        g_menuOpen = !g_menuOpen;
        g_menuDirty = true;
        g_menuOpenAnim = g_menuOpen ? 0.f : g_menuOpenAnim;
        return;
    }

    if (!g_menuOpen)
        return;

    if (g_searchMode) {
        if (key == VK_BACK) {
            if (!g_searchQuery.empty())
                g_searchQuery.pop_back();
        } else if (key == VK_ESCAPE) {
            g_searchMode = false;
            g_searchQuery.clear();
        } else if ((key >= 'A' && key <= 'Z') ||
                   (key >= '0' && key <= '9') ||
                   key == VK_SPACE) {
            if (g_searchQuery.size() < 32)
                g_searchQuery.push_back(
                    char(key == VK_SPACE ? ' ' : key)
                );
        }
        g_pressSearch = true;
        return;
    }

    if (key == VK_GAMEPAD_DPAD_UP || key == KEY_UP || key == VK_NUMPAD8) {
        g_navUpHeld = !isUpNow;
        if (!isUpNow)
            g_pressUp = true;
        return;
    }
    if (key == VK_GAMEPAD_DPAD_DOWN || key == KEY_DOWN || key == VK_NUMPAD2) {
        g_navDownHeld = !isUpNow;
        if (!isUpNow)
            g_pressDown = true;
        return;
    }
    if (key == VK_GAMEPAD_DPAD_LEFT || key == KEY_LEFT) {
        if (isUpNow) {
            g_navLeftHeld = false;
            g_sliderLeftRepeat.reset();
            g_leftWasHeld = false;
            return;
        }
        if (wasDownBefore)
            return;
        g_pressLeft = true;
        g_leftWasHeld = g_sliderEditMode;
        g_sliderHoldStart = g_sliderEditMode ? GetTickCount64() : 0;
        return;
    }
    if (key == VK_GAMEPAD_DPAD_RIGHT || key == KEY_RIGHT) {
        if (isUpNow) {
            g_navRightHeld = false;
            g_sliderRightRepeat.reset();
            g_rightWasHeld = false;
            return;
        }
        if (wasDownBefore)
            return;
        g_pressRight = true;
        g_rightWasHeld = g_sliderEditMode;
        g_sliderHoldStart = g_sliderEditMode ? GetTickCount64() : 0;
        return;
    }
    if (key == VK_GAMEPAD_LEFT_SHOULDER || key == VK_PRIOR) {
        if (isUpNow || wasDownBefore)
            return;
        g_pressLeft = true;
        return;
    }
    if (key == VK_GAMEPAD_RIGHT_SHOULDER || key == VK_NEXT) {
        if (isUpNow || wasDownBefore)
            return;
        g_pressRight = true;
        return;
    }
    if (key == VK_GAMEPAD_A || key == KEY_SELECT || key == VK_NUMPAD5) {
        if (isUpNow || wasDownBefore)
            return;
        g_pressSelect = true;
        return;
    }
    if (key == VK_GAMEPAD_B || key == VK_BACK || key == VK_ESCAPE || key == VK_NUMPAD0) {
        if (isUpNow || wasDownBefore)
            return;
        if (g_sliderEditMode) {
            g_sliderEditMode = false;
            g_navLeftHeld = false;
            g_navRightHeld = false;
            g_sliderHoldStart = 0;
            showNotification("Slider saved");
            return;
        }
        if (!g_submenuPrefix.empty()) {
            g_submenuStack.pop_back();
            g_submenuPrefix = g_submenuStack.empty()
                ? std::string{}
                : g_submenuStack.back();
            g_menuDirty = true;
            g_selected = g_categoryCursor[g_tab];
            g_scroll = g_categoryScroll[g_tab];
        } else {
            g_menuOpen = false;
        }
        return;
    }
    if (key == VK_GAMEPAD_X || key == KEY_FAVORITE) {
        g_pressFavorite = true;
        return;
    }
    if (key == VK_GAMEPAD_Y || key == KEY_SEARCH) {
        g_searchMode = true;
        g_searchQuery.clear();
        g_pressSearch = true;
        return;
    }
    if (key == KEY_FAVORITES_VIEW) {
        g_favoritesOnly = !g_favoritesOnly;
        g_pressSearch = true;
        return;
    }
}

void changeTab(int direction) {
    const ULONGLONG now = GetTickCount64();
    if (g_lastTabSwitch &&
        now - g_lastTabSwitch < 160)
        return;
    g_lastTabSwitch = now;

    g_categoryCursor[g_tab] = g_selected;
    g_categoryScroll[g_tab] = g_scroll;
    g_tab = (g_tab + direction + TAB_COUNT) % TAB_COUNT;

    g_selected = g_categoryCursor[g_tab];
    g_scroll = g_categoryScroll[g_tab];
    g_animatedSelected = 0.f;
    g_submenuPrefix.clear();
    g_submenuStack.clear();
    g_sliderEditMode = false;
    g_navLeftHeld = false;
    g_navRightHeld = false;
    g_menuDirty = true;
}

int tabForCategory(supermenu::Category category) {
    for (int i = 0; i < TAB_COUNT; ++i)
        if (tabs[i].category == category)
            return i;
    return g_tab;
}

void disableMenuGameInput() {
    if (!g_menuOpen)
        return;
    blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
}

void handleMenuInput() {
    disableMenuGameInput();

    const ULONGLONG now = GetTickCount64();
    const supermenu::NavigationPreferences& nav =
        supermenu::navigationPreferences();
    auto repeatHeld = [&](bool held, ULONGLONG& repeatAt, bool& press) {
        if (!held)
            return;
        if (!repeatAt)
            repeatAt = now + static_cast<ULONGLONG>(nav.repeatInitialMs);
        if (now >= repeatAt) {
            press = true;
            repeatAt = now +
                static_cast<ULONGLONG>(nav.repeatIntervalMs);
        }
    };
    if (g_navUpHeld) repeatHeld(true, g_navRepeatAt[0], g_pressUp);
    if (!g_navUpHeld) g_navRepeatAt[0] = 0;
    if (g_navDownHeld) repeatHeld(true, g_navRepeatAt[1], g_pressDown);
    if (!g_navDownHeld) g_navRepeatAt[1] = 0;
    if (g_sliderEditMode) {
        if (g_leftWasHeld && g_sliderLeftRepeat.update(true))
            g_pressLeft = true;
        if (g_rightWasHeld && g_sliderRightRepeat.update(true))
            g_pressRight = true;
        if (!g_leftWasHeld)
            g_sliderLeftRepeat.reset();
        if (!g_rightWasHeld)
            g_sliderRightRepeat.reset();
    } else {
        g_sliderLeftRepeat.reset();
        g_sliderRightRepeat.reset();
        g_leftWasHeld = false;
        g_rightWasHeld = false;
    }

    if (g_pressSearch) {
        g_menuDirty = true;
        g_selected = 0;
        g_scroll = 0;
        g_animatedSelected = 0.f;
        g_pressSearch = false;
    }

    if (g_pressLeft) {
        if (g_sliderEditMode) {
            Tab& tab = tabs[g_tab];
            if (tab.registry &&
                g_selected >= 0 &&
                g_selected < static_cast<int>(g_registryItems.size())) {
                supermenu::Feature* feature =
                    g_registryItems[g_selected];
                if (feature->type == supermenu::FeatureType::Slider) {
                    feature->value =
                        std::max(
                            1.f,
                            feature->value - 1.f
                        );
                    supermenu::registry().setValue(
                        *feature,
                        feature->value
                    );
                }
            }
        } else {
            changeTab(-1);
        }
        g_pressLeft = false;
    }

    if (g_pressRight) {
        if (g_sliderEditMode) {
            Tab& tab = tabs[g_tab];
            if (tab.registry &&
                g_selected >= 0 &&
                g_selected < static_cast<int>(g_registryItems.size())) {
                supermenu::Feature* feature =
                    g_registryItems[g_selected];
                if (feature->type == supermenu::FeatureType::Slider) {
                    feature->value =
                        std::min(
                            feature->maxValue,
                            feature->value + 1.f
                        );
                    supermenu::registry().setValue(
                        *feature,
                        std::max(1.f, feature->value)
                    );
                }
            }
        } else {
            changeTab(1);
        }
        g_pressRight = false;
    }

    Tab& tab = tabs[g_tab];
    if (g_menuDirty) {
        rebuildPlayerItems();
        rebuildRegistryItems(tab);
        g_menuDirty = false;
    }
    const int count = currentItemCount(tab);

    if (count <= 0) {
        g_selected = 0;
        g_scroll = 0;
        g_pressUp = g_pressDown =
            g_pressSelect = g_pressFavorite = false;
        return;
    }

    if (g_selected >= count)
        g_selected = count - 1;

    if (g_pressUp) {
        g_selected--;

        if (g_selected < 0) {
            g_selected = supermenu::navigationPreferences().wrapAround
                ? count - 1
                : 0;
        }

        g_pressUp = false;
    }

    if (g_pressDown) {
        g_selected++;

        if (g_selected >= count) {
            g_selected = supermenu::navigationPreferences().wrapAround
                ? 0
                : count - 1;
        }

        g_pressDown = false;
    }

    if (g_pressSelect) {
        bool executed = false;

        if (tab.registry) {
            auto* feature = g_registryItems[g_selected];

            if (feature->type == supermenu::FeatureType::Slider) {
                g_sliderEditMode = !g_sliderEditMode;
                g_navLeftHeld = false;
                g_navRightHeld = false;
                g_sliderHoldStart = 0;
                g_sliderLeftRepeat.reset();
                g_sliderRightRepeat.reset();
                g_leftWasHeld = false;
                g_rightWasHeld = false;
                showNotification(
                    g_sliderEditMode
                        ? "Slider selected: use Left/Right"
                        : "Slider saved"
                );
                g_pressSelect = false;
            } else {
                if (g_searchMode) {
                    g_tab = tabForCategory(feature->category);
                    g_searchMode = false;
                    g_searchQuery.clear();
                    g_submenuPrefix.clear();
                    g_submenuStack.clear();
                    g_categoryCursor[g_tab] = 0;
                    g_categoryScroll[g_tab] = 0;
                    g_menuDirty = true;
                    rebuildRegistryItems(tabs[g_tab]);
                    for (size_t i = 0; i < g_registryItems.size(); ++i) {
                        if (g_registryItems[i]->id == feature->id) {
                            g_selected = static_cast<int>(i);
                            g_categoryCursor[g_tab] = g_selected;
                            break;
                        }
                    }
                    showNotification("Opened feature");
                    executed = true;
                } else if (!feature->available) {
                    showNotification(
                        feature->unavailableReason.empty()
                            ? "Feature unavailable"
                            : feature->unavailableReason.c_str()
                    );
                } else if (!feature->submenuPrefix.empty()) {
                    g_categoryCursor[g_tab] = g_selected;
                    g_categoryScroll[g_tab] = g_scroll;
                    g_submenuPrefix = feature->submenuPrefix;
                    g_submenuStack.push_back(g_submenuPrefix);
                    g_menuDirty = true;
                    g_selected = 0;
                    g_scroll = 0;
                    executed = true;
                } else if (feature->type ==
                           supermenu::FeatureType::Toggle) {
                    executed =
                        supermenu::registry().toggle(*feature);
                } else {
                    executed =
                        supermenu::registry().execute(*feature);
                }
            }
        } else if (tab.player) {
            player_mods::Mod& playerMod =
                player_mods::getMods()[
                    g_playerItems[g_selected]
                ];

            if (!playerMod.available) {
                showNotification(
                    "Feature unavailable on current SDK"
                );
            } else if (playerMod.type ==
                       player_mods::Type::Toggle) {
                executed = player_mods::toggle(
                    g_playerItems[g_selected]
                );
            } else {
                executed = player_mods::execute(
                    g_playerItems[g_selected]
                );
            }
        } else {
            Mod& mod = tab.mods[g_selected];

            if (mod.type == ModType::Toggle && mod.state) {
                *mod.state = !*mod.state;

                if (mod.toggle)
                    mod.toggle(*mod.state);

                executed = true;
            } else if (mod.type == ModType::Action &&
                       mod.action) {
                mod.action();
                executed = true;
            }
        }

        if (executed) {
            if (tab.registry) {
                const std::string id =
                    g_registryItems[
                        std::min(g_selected,
                            static_cast<int>(
                                g_registryItems.size()) - 1)
                    ]->id;
                g_recentFeatureIds.erase(
                    std::remove(
                        g_recentFeatureIds.begin(),
                        g_recentFeatureIds.end(),
                        id
                    ),
                    g_recentFeatureIds.end()
                );
                g_recentFeatureIds.insert(
                    g_recentFeatureIds.begin(),
                    id
                );
                if (g_recentFeatureIds.size() > 20)
                    g_recentFeatureIds.resize(20);
            }
            showNotification("Selection applied");
        }

        g_pressSelect = false;
    }

    if (g_pressFavorite) {
        if (tab.registry) {
            auto* feature = g_registryItems[g_selected];
            feature->favorite = !feature->favorite;
        } else if (tab.player) {
            const auto& playerMod =
                player_mods::getMods()[
                    g_playerItems[g_selected]
                ];

            if (g_favorites.erase(playerMod.id) == 0)
                g_favorites.insert(playerMod.id);
        }

        g_pressFavorite = false;
    }

    // Keep selected entry visible.

    if (g_selected < g_scroll)
        g_scroll = g_selected;

    if (g_selected >= g_scroll + MAX_VISIBLE)
        g_scroll = g_selected - MAX_VISIBLE + 1;

    g_categoryCursor[g_tab] = g_selected;
    g_categoryScroll[g_tab] = g_scroll;
}

// ============================================================
// DRAWING
// ============================================================

void roundedRect(
    float x, float y,
    float w, float h,
    uint32_t color
) {
    const int shape = supermenu::menuAppearance().shape;
    if (shape == 0) {
        drawRect(x, y, w, h, color);
        return;
    }

    const float rx = shape == 2
        ? std::min(h * 0.5f, w * 0.12f)
        : std::min(h * 0.28f, w * 0.035f);
    drawRect(x + rx, y, w - rx * 2.f, h, color);
    drawRect(x, y + rx, rx, h - rx * 2.f, color);
    drawRect(x + w - rx, y + rx, rx, h - rx * 2.f, color);
    for (int i = 0; i < 6; ++i) {
        const float band = rx * i / 6.f;
        const float next = rx * (i + 1) / 6.f;
        const float t = 1.f - (band + next) / (rx * 2.f);
        const float inset = rx * (1.f - std::sqrt(std::max(0.f, 1.f - t * t)));
        drawRect(x + inset, y + band, rx - inset, next - band, color);
        drawRect(x + w - rx, y + band, rx - inset, next - band, color);
        drawRect(x + inset, y + h - next, rx - inset, next - band, color);
        drawRect(x + w - rx, y + h - next, rx - inset, next - band, color);
    }
}

// Always-rounded rectangle (ignores the menu "shape" setting).
// Corners are drawn as thin strips that never overlap, so
// see-through colors stay clean. Radius is in screen height units.
void softRect(
    float x, float y,
    float w, float h,
    uint32_t color,
    float radius
) {
    const float ry = std::min(radius, h * 0.5f);
    const float rx = std::min(ry * 0.5625f, w * 0.5f);   // 16:9 correction
    if (ry <= 0.f || rx <= 0.f) {
        drawRect(x, y, w, h, color);
        return;
    }

    constexpr int STEPS = 8;
    const float bandH = ry / STEPS;

    for (int i = 0; i < STEPS; ++i) {
        const float t = 1.f - (i + 0.5f) / STEPS;
        const float inset =
            rx * (1.f - std::sqrt(std::max(0.f, 1.f - t * t)));
        const float bw = w - inset * 2.f;

        drawRect(x + inset, y + i * bandH, bw, bandH, color);
        drawRect(x + inset, y + h - (i + 1) * bandH, bw, bandH, color);
    }

    if (h - ry * 2.f > 0.f)
        drawRect(x, y + ry, w, h - ry * 2.f, color);
}

uint32_t withPulse(uint32_t color, float factor) {
    const int alpha =
        static_cast<int>((color & 0xFF) * factor);
    return (color & 0xFFFFFF00u) |
        static_cast<uint32_t>(std::clamp(alpha, 0, 255));
}

void drawPixelCar(
    float x, float y, float phase, uint32_t body
) {
    const float p = 0.003f;
    y += 0.0008f * std::sin(phase * 2.5f);
    drawRect(x + p, y, p * 10.f, p, 0x05070DFF);
    drawRect(x + p * 2, y - p, p * 8, p, body);
    drawRect(x + p * 4, y - p * 2, p * 4, p, body);
    drawRect(x + p * 4.5f, y - p * 1.8f,
        p * 1.3f, p * 0.7f, 0x58E8E8DD);
    drawRect(x + p * 6.2f, y - p * 1.8f,
        p * 1.3f, p * 0.7f, 0xFFB86BDD);
    drawRect(x + p * 2, y + p * 0.4f,
        p * 2, p * 1.2f, 0x090A0FFF);
    drawRect(x + p * 8, y + p * 0.4f,
        p * 2, p * 1.2f, 0x090A0FFF);
}

void drawPixelFlame(float x, float y, float phase) {
    const float p = 0.0025f;
    const float flicker =
        0.5f + 0.5f * std::sin(phase * 7.f);
    drawRect(x, y, p * 2, p * 2, 0xFF5C70FF);
    drawRect(x + p, y - p, p, p * 2.5f, 0xFF8A4CFF);
    drawRect(x + p * 0.5f,
        y - p * (1.5f + flicker),
        p, p * 2, 0xFFD36AFF);
    drawRect(x + p * 2.2f, y + p, p, p, 0xFF3AA7FF);
}

void drawPixelPalm(float x, float y, float phase) {
    const float p = 0.0025f;
    drawRect(x, y, p, p * 8, 0x7E4C38FF);
    drawRect(x - p * 3, y - p, p * 3, p, 0x36D9C3FF);
    drawRect(x + p, y - p, p * 3, p, 0x36D9C3FF);
    drawRect(x - p * 2, y - p * 2, p * 2, p, 0x52E4C8FF);
    drawRect(x + p, y - p * 2, p * 2, p, 0x52E4C8FF);
    drawRect(
        x - p * 0.5f,
        y - p * (2.f + 0.3f * std::sin(phase * 2.f)),
        p * 2, p, 0xFFB55AFF
    );
}

uint32_t menuAccentColor() {
    const supermenu::MenuAppearance& appearance =
        supermenu::menuAppearance();
    const uint32_t red =
        static_cast<uint32_t>(std::clamp(appearance.accentRed, 0.f, 1.f) * 255.f);
    const uint32_t green =
        static_cast<uint32_t>(std::clamp(appearance.accentGreen, 0.f, 1.f) * 255.f);
    const uint32_t blue =
        static_cast<uint32_t>(std::clamp(appearance.accentBlue, 0.f, 1.f) * 255.f);
    return (red << 24) | (green << 16) | (blue << 8) | 0xFFu;
}

void drawPresetTopArt(float x, float y, float w, float pulse) {
    const supermenu::MenuAppearance& appearance =
        supermenu::menuAppearance();
    const uint32_t accent = menuAccentColor();
    const uint32_t secondary =
        appearance.preset % 2
            ? 0x43E3D3FF
            : 0xA855F7FF;

    switch (appearance.preset) {
        case 0:
            drawPixelPalm(x + w - 0.184f, y + 0.052f, pulse);
            drawPixelCar(x + w - 0.143f, y + 0.066f, pulse, accent);
            break;
        case 1:
            drawPixelPalm(x + w - 0.150f, y + 0.052f, pulse);
            drawPixelFlame(x + w - 0.060f, y + 0.064f, pulse);
            break;
        case 2:
            drawPixelCar(x + w - 0.145f, y + 0.066f, pulse, accent);
            drawPixelCar(x + w - 0.095f, y + 0.066f, pulse + 1.2f, secondary);
            break;
        case 3:
        case 7:
            drawPixelFlame(x + w - 0.080f, y + 0.064f, pulse);
            drawPixelFlame(x + w - 0.050f, y + 0.068f, pulse + 1.f);
            break;
        default:
            drawPixelPalm(x + w - 0.184f, y + 0.052f, pulse);
            drawPixelCar(x + w - 0.143f, y + 0.066f, pulse, accent);
            drawPixelFlame(x + w - 0.050f, y + 0.064f, pulse);
            break;
    }
}

void drawNpcEsp() {
    if (!g_npcEsp)
        return;

    Ped player =
        PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
    if (!player.valid())
        return;

    Vector3 playerPosition =
        ENTITY::GET_ENTITY_COORDS(player, TRUE);

    for (Entity ped : g_nearbyPeds) {
        if (!ped.valid() || ped == player ||
            !ENTITY::DOES_ENTITY_EXIST(ped))
            continue;

        Vector3 position =
            ENTITY::GET_ENTITY_COORDS(ped, TRUE);
        float screenX = 0.f;
        float screenY = 0.f;
        if (!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(
                position,
                reinterpret_cast<Any>(&screenX),
                reinterpret_cast<Any>(&screenY)))
            continue;

        const float dx = position.x - playerPosition.x;
        const float dy = position.y - playerPosition.y;
        const float dz = position.z - playerPosition.z;
        const float distance =
            std::sqrt(dx * dx + dy * dy + dz * dz);

        drawRect(
            screenX - 0.003f,
            screenY - 0.012f,
            0.006f,
            0.024f,
            0xFF5C70AA
        );
        if (g_npcLabels) {
            char label[64];
            snprintf(
                label, sizeof(label),
                "NPC  %.0fm",
                distance
            );
            drawText(
                label,
                screenX,
                screenY - 0.018f,
                0.008f,
                0xFFFFFFFF,
                1
            );
        }

    }
}

void drawBlackHoleBackdrop(float pulse) {
    drawRect(0.f, 0.f, 1.f, 1.f, 0x02030AFF);
    drawRect(0.f, 0.f, 1.f, 0.055f, 0x070913F5);
    drawRect(0.f, 0.945f, 1.f, 0.055f, 0x070913F5);

    const float cx = 0.76f;
    const float cy = 0.50f;
    const float orbit = 0.018f +
        0.004f * std::sin(pulse * 0.75f);

    for (int i = 0; i < 18; ++i) {
        const float angle =
            pulse * (0.18f + (i % 3) * 0.025f) +
            i * 0.45f;
        const float radius = 0.035f + i * 0.004f;
        const float x =
            cx + std::cos(angle) * radius;
        const float y =
            cy + std::sin(angle) * orbit;
        const uint32_t color =
            i % 4 == 0
                ? 0x6D1C31C0
                : i % 3 == 0
                    ? 0xB33A55A0
                    : 0x20243AC0;
        drawRect(x, y, 0.0022f, 0.0022f, color);
    }

    drawRect(cx - 0.055f, cy - 0.006f,
        0.110f, 0.012f, 0x40101DFF);
    drawRect(cx - 0.040f, cy - 0.004f,
        0.080f, 0.008f, 0xC13A58B0);
    drawRect(cx - 0.020f, cy - 0.020f,
        0.040f, 0.040f, 0x000103FF);
    drawRect(cx - 0.012f, cy - 0.012f,
        0.024f, 0.024f, 0x000105FF);
    drawRect(cx - 0.004f, cy - 0.004f,
        0.008f, 0.008f, 0x090A10FF);
}

void drawAnimatedBlackHole(float x, float y,
                           float pulse) {
    drawRect(x - 0.004f, y - 0.004f,
        0.008f, 0.008f, 0x000104FF);
    const float offset =
        0.0015f * std::sin(pulse * 2.5f);
    drawRect(x - 0.012f, y - 0.002f,
        0.024f, 0.004f, 0xA52B45D0);
    drawRect(x - 0.002f + offset,
        y - 0.012f, 0.004f, 0.024f,
        0x6C1830D0);
}

void drawMenu() {
    if (!g_menuOpen) return;

    ULONGLONG now = GetTickCount64();

    float dt = g_lastFrame
        ? std::min(0.1f, float(now - g_lastFrame) / 1000.f)
        : 0.f;

    g_lastFrame = now;

    static float pulse = 0.f;
    const supermenu::NavigationPreferences& navPrefs =
        supermenu::navigationPreferences();

    g_menuOpenAnim += (1.f - g_menuOpenAnim) *
        (1.f - std::exp(
            -10.f * dt * navPrefs.animationSpeed));

    if (!navPrefs.reducedMotion)
        pulse += dt * 2.0f * navPrefs.animationSpeed;

    Tab& tab = tabs[g_tab];

    constexpr int VISIBLE = MAX_VISIBLE;

    const int itemCount = currentItemCount(tab);
    int visible = std::min(VISIBLE, itemCount);

    const float selectedLocal =
        float(std::clamp(
            g_selected - g_scroll, 0, visible - 1
        ));

    // ========================================================
    // LAYOUT (Menyoo-style)
    // ========================================================

    const supermenu::MenuAppearance& appearance =
        supermenu::menuAppearance();
    const float scale = std::clamp(appearance.size, 0.85f, 1.25f);
    supermenu::ui::Layout uiLayout = supermenu::ui::layout(scale);
    supermenu::ui::Typography type = supermenu::ui::typography(scale);
    const float w = uiLayout.width;
    const float x = MENU_X +
        (1.f - g_menuOpenAnim) * 0.010f;
    const float y = appearance.positionY;

    const float HEADER_H = uiLayout.header;
    const float SUB_H = uiLayout.category;
    const float ROW_H = uiLayout.row;
    const float FOOTER_H = uiLayout.footer;
    const float DESC_GAP = 0.004f * scale;
    const float DESC_H = uiLayout.description;

    const float subY    = y + HEADER_H;
    const float rowsY   = subY + SUB_H;
    const float listH   = ROW_H * visible;
    const float footerY = rowsY + listH;
    const float descY   = footerY + FOOTER_H + DESC_GAP;
    const float totalH  = HEADER_H + SUB_H + listH +
                          FOOTER_H + DESC_GAP + DESC_H;

    // ========================================================
    // COLORS
    // ========================================================

    const uint32_t ACCENT   = (appearance.preset == 0)
        ? 0xFF3D9AFFu   // hot pink, Vice City style
        : menuAccentColor();
    constexpr uint32_t BG       = 0x0B0818EA;   // deep midnight purple
    constexpr uint32_t BG_ALT   = 0x150F2AEA;   // alternate row shade
    constexpr uint32_t SUB_BG   = 0x1A1236F4;
    constexpr uint32_t SEL_BG   = 0xFFE6F2F5;   // soft pink highlight
    constexpr uint32_t SEL_TEXT = 0x1A0A24FF;
    constexpr uint32_t WHITE    = 0xFFFFFFFF;
    constexpr uint32_t TEXT     = 0xF4F0FFFF;
    constexpr uint32_t MUTED    = 0xA79FC4FF;
    constexpr uint32_t ON_COL   = 0x2EF2C4FF;   // neon teal
    constexpr uint32_t OFF_COL  = 0xFF6B81FF;
    constexpr uint32_t GLOW     = 0x36D9F2FF;   // cyan trim

    // Roundness controls: bigger CORNER = softer menu
    const float PAD    = 0.005f;
    const float CORNER = 0.012f;

    // Soft drop shadow
    softRect(x + 0.004f, y + 0.005f, w, totalH, 0x00000070, CORNER);
    softRect(x + 0.002f, y + 0.0025f, w, totalH, 0x00000050, CORNER);

    // Outer subtle border frame
    const uint32_t opacityAlpha =
        static_cast<uint32_t>(
            std::clamp(appearance.opacity, 0.20f, 1.f) * 255.f
        );
    const uint32_t panelColor =
        (BG & 0xFFFFFF00u) | opacityAlpha;
    softRect(
        x - 0.0015f,
        y - 0.0015f,
        w + 0.003f,
        totalH + 0.003f,
        (ACCENT & 0xFFFFFF00u) | 0x66u,
        CORNER + 0.0015f
    );
    softRect(x, y, w, totalH, panelColor, CORNER);

    // ========================================================
    // HEADER BANNER
    // ========================================================

    softRect(
        x + PAD, y + PAD, w - PAD * 2.f, HEADER_H - PAD,
        (ACCENT & 0xFFFFFF00u) | opacityAlpha,
        CORNER * 0.75f
    );

    const float trimX = x + PAD + 0.012f;
    const float trimW = w - (PAD + 0.012f) * 2.f;

    softRect(trimX, y + PAD + 0.002f, trimW, 0.002f, 0xFFFFFF40, 0.001f);   // top highlight
    softRect(trimX, y + HEADER_H - 0.006f, trimW, 0.0025f, GLOW, 0.0012f);  // cyan underline

    // Animated shimmer sweeping along the underline
    if (!navPrefs.reducedMotion) {
        const float segW = trimW * 0.14f;
        const float sweep = std::fmod(pulse * 0.16f, 1.25f) - 0.10f;
        const float px = trimX + sweep * trimW;
        if (px >= trimX && px + segW <= trimX + trimW)
            softRect(px, y + HEADER_H - 0.006f, segW, 0.0025f, 0xFFFFFFC0, 0.0012f);
    }

    // Tab strip: one pill per tab, current tab lit up
    {
        const float gap = 0.003f;
        const float segW = (trimW - gap * (TAB_COUNT - 1)) / float(TAB_COUNT);
        const float stripY = y + HEADER_H - 0.014f;
        for (int t = 0; t < TAB_COUNT; ++t) {
            softRect(
                trimX + t * (segW + gap), stripY,
                segW, 0.0035f,
                t == g_tab ? WHITE : 0xFFFFFF30,
                0.0018f
            );
        }
    }
    drawAnimatedBlackHole(
        x + w - 0.028f,
        y + 0.040f,
        pulse
    );

    std::string titleText = tabs[g_tab].name;
    if (g_searchMode) {
        titleText = "SEARCH";
    } else if (!g_submenuStack.empty()) {
        for (supermenu::Feature& feature : supermenu::registry().all()) {
            if (feature.submenuPrefix == g_submenuStack.back()) {
                titleText = feature.name;
                break;
            }
        }
    }

    drawText(
        titleText.c_str(),
        x + w * 0.5f,
        y + 0.018f,
        type.brand,
        WHITE,
        1
    );

    // ========================================================
    // SUBHEADER / BREADCRUMB BAR
    // ========================================================

    softRect(
        x + PAD, subY + 0.002f, w - PAD * 2.f, SUB_H - 0.004f,
        (SUB_BG & 0xFFFFFF00u) | opacityAlpha,
        CORNER * 0.5f
    );

    char breadcrumb[128];
    if (g_searchMode) {
        snprintf(breadcrumb, sizeof(breadcrumb), "SEARCH: %s_", g_searchQuery.c_str());
    } else if (g_favoritesOnly) {
        snprintf(breadcrumb, sizeof(breadcrumb), "%s  >  FAVORITES", tab.name);
    } else if (tab.player) {
        snprintf(breadcrumb, sizeof(breadcrumb), "PLAYER  >  ALL MODS");
    } else if (!g_submenuStack.empty()) {
        snprintf(breadcrumb, sizeof(breadcrumb), "%s  >  %s", tab.name, titleText.c_str());
    } else {
        snprintf(breadcrumb, sizeof(breadcrumb), "%02d  %s", g_tab + 1, tab.name);
    }

    drawText(
        breadcrumb,
        x + 0.008f,
        subY + 0.010f,
        type.section,
        ACCENT,
        0
    );

    char countText[32];
    snprintf(countText, sizeof(countText), "%d / %d", g_selected + 1, itemCount);
    drawText(
        countText,
        x + w - 0.008f,
        subY + 0.010f,
        type.section,
        MUTED,
        2
    );

    // ========================================================
    // HIGHLIGHTED ROW (exact alignment)
    // ========================================================

    if (navPrefs.reducedMotion) {
        g_animatedSelected = selectedLocal;
    } else {
        g_animatedSelected += (selectedLocal - g_animatedSelected) *
            (1.f - std::exp(-20.f * dt * navPrefs.animationSpeed));
        if (std::fabs(selectedLocal - g_animatedSelected) < 0.002f)
            g_animatedSelected = selectedLocal;
    }
    const float selectedY = rowsY + g_animatedSelected * ROW_H;
    softRect(
        x + PAD, selectedY + 0.001f, w - PAD * 2.f, ROW_H - 0.002f,
        (SEL_BG & 0xFFFFFF00u) | opacityAlpha,
        ROW_H * 0.5f                                         // full pill
    );
    softRect(
        x + PAD + 0.0008f, selectedY + ROW_H * 0.25f,
        0.002f, ROW_H * 0.5f, ACCENT, 0.001f                 // accent dot bar
    );

    // ========================================================
    // MOD LIST
    // ========================================================

    if (visible == 0) {
        softRect(
            x + PAD, rowsY, w - PAD * 2.f, ROW_H * 2.f,
            0x1A1236F4, CORNER * 0.6f
        );
        drawText(
            "NO ITEMS",
            x + w * 0.5f,
            rowsY + ROW_H,
            0.011f,
            MUTED,
            1
        );
    }

    for (int i = 0; i < visible; ++i) {
        const int index = i + g_scroll;
        if (index >= itemCount)
            break;

        Mod* legacyMod =
            (tab.player || tab.registry) ? nullptr : &tab.mods[index];

        const float rowY = rowsY + i * ROW_H;
        const bool selected = index == g_selected;
        const uint32_t rowTextCol = selected ? SEL_TEXT : TEXT;
        const uint32_t rowMutedCol = selected ? 0x5A3A58FF : MUTED;

        drawText(
            currentItemName(tab, index),
            x + 0.009f,
            rowY + 0.010f,
            type.feature,
            rowTextCol,
            0
        );

        bool enabled = false;
        const bool isToggle =
            tab.registry
                ? currentItemToggle(tab, index, enabled)
                : tab.player
                    ? currentItemToggle(tab, index, enabled)
                    : legacyMod->type == ModType::Toggle && legacyMod->state;

        if (!tab.player && !tab.registry && isToggle)
            enabled = *legacyMod->state;

        const bool isSubmenu =
            tab.registry && !g_registryItems[index]->submenuPrefix.empty();
        const bool isSlider =
            tab.registry && g_registryItems[index]->type == supermenu::FeatureType::Slider;

        if (!currentItemAvailable(tab, index)) {
            drawText("N/A", x + w - 0.009f, rowY + 0.010f, type.footer, OFF_COL, 2);
        } else if (isToggle) {
            const float trackW = 0.026f;
            const float trackH = 0.0105f;
            const float trackX = x + w - trackW - 0.011f;
            const float trackY = rowY + (ROW_H - trackH) * 0.5f;
            const float knob = trackH - 0.003f;
            const float knobW = knob * 0.5625f;              // round, not oval
            softRect(trackX, trackY, trackW, trackH,
                     enabled ? ON_COL : 0x4A4268FF, trackH * 0.5f);
            softRect(
                enabled ? trackX + trackW - knobW - 0.002f : trackX + 0.002f,
                trackY + 0.0015f, knobW, knob, WHITE, knob * 0.5f);
        } else if (isSlider) {
            char valueText[24];
            snprintf(valueText, sizeof(valueText), "< %.2f >", g_registryItems[index]->value);
            drawText(valueText, x + w - 0.009f, rowY + 0.010f, 0.011f, rowTextCol, 2);
        } else if (isSubmenu) {
            drawText(">", x + w - 0.009f, rowY + 0.010f, 0.013f, rowTextCol, 2);
        } else if (tab.registry && !g_registryItems[index]->group.empty()) {
            drawText(
                g_registryItems[index]->group.c_str(),
                x + w - 0.009f,
                rowY + 0.0085f,
                0.0085f,
                rowMutedCol,
                2
            );
        }
    }

    // Scrollbar
    if (itemCount > visible && visible > 0) {
        const float barX = x + w - 0.0035f;
        const float maxScroll = float(itemCount - visible);
        const float thumbH = std::max(0.012f, listH * float(visible) / float(itemCount));
        const float thumbY = rowsY + (listH - thumbH) *
            std::clamp(float(g_scroll) / maxScroll, 0.f, 1.f);
        softRect(barX, rowsY, 0.0025f, listH, 0xFFFFFF22, 0.0012f);
        softRect(barX, thumbY, 0.0025f, thumbH, GLOW, 0.0012f);
    }

    // ========================================================
    // FOOTER BAR (Menyoo accent strip)
    // ========================================================

    softRect(
        x + PAD, footerY, w - PAD * 2.f, FOOTER_H,
        ACCENT, FOOTER_H * 0.5f
    );
    drawText("^ v", x + w * 0.5f, footerY + 0.009f, 0.011f, WHITE, 1);
    drawText(countText, x + w - 0.008f, footerY + 0.009f, 0.011f, WHITE, 2);

    // ========================================================
    // DESCRIPTION BAR
    // ========================================================

    if (g_selected >= 0 && g_selected < itemCount) {
        softRect(
            x + PAD, descY, w - PAD * 2.f, DESC_H,
            BG_ALT, CORNER * 0.6f
        );
        softRect(
            x + PAD + 0.0015f, descY + DESC_H * 0.2f,
            0.0020f, DESC_H * 0.6f, GLOW, 0.001f
        );
        drawText(
            currentItemDescription(tab, g_selected),
            x + 0.014f,
            descY + 0.012f,
            0.011f,
            TEXT,
            0
        );
        if (currentItemFavorite(tab, g_selected)) {
            drawText("*", x + w - 0.008f, descY + 0.006f, 0.011f, ACCENT, 2);
        }
    }
}

// ============================================================
// FEATURE TICKING
// ============================================================

void tickSuperRun() {
    if (!g_superRun) return;

    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid() ||
        !ENTITY::DOES_ENTITY_EXIST(ped) ||
        ENTITY::IS_ENTITY_DEAD(ped) ||
        !PED::IS_PED_ON_FOOT(ped)) {

        if (g_runPed.valid())
            toggleSuperRun(false);

        return;
    }

    if (ped != g_runPed) {
        toggleSuperRun(false);
        g_runPed = ped;
    }

    bool blocked =
        PED::IS_PED_RAGDOLL(ped) ||
        PED::IS_PED_SWIMMING(ped) ||
        PED::IS_PED_CLIMBING(ped) ||
        PED::IS_PED_VAULTING(ped) ||
        PED::IS_PED_DIVING(ped) ||
        TASK::IS_PED_GETTING_UP(ped);

    bool air =
        ENTITY::IS_ENTITY_IN_AIR(ped) ||
        PED::IS_PED_FALLING(ped) ||
        PED::IS_PED_JUMPING(ped);

    PED::SET_PED_MOVE_RATE_OVERRIDE(
        ped, blocked ? 1.f : 1.15f
    );

    float base =
        TASK::IS_PED_SPRINTING(ped) ? 7.f :
        TASK::IS_PED_RUNNING(ped) ? 4.5f :
        TASK::IS_PED_WALKING(ped) ? 1.6f : 0.f;

    Vector3 velocity =
        vh::invoke<Vector3>(
            0x95BE623A0D24F67Eull,
            ped, FALSE
        );

    Vector3 forward =
        ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);

    run_speed::Input input{
        velocity.x,
        velocity.y,
        velocity.z,
        forward.x,
        forward.y,
        base,
        RUN_MULTIPLIER,
        MISC::GET_FRAME_TIME(),
        air,
        blocked
    };

    run_speed::Output output =
        run_speed::update(g_runState, input);

    if (output.limitVelocity) {
        ENTITY::SET_ENTITY_VELOCITY(
            ped,
            Vector3{
                output.velocityX,
                output.velocityY,
                output.velocityZ
            }
        );
    }

    if (output.forceX != 0.f ||
        output.forceY != 0.f) {

        ENTITY::APPLY_FORCE_TO_ENTITY(
            ped, 1,
            Vector3{
                output.forceX,
                output.forceY,
                0.f
            },
            Vector3{},
            0, TRUE, TRUE, TRUE, FALSE, TRUE
        );
    }
}

void tickFeatures() {
    supermenu::game().tick();

    Ped ped = PLAYER::GET_PLAYER_PED(
        PLAYER::GET_PLAYER_INDEX()
    );

    if (!ped.valid()) return;

    if (g_npcEsp) {
        std::fill(
            std::begin(g_nearbyPeds),
            std::end(g_nearbyPeds),
            Entity{}
        );
        PED::GET_PED_NEARBY_PEDS(
            ped,
            reinterpret_cast<Any>(g_nearbyPeds),
            -1
        );
    }

    if (g_godMode)
        toggleGodMode(true);

    if (g_neverWanted) {
        PLAYER::SET_MAX_WANTED_LEVEL(0);

        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(
            ped, TRUE
        );

        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(ped);
    }

    if (g_superJump) {
        bool jumping = PED::IS_PED_JUMPING(ped);

        if (jumping && !g_jumpBoosted) {
            Vector3 forward =
                ENTITY::GET_ENTITY_FORWARD_VECTOR(ped);

            ENTITY::SET_ENTITY_VELOCITY(
                ped,
                vec(
                    forward.x * 8.f,
                    forward.y * 8.f,
                    16.f
                )
            );
        }

        g_jumpBoosted = jumping;
    } else {
        g_jumpBoosted = false;
    }

    if (g_infiniteStamina) {
        PED::_RESTORE_PED_STAMINA(ped, 100.f);
    }

    const auto& playerMods = player_mods::getMods();

    for (const auto& mod : playerMods) {
        if (!mod.enabled)
            continue;

        if (mod.id == "infinite_health" ||
            mod.id == "auto_health") {
            ENTITY::SET_ENTITY_HEALTH(
                ped,
                ENTITY::GET_ENTITY_MAX_HEALTH(ped, FALSE),
                Entity{},
                FALSE,
                FALSE
            );
        } else if (mod.id == "transparency") {
            ENTITY::SET_ENTITY_ALPHA(ped, 120, FALSE);
        } else if (mod.id == "infinite_ammo") {
            WEAPON::SET_PED_INFINITE_AMMO_CLIP(
                ped, TRUE
            );
        } else if (mod.id == "freeze_player") {
            ENTITY::FREEZE_ENTITY_POSITION(ped, TRUE);
        }
    }

    if (g_noRagdoll)
        PED::SET_PED_CAN_RAGDOLL(ped, FALSE);

    if (g_invisible)
        ENTITY::SET_ENTITY_VISIBLE(ped, FALSE);

    if (g_vehicleGod)
        toggleVehicleGod(true);

    tickSuperRun();
}

// ============================================================
// MAIN SCRIPT
// ============================================================

void superMenuScript() {
    for (;;) {
        WAIT(0);

        const bool f4Down = (GetAsyncKeyState(KEY_MENU) & 0x8000) != 0;
        if (f4Down && !g_scriptF4WasDown) {
            g_menuOpen = !g_menuOpen;
            g_menuDirty = true;
            g_menuOpenAnim = g_menuOpen ? 0.f : g_menuOpenAnim;
            showNotification(
                g_menuOpen
                    ? "Super Menu: F4 opened"
                    : "Super Menu: F4 closed"
            );
        }
        g_scriptF4WasDown = f4Down;

        const bool backspaceDown =
            (GetAsyncKeyState(VK_BACK) & 0x8000) != 0;
        if (backspaceDown && !g_scriptBackspaceWasDown &&
            !g_menuOpen) {
            g_menuOpen = true;
            g_menuDirty = true;
            g_menuOpenAnim = 0.f;
            showNotification("Super Menu: Backspace opened");
        }
        g_scriptBackspaceWasDown = backspaceDown;

        handleMenuInput();
        tickFeatures();
        drawNpcEsp();
        drawMenu();
    }
}

} // namespace

// ============================================================
// DLL ENTRY
// ============================================================

BOOL APIENTRY DllMain(
    HMODULE module,
    DWORD reason,
    LPVOID
) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        initializePlayerMods();
        rebuildPlayerItems();
        registerFeatureModules();

        scriptRegister(
            module,
            superMenuScript
        );

        keyboardHandlerRegister(
            menuKeyHandler
        );

        showNotification(
            "Super Menu V2: Press F4"
        );
    }

    else if (reason == DLL_PROCESS_DETACH) {
        supermenu::registry().reset();
        supermenu::game().reset();
        toggleGodMode(false);
        toggleNeverWanted(false);
        toggleSuperRun(false);
        toggleNoRagdoll(false);
        toggleInvisible(false);
        toggleVehicleGod(false);
        toggleSlowMotion(false);
        keyboardHandlerUnregister(
            menuKeyHandler
        );

        scriptUnregister(module);
    }

    return TRUE;
}