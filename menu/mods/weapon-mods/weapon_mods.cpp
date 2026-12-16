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
bool isNonWeaponTextEntry(const char* name) {
    if (!name || !*name) return true;
    if (name[0] == '.' || (name[0] >= '0' && name[0] <= '9'))
        return true;
    static const char* const skipExact[] = {
        "Armurerie de Belgique",
        "Bohemia Zbraň Industries",
        "Bolt Action",
        "Break Action",
        "Coil",
        "Deever Tech",
        "Driver",
        "Fairview Firearms",
        "Fortune & Son",
        "Full Auto",
        "Girardi",
        "Goodwin",
        "Hammer",
        "Hauners Industries",
        "Hawk & Little",
        "Hillinger",
        "Iron",
        "Klose",
        "Kozlov",
        "Mason & Keen",
        "Mini Putter",
        "Pump Action",
        "Putter",
        "Schlamm",
        "Unarmed"
    };
    for (const char* s : skipExact) {
        if (std::string(name) == s)
            return true;
    }
    return false;
}

const char* weaponGroup(const char* name) {
    std::string value = name;
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (value.find("revolver") != std::string::npos ||
        value.find(".357") != std::string::npos ||
        value.find(".38") != std::string::npos)
        return "Revolvers";
    if (value.find("pistol") != std::string::npos ||
        value.find("k17") != std::string::npos ||
        value.find("es9") != std::string::npos ||
        value.find("es18") != std::string::npos ||
        value.find("kalinga") != std::string::npos ||
        value.find("1922") != std::string::npos)
        return "Pistols";
    if (value.find("smg") != std::string::npos ||
        value.find("pd-90") != std::string::npos ||
        value.find("dsg") != std::string::npos)
        return "SMGs";
    if (value.find("sniper") != std::string::npos ||
        value.find("ff-50") != std::string::npos ||
        value.find("ff-sr") != std::string::npos ||
        value.find("sm-69") != std::string::npos ||
        value.find("sms-01") != std::string::npos ||
        value.find("laird 350") != std::string::npos ||
        value.find("tmr") != std::string::npos)
        return "Snipers";
    if (value.find("shotgun") != std::string::npos ||
        value.find("sawed-off") != std::string::npos ||
        value.find("az1200") != std::string::npos ||
        value.find("super400") != std::string::npos ||
        value.find("verro") != std::string::npos ||
        value.find("comshot") != std::string::npos ||
        value.find("gorse 425") != std::string::npos ||
        value.find("moreland 850") != std::string::npos ||
        value.find("kvga-12") != std::string::npos)
        return "Shotguns";
    if (value.find("rifle") != std::string::npos ||
        value.find("carbine") != std::string::npos ||
        value.find("machine gun") != std::string::npos ||
        value.find("lmg") != std::string::npos ||
        value.find("556") != std::string::npos ||
        value.find("kz-59") != std::string::npos ||
        value.find("m306") != std::string::npos ||
        value.find("m350") != std::string::npos ||
        value.find("hind") != std::string::npos ||
        value.find("heathen") != std::string::npos ||
        value.find("mediator") != std::string::npos ||
        value.find("fra") != std::string::npos)
        return "Rifles & MGs";
    if (value.find("grenade") != std::string::npos ||
        value.find("molotov") != std::string::npos ||
        value.find("sticky") != std::string::npos ||
        value.find("bomb") != std::string::npos)
        return "Throwables";
    if (value.find("launcher") != std::string::npos ||
        value.find("rocket") != std::string::npos ||
        value.find("h-at") != std::string::npos ||
        value.find("glr40") != std::string::npos ||
        value.find("boomer") != std::string::npos ||
        value.find("speargun") != std::string::npos ||
        value.find("flare") != std::string::npos ||
        value.find("shocker") != std::string::npos)
        return "Heavy & Special";
    if (value.find("knife") != std::string::npos ||
        value.find("bat") != std::string::npos ||
        value.find("hammer") != std::string::npos ||
        value.find("crowbar") != std::string::npos ||
        value.find("cleaver") != std::string::npos ||
        value.find("machete") != std::string::npos ||
        value.find("knuckles") != std::string::npos ||
        value.find("hatchet") != std::string::npos ||
        value.find("baton") != std::string::npos ||
        value.find("golf") != std::string::npos ||
        value.find("mallet") != std::string::npos ||
        value.find("wrench") != std::string::npos ||
        value.find("pipe") != std::string::npos ||
        value.find("cue") != std::string::npos)
        return "Melee";
    return "Tools & Other";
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
    return 10;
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
    r.add(makeToggle("weapon.infinite_ammo", "Infinite Ammo",
        "Maintain the current weapon clip.", Category::Weapons,
        [](bool value) {
            return game().setInfiniteAmmo(value);
        }));
    r.add(makeSubmenu(
        "weapon.spawner",
        "Weapon Spawner",
        "Give verified ranged weapons and loadouts. Melee/tools are loadout-managed.",
        Category::Weapons,
        "weapon.spawner."
    ));
    const char* weaponCategories[] = {
        "Loadouts", "Pistols", "Revolvers", "SMGs",
        "Shotguns", "Rifles & MGs", "Snipers",
        "Heavy & Special", "Throwables"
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

    static const WeaponCatalogEntry verifiedWeapons[] = {
        { "Klose K17", 0x5875B5DCu },
        { "Kozlov KZ-59", 0x5DD5E66Du },
        { "Arras Bullhead", 0x9C7767FEu },
        { "Duke 556", 0x298D4E30u },
        { "Scorpio Akulus", 0xA96D4140u },
        { "Girardi AZ1200", 0x2E40179Cu },
        { "Vom Feuer VF5", 0x9B877501u },
        { "Fairview FF-50", 0xF6F083A9u },
        { "Hillinger M306", 0xACBF3E81u },
        { "AdB M350", 0xD1882243u },
        { "Hauners H-AT", 0x1FEF3CBDu },
        { "Wortham WCR1", 0x40C2BFB8u },
        { "Combat Knife", 0x4969611Cu },
        { "Machete", 0xED6E6008u },
        { "Hunting Knife", 0x6B992EEEu },
        { "Frag Grenade", 0xC24E18BFu },
        { "Molotov", 0x517AB3F0u },
        { "Sticky Bomb", 0x25EAE03Cu },
        { "Sledgehammer", 0x027DF103u }
    };
    std::vector<WeaponCatalogEntry> sortedWeapons(
        verifiedWeapons,
        verifiedWeapons +
            sizeof(verifiedWeapons) / sizeof(verifiedWeapons[0])
    );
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
    for (const WeaponCatalogEntry& entry : sortedWeapons) {
        const char* group = weaponGroup(entry.name);
        const std::string categorySlug =
            weaponCategorySlug(group);
        r.add(makeGroupedAction(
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
        ));
    }

}

} // namespace supermenu
