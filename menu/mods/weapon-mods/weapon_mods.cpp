#include "weapon_mods.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../spawners/weapons_catalog.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

namespace supermenu {

void registerWeaponMods() {
    auto& r = registry();
    r.add(makeToggle("weapon.infinite_ammo", "Infinite Ammo",
        "Maintain the current weapon clip.", Category::Weapons,
        [](bool value) {
            return game().setInfiniteAmmo(value);
        }));
    r.add(makeAction("weapon.spawner", "Weapon Spawner",
        "Give the verified basic weapon loadout.",
        Category::Weapons,
        [] { return game().giveLoadout(0); }));
    const char* loadoutNames[] = {
        "Basic Weapons", "Gunslinger Loadout",
        "Heavy Loadout", "Stealth Loadout"
    };
    for (int i = 0; i < 4; ++i) {
        r.add(makeAction(
            std::string("weapon.loadout.") + std::to_string(i),
            loadoutNames[i], "Give a verified ViceHook weapon loadout.",
            Category::Weapons,
            [i] { return game().giveLoadout(i); }
        ));
    }
    r.add(makeAction("weapon.extra.reload", "Reload Weapon",
        "Request a reload for the current ped weapon.",
        Category::Weapons,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            TASK::TASK_RELOAD_WEAPON(ped, TRUE);
            return true;
        }));
    r.add(makeSlider("weapon.extra.accuracy_low", "Low Accuracy",
        "Set ped accuracy to 25 percent.",
        Category::Weapons, 25.f, 25.f,
        [](float) {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_ACCURACY(ped, 25);
            return true;
        }));
    r.add(makeAction("weapon.extra.accuracy_default", "Default Accuracy",
        "Restore player ped accuracy to 50.",
        Category::Weapons,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_ACCURACY(ped, 50);
            return true;
        }));
    r.add(makeAction("weapon.extra.accuracy_perfect", "Perfect Accuracy",
        "Set player ped accuracy to 100.",
        Category::Weapons,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_ACCURACY(ped, 100);
            return true;
        }));
    r.add(makeAction("weapon.extra.reset_damage_modifier", "Reset Damage Modifier",
        "Restore default player weapon damage.",
        Category::Weapons,
        [] {
            Ped ped = PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
            if (!ped.valid()) return false;
            PED::SET_PED_TO_PLAYER_WEAPON_DAMAGE_MODIFIER(ped, 1.f);
            return true;
        }));

    for (const WeaponCatalogEntry& entry : weaponCatalog) {
        r.add(makeAction(
            std::string("weapon.catalog.") +
                std::to_string(entry.hash),
            entry.name,
            "Inventory item catalog; unavailable until the async "
            "give task is exposed safely by the active SDK.",
            Category::Weapons
        ));
    }

    const char* unavailable[] = {
        "Give Full Loadout", "No Reload",
        "Weapon Damage", "Weapon Recoil", "Instant Reload",
        "Improved Accuracy", "Weapon Attachments", "Weapon Tint",
        "Save Loadout", "Load Loadout", "Remove Weapon"
    };
    for (const char* name : unavailable)
        r.add(makeAction(
            std::string("weapon.unavailable.") + name,
            name, "Feature is listed but not verified in this SDK.",
            Category::Weapons
        ));
}

} // namespace supermenu
