#include "weapon_mods.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../spawners/weapons_catalog.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

#include <algorithm>
#include <string>
#include <vector>

namespace supermenu {

namespace {
const char* weaponGroup(const char* name) {
    std::string value = name;
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (value.find("pistol") != std::string::npos ||
        value.find("revolver") != std::string::npos)
        return "Pistols";
    if (value.find("rifle") != std::string::npos ||
        value.find("carbine") != std::string::npos)
        return "Rifles";
    if (value.find("shotgun") != std::string::npos)
        return "Shotguns";
    if (value.find("smg") != std::string::npos ||
        value.find("machine pistol") != std::string::npos)
        return "SMGs";
    if (value.find("sniper") != std::string::npos ||
        value.find("scope") != std::string::npos)
        return "Snipers";
    if (value.find("launcher") != std::string::npos ||
        value.find("rocket") != std::string::npos ||
        value.find("grenade") != std::string::npos)
        return "Heavy Weapons";
    if (value.find("knife") != std::string::npos ||
        value.find("bat") != std::string::npos ||
        value.find("hammer") != std::string::npos ||
        value.find("crowbar") != std::string::npos ||
        value.find("cleaver") != std::string::npos ||
        value.find("machete") != std::string::npos ||
        value.find("knuckles") != std::string::npos ||
        value.find("hatchet") != std::string::npos)
        return "Melee";
    if (value.find("ammo") != std::string::npos ||
        value.find("shell") != std::string::npos ||
        value.find("round") != std::string::npos ||
        value.find("cal") != std::string::npos ||
        value.find("mm") != std::string::npos)
        return "Ammo";
    return "Special";
}
}

void registerWeaponMods() {
    auto& r = registry();
    r.add(makeToggle("weapon.infinite_ammo", "Infinite Ammo",
        "Maintain the current weapon clip.", Category::Weapons,
        [](bool value) {
            return game().setInfiniteAmmo(value);
        }));
    r.add(makeSubmenu(
        "weapon.spawner",
        "Weapon Spawner",
        "Browse weapon categories and give verified loadouts.",
        Category::Weapons,
        "weapon.spawner."
    ));
    r.add(makeGroupedAction(
        "weapon.spawner.basic", "Quick Spawn: Basic Weapons",
        "Give the verified basic weapon loadout.",
        "Loadouts",
        Category::Weapons,
        [] { return game().giveLoadout(0); }));
    const char* loadoutNames[] = {
        "Basic Weapons", "Gunslinger Loadout",
        "Heavy Loadout", "Stealth Loadout"
    };
    for (int i = 0; i < 4; ++i) {
        r.add(makeGroupedAction(
            std::string("weapon.spawner.loadout.") + std::to_string(i),
            loadoutNames[i],
            "Give a verified ViceHook weapon loadout.",
            "Loadouts",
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

    std::vector<WeaponCatalogEntry> sortedWeapons(
        weaponCatalog,
        weaponCatalog +
            sizeof(weaponCatalog) / sizeof(weaponCatalog[0])
    );
    std::stable_sort(
        sortedWeapons.begin(),
        sortedWeapons.end(),
        [](const WeaponCatalogEntry& left,
           const WeaponCatalogEntry& right) {
            const char* leftGroup = weaponGroup(left.name);
            const char* rightGroup = weaponGroup(right.name);
            if (std::string(leftGroup) != std::string(rightGroup))
                return std::string(leftGroup) <
                       std::string(rightGroup);
            return std::string(left.name) <
                   std::string(right.name);
        }
    );
    for (const WeaponCatalogEntry& entry : sortedWeapons) {
        r.add(makeGroupedAction(
            std::string("weapon.spawner.catalog.") +
                std::to_string(entry.hash),
            entry.name,
            "Select this inventory weapon/item by its verified hash.",
            weaponGroup(entry.name),
            Category::Weapons,
            [hash = entry.hash] {
                Ped ped =
                    PLAYER::GET_PLAYER_PED(
                        PLAYER::GET_PLAYER_INDEX()
                    );
                if (!ped.valid())
                    return false;
                WEAPON::SET_CURRENT_PED_WEAPON(
                    ped,
                    static_cast<Hash>(hash),
                    TRUE,
                    -1,
                    TRUE,
                    TRUE,
                    -1
                );
                WEAPON::SET_AMMO_IN_CLIP(ped, hash, 100);
                return true;
            }
        ));
    }

}

} // namespace supermenu
