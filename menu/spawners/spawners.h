
#pragma once

namespace spawners {

enum class Screen {
    None,
    Vehicles,
    Weapons
};

void initialize();
void openVehicles();
void openWeapons();
void close();
void handleInput();
void render();

bool isOpen();
Screen currentScreen();

}

