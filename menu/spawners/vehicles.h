
#pragma once

namespace spawners {

struct VehicleEntry {
    const char* name;
    const char* model;
    const char* category;
    const char* description;
    const char* preview;
};

inline VehicleEntry vehicles[] = {
    {"Zentorno", "zentorno", "Super", "High performance supercar.", "vehicles/zentorno.png"},
    {"Turismo R", "turismor", "Super", "Italian supercar.", "vehicles/turismor.png"},
    {"Infernus", "infernus", "Super", "Classic supercar.", "vehicles/infernus.png"},
    {"Adder", "adder", "Super", "Luxury performance car.", "vehicles/adder.png"},
    {"Entity XF", "entityxf", "Super", "High speed supercar.", "vehicles/entityxf.png"},

    {"Pariah", "pariah", "Sports", "High performance sports car.", "vehicles/pariah.png"},
    {"Elegy RH8", "elegy2", "Sports", "Modern sports car.", "vehicles/elegy.png"},
    {"Comet", "comet2", "Sports", "Classic sports performance.", "vehicles/comet.png"},
    {"Jester", "jester", "Sports", "Sporty racing car.", "vehicles/jester.png"},

    {"Dominator", "dominator", "Muscle", "American muscle car.", "vehicles/dominator.png"},
    {"Gauntlet", "gauntlet", "Muscle", "Powerful muscle car.", "vehicles/gauntlet.png"},
    {"Dukes", "dukes", "Muscle", "Classic muscle car.", "vehicles/dukes.png"},

    {"Baller", "baller", "SUV", "Luxury SUV.", "vehicles/baller.png"},
    {"Granger", "granger", "SUV", "Large utility SUV.", "vehicles/granger.png"},
    {"Dubsta", "dubsta", "SUV", "Off-road luxury SUV.", "vehicles/dubsta.png"},

    {"Sanchez", "sanchez", "Motorcycles", "Dirt bike.", "vehicles/sanchez.png"},
    {"Bati 801", "bati", "Motorcycles", "Sport motorcycle.", "vehicles/bati.png"},
    {"Akuma", "akuma", "Motorcycles", "Street motorcycle.", "vehicles/akuma.png"},

    {"Buffalo", "buffalo", "Sedans", "Performance sedan.", "vehicles/buffalo.png"},
    {"Schafter", "schafter2", "Sedans", "Luxury sedan.", "vehicles/schafter.png"},

    {"Banshee", "banshee", "Sports", "Classic sports car.", "vehicles/banshee.png"},
    {"Feltzer", "feltzer2", "Sports", "Luxury sports car.", "vehicles/feltzer.png"}
};

inline constexpr int vehicleCount =
    sizeof(vehicles) / sizeof(vehicles[0]);

}
