#include "weapon_mods.h"
#include "../../core/feature_registry.h"
#include "../../core/game_adapter.h"
#include "../../spawners/weapons_catalog.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>

namespace supermenu {

namespace {
bool isNonWeaponTextEntry(const char* name) {
    if (!name || !*name) return true;
    // Ammo types such as ".357 Magnum", "9mm", "12-Gauge"
    if (name[0] == '.' || (name[0] >= '0' && name[0] <= '9'))
        return true;
    // Maker names and firing modes that are in the catalog but are not
    // weapons you can hold.
    static const char* const skipExact[] = {
        "Armurerie de Belgique",
        "Bohemia Zbraň Industries",
        "Bolt Action",
        "Break Action",
        "Coil",
        "Deever Tech",
        "Fairview Firearms",
        "Fortune & Son",
        "Full Auto",
        "Girardi",
        "Goodwin",
        "Hauners Industries",
        "Hawk & Little",
        "Hillinger",
        "Klose",
        "Kozlov",
        "Mason & Keen",
        "Pump Action",
        "Schlamm",
        "Semi-Auto",
        "Single Shot",
        "Unarmed"
    };
    for (const char* s : skipExact) {
        if (std::string(name) == s)
            return true;
    }
    return false;
}

bool containsAny(
    const std::string& text,
    std::initializer_list<const char*> words
) {
    for (const char* word : words) {
        if (text.find(word) != std::string::npos)
            return true;
    }
    return false;
}

bool equalsAny(
    const std::string& text,
    std::initializer_list<const char*> names
) {
    for (const char* name : names) {
        if (text == name)
            return true;
    }
    return false;
}

// Every weapon now lands in a category. Anything the keywords cannot
// place goes to "Other Guns" instead of being hidden.
const char* weaponGroup(const char* name) {
    std::string value = name;
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (containsAny(value, {"revolver", ".357", ".38"}))
        return "Revolvers";
    if (containsAny(value, {"pistol", "k17", "es9", "es18",
                            "kalinga", "1922"}))
        return "Pistols";
    if (containsAny(value, {"smg", "pd-90", "dsg"}))
        return "SMGs";
    if (containsAny(value, {"sniper", "ff-50", "ff-sr", "sm-69",
                            "sms-01", "laird 350", "tmr"}))
        return "Snipers";
    if (containsAny(value, {"shotgun", "sawed-off", "az1200", "super400",
                            "verro", "comshot", "gorse 425",
                            "moreland 850", "kvga-12"}))
        return "Shotguns";
    if (containsAny(value, {"rifle", "carbine", "machine gun", "lmg",
                            "556", "kz-59", "m306", "m350", "hind",
                            "heathen", "mediator", "fra"}))
        return "Rifles & MGs";
    if (containsAny(value, {"grenade", "molotov", "sticky", "bomb"}))
        return "Throwables";
    if (containsAny(value, {"launcher", "rocket", "h-at", "glr40",
                            "boomer", "speargun", "flare", "shocker"}))
        return "Heavy & Special";
    if (containsAny(value, {"knife", "bat", "hammer", "crowbar", "cleaver",
                            "machete", "knuckles", "hatchet", "baton",
                            "golf", "mallet", "wrench", "pipe", "cue",
                            "switchblade", "shovel", "spade"}) ||
        equalsAny(value, {"driver", "iron", "putter", "mini putter",
                          "wedge"}))
        return "Melee";
    if (containsAny(value, {"basketball", "binoculars", "camera",
                            "easter egg", "fishing rod", "flashlight",
                            "football", "gas can", "metal detector",
                            "tennis", "volleyball", "wheee"}))
        return "Tools & Items";
    return "Other Guns";
}

int weaponGroupRank(const char* group) {
    const std::string g = group;
    if (g == "Loadouts") return 0;
    if (g == "Pistols") return 1;
    if (g == "Revolvers") return 2;
    if (g == "SMGs") return 3;
    if (g == "Shotguns") return 4;
    if (g == "Rifles & MGs") return 5;
    if (g == "Snipers") return 6;
    if (g == "Heavy & Special") return 7;
    if (g == "Throwables") return 8;
    if (g == "Melee") return 9;
    if (g == "Other Guns") return 10;
    if (g == "Tools & Items") return 11;
    return 12;
}

std::string weaponCategorySlug(const char* group) {
    std::string result = group;
    std::transform(
        result.begin(), result.end(), result.begin(),
        [](unsigned char c) {
            c = static_cast<unsigned char>(std::tolower(c));
            if (c == ' ' || c == '&')
                return '_';
            return static_cast<char>(c);
        }
    );
    return result;
}
}

void registerWeaponMods() {
    auto& r = registry();
    r.add(makeSubmenu(
        "weapon.combat",
        "Combat Assistance",
        "Weapon firing and restricted-area assistance.",
        Category::Weapons,
        "weapon.combat."
    ));
    r.add(makeToggle(
        "weapon.combat.shoot_anywhere",
        "Shoot Anywhere",
        "Clear restricted-area firing disables every frame.",
        Category::Weapons,
        [](bool value) {
            return game().setShootAnywhere(value);
        }
    ));
    r.add(makeToggle("weapon.infinite_ammo", "Infinite Ammo",
        "Maintain the current weapon clip.", Category::Weapons,
        [](bool value) {
            return game().setInfiniteAmmo(value);
        }));
    r.add(makeSubmenu(
        "weapon.spawner",
        "Weapon Spawner",
        "Give any weapon in the game, sorted by type: guns, melee, throwables and more.",
        Category::Weapons,
        "weapon.spawner."
    ));
    r.add(makeSubmenu(
        "weapon.spawner.all",
        "All Weapons (A-Z)",
        "All available weapons listed alphabetically.",
        Category::Weapons,
        "weapon.spawner.all."
    ));
    const char* weaponCategories[] = {
        "Loadouts", "Pistols", "Revolvers", "SMGs",
        "Shotguns", "Rifles & MGs", "Snipers",
        "Heavy & Special", "Throwables",
        "Melee", "Other Guns", "Tools & Items"
    };
    for (const char* category : weaponCategories) {
        const std::string slug = weaponCategorySlug(category);
        r.add(makeSubmenu(
            "weapon.spawner." + slug,
            category,
            std::string(category) + " weapon category.",
            Category::Weapons,
            "weapon.spawner." + slug + "."
        ));
    }
    r.add(makeGroupedAction(
        "weapon.spawner.loadouts.basic", "Quick Spawn: Basic Weapons",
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
            std::string("weapon.spawner.loadouts.loadout_") + std::to_string(i),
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

    // A maker name like "Wortham" appears in the catalog next to its guns
    // ("Wortham W-10"). Unsorted maker-only names are shown only when the
    // game itself says they are a real weapon.
    std::vector<std::string> allNames;
    for (const WeaponCatalogEntry& entry : weaponCatalog)
        allNames.push_back(entry.name);
    auto isMakerOnly = [&allNames](const std::string& name) {
        for (const std::string& other : allNames) {
            if (other.size() > name.size() + 1 &&
                other.compare(0, name.size(), name) == 0 &&
                other[name.size()] == ' ')
                return true;
        }
        return false;
    };

    std::vector<WeaponCatalogEntry> sortedWeapons;
    for (const WeaponCatalogEntry& entry : weaponCatalog) {
        if (isNonWeaponTextEntry(entry.name))
            continue;
        const std::string group = weaponGroup(entry.name);
        if (group == "Other Guns" &&
            isMakerOnly(entry.name) &&
            !WEAPON::IS_WEAPON_VALID(entry.hash))
            continue;
        sortedWeapons.push_back(entry);
    }
    std::stable_sort(
        sortedWeapons.begin(),
        sortedWeapons.end(),
        [](const WeaponCatalogEntry& left,
           const WeaponCatalogEntry& right) {
            const char* leftGroup = weaponGroup(left.name);
            const char* rightGroup = weaponGroup(right.name);
            const int leftRank = weaponGroupRank(leftGroup);
            const int rightRank = weaponGroupRank(rightGroup);
            if (leftRank != rightRank)
                return leftRank < rightRank;
            return std::string(left.name) <
                   std::string(right.name);
        }
    );
    std::vector<WeaponCatalogEntry> allWeapons =
        sortedWeapons;
    std::stable_sort(
        allWeapons.begin(),
        allWeapons.end(),
        [](const WeaponCatalogEntry& left,
           const WeaponCatalogEntry& right) {
            return std::string(left.name) <
                   std::string(right.name);
        }
    );
    for (const WeaponCatalogEntry& entry : allWeapons) {
        supermenu::Feature weapon =
            makeGroupedAction(
            std::string("weapon.spawner.all.") +
                std::to_string(entry.hash),
            entry.name,
            "Give and equip this weapon via the inventory task.",
            weaponGroup(entry.name),
            Category::Weapons,
            [hash = entry.hash] {
                return game().giveWeapon(hash);
            }
        );
        weapon.available =
            true;
        r.add(std::move(weapon));
    }

    for (const WeaponCatalogEntry& entry : sortedWeapons) {
        const char* group = weaponGroup(entry.name);
        const std::string categorySlug =
            weaponCategorySlug(group);
        supermenu::Feature weapon =
            makeGroupedAction(
            std::string("weapon.spawner.") + categorySlug + "." +
                std::to_string(entry.hash),
            entry.name,
            std::string(weaponGroup(entry.name)) +
                " - give and equip via inventory task.",
            weaponGroup(entry.name),
            Category::Weapons,
            [hash = entry.hash] {
                return game().giveWeapon(hash);
            }
        );
        weapon.available =
            true;
        r.add(std::move(weapon));
    }

}

} // namespace supermenu
