
#pragma once

namespace spawners {

struct WeaponEntry {
    const char* name;
    const char* category;
    const char* description;
    const char* preview;
};

inline WeaponEntry weapons[] = {
    {"Pistol", "Pistols", "Standard sidearm.", "weapons/pistol.png"},
    {"Combat Pistol", "Pistols", "Compact sidearm.", "weapons/combat_pistol.png"},
    {"Heavy Pistol", "Pistols", "Heavy sidearm.", "weapons/heavy_pistol.png"},

    {"Micro SMG", "SMGs", "Compact automatic weapon.", "weapons/micro_smg.png"},
    {"SMG", "SMGs", "Automatic weapon.", "weapons/smg.png"},

    {"Pump Shotgun", "Shotguns", "Pump action shotgun.", "weapons/pump_shotgun.png"},
    {"Assault Shotgun", "Shotguns", "Automatic shotgun.", "weapons/assault_shotgun.png"},

    {"Assault Rifle", "Rifles", "Standard rifle.", "weapons/assault_rifle.png"},
    {"Carbine Rifle", "Rifles", "Versatile rifle.", "weapons/carbine.png"},
    {"Special Carbine", "Rifles", "Precision rifle.", "weapons/special_carbine.png"},

    {"Sniper Rifle", "Snipers", "Long range rifle.", "weapons/sniper.png"},
    {"Heavy Sniper", "Snipers", "Heavy precision rifle.", "weapons/heavy_sniper.png"},

    {"Knife", "Melee", "Standard melee item.", "weapons/knife.png"},
    {"Baseball Bat", "Melee", "Classic melee item.", "weapons/bat.png"}
};

inline constexpr int weaponCount =
    sizeof(weapons) / sizeof(weapons[0]);

}
