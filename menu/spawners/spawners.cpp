
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <string>

#include "spawners.h"
#include "vehicles.h"
#include "weapons.h"

namespace spawners {

namespace {

constexpr int VISIBLE_ITEMS = 7;

Screen g_screen = Screen::None;

int g_selected = 0;
int g_scroll = 0;

std::string g_search;
std::string g_category = "All";

bool g_searchMode = false;

// Integration callbacks.
// Connect these to your existing SDK and GUI renderer.

using SpawnVehicleCallback = void(*)(const char*);
using SelectWeaponCallback = void(*)(const char*);

SpawnVehicleCallback g_spawnVehicle = nullptr;
SelectWeaponCallback g_selectWeapon = nullptr;

bool matches(const char* name, const char* category) {
    if (g_category != "All" &&
        g_category != category)
        return false;

    if (g_search.empty())
        return true;

    std::string a = name;
    std::string b = g_search;

    std::transform(a.begin(), a.end(), a.begin(), ::tolower);
    std::transform(b.begin(), b.end(), b.begin(), ::tolower);

    return a.find(b) != std::string::npos;
}

int getCount() {
    int count = 0;

    if (g_screen == Screen::Vehicles) {
        for (int i = 0; i < vehicleCount; ++i)
            if (matches(vehicles[i].name, vehicles[i].category))
                ++count;
    }

    if (g_screen == Screen::Weapons) {
        for (int i = 0; i < weaponCount; ++i)
            if (matches(weapons[i].name, weapons[i].category))
                ++count;
    }

    return count;
}

int getOriginalIndex(int visibleIndex) {
    int count = 0;

    if (g_screen == Screen::Vehicles) {
        for (int i = 0; i < vehicleCount; ++i) {
            if (!matches(vehicles[i].name, vehicles[i].category))
                continue;

            if (count++ == visibleIndex)
                return i;
        }
    }

    if (g_screen == Screen::Weapons) {
        for (int i = 0; i < weaponCount; ++i) {
            if (!matches(weapons[i].name, weapons[i].category))
                continue;

            if (count++ == visibleIndex)
                return i;
        }
    }

    return -1;
}

void resetSelection() {
    g_selected = 0;
    g_scroll = 0;
}

void navigate(int direction) {
    int count = getCount();

    if (count == 0) {
        resetSelection();
        return;
    }

    g_selected += direction;

    if (g_selected < 0)
        g_selected = count - 1;

    if (g_selected >= count)
        g_selected = 0;

    if (g_selected < g_scroll)
        g_scroll = g_selected;

    if (g_selected >= g_scroll + VISIBLE_ITEMS)
        g_scroll = g_selected - VISIBLE_ITEMS + 1;
}

void selectCurrent() {
    int index = getOriginalIndex(g_selected);

    if (index < 0)
        return;

    if (g_screen == Screen::Vehicles) {
        if (g_spawnVehicle)
            g_spawnVehicle(vehicles[index].model);
    }

    else if (g_screen == Screen::Weapons) {
        if (g_selectWeapon)
            g_selectWeapon(weapons[index].name);
    }
}

} // namespace

void initialize() {
    g_screen = Screen::None;
    resetSelection();
    g_search.clear();
    g_category = "All";
}

void openVehicles() {
    g_screen = Screen::Vehicles;
    resetSelection();
    g_search.clear();
    g_category = "All";
}

void openWeapons() {
    g_screen = Screen::Weapons;
    resetSelection();
    g_search.clear();
    g_category = "All";
}

void close() {
    g_screen = Screen::None;
    resetSelection();
}

bool isOpen() {
    return g_screen != Screen::None;
}

Screen currentScreen() {
    return g_screen;
}

void handleInput() {
    if (!isOpen())
        return;

    if (GetAsyncKeyState(VK_ESCAPE) & 1) {
        close();
        return;
    }

    if (GetAsyncKeyState(VK_UP) & 1)
        navigate(-1);

    if (GetAsyncKeyState(VK_DOWN) & 1)
        navigate(1);

    if (GetAsyncKeyState(VK_RETURN) & 1)
        selectCurrent();

    if (GetAsyncKeyState(VK_HOME) & 1)
        resetSelection();
}

// The host menu should call this when it has a valid renderer.
// Image loading and actual native spawning are intentionally
// left to the SDK integration layer.

void render() {
    if (!isOpen())
        return;

    // Current screen data is exposed through the functions below.
    // Connect your existing drawText/drawRect and image renderer here.
}

}

