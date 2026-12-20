#include "wardrobe.h"

#include "../../core/feature_registry.h"
#include "../../../../vicemenu/sdk/inc/main.h"
#include "../../../../vicemenu/sdk/inc/natives.h"

#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace supermenu {

namespace {
bool stayUndressed = false;

#pragma pack(push, 1)
struct Guid {
    uint64_t first = 0;
    uint64_t second = 0;
};

struct InventoryRecord {
    Guid guid;
    uint32_t item = 0;
    Guid parent;
    uint32_t slot = 0;
    uint32_t worn = 0;
    uint32_t reserved0 = 0;
    uint32_t reserved1 = 0;
    uint32_t childCount = 0;
};
#pragma pack(pop)

struct OutfitItem {
    Guid guid;
    uint32_t item;
    bool worn;
};

std::vector<OutfitItem> ownedItems() {
    std::vector<OutfitItem> result;
    Entity ped =
        PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
    if (!ped.valid())
        return result;

    const int inventory =
        INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped);
    if (inventory <= 0)
        return result;

    Guid character{};
    if (!INVENTORY::INVENTORY_GET_GUID_FROM_ITEMID(
            inventory, 0, 0x4F31C2D3, 0,
            reinterpret_cast<Any>(&character)))
        return result;

    Guid wardrobe{};
    if (!INVENTORY::INVENTORY_GET_GUID_FROM_ITEMID(
            inventory,
            reinterpret_cast<Any>(&character),
            0x350BCC77,
            0x3DABBFA7,
            reinterpret_cast<Any>(&wardrobe)))
        return result;

    InventoryRecord wardrobeRecord{};
    if (!INVENTORY::INVENTORY_GET_INVENTORY_ITEM(
            inventory,
            reinterpret_cast<Any>(&wardrobe),
            reinterpret_cast<Any>(&wardrobeRecord),
            FALSE))
        return result;

    for (uint32_t index = 0;
         index < wardrobeRecord.childCount &&
         index < 2048;
         ++index) {
        InventoryRecord child{};
        if (!INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD(
                inventory,
                reinterpret_cast<Any>(&wardrobe),
                static_cast<int>(index),
                reinterpret_cast<Any>(&child)))
            continue;
        result.push_back({child.guid, child.item, child.worn != 0});
    }
    return result;
}

std::string snapshotPath() {
    char path[MAX_PATH]{};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string result = path;
    const size_t slash = result.find_last_of("\\/");
    if (slash != std::string::npos)
        result.erase(slash + 1);
    return result + "SuperMenu.outfits.txt";
}

bool saveSnapshot() {
    const std::vector<OutfitItem> items = ownedItems();
    if (items.empty())
        return false;
    std::ofstream output(
        snapshotPath(), std::ios::trunc
    );
    if (!output)
        return false;
    for (const OutfitItem& item : items)
        output << std::hex
               << item.item << '|'
               << (item.worn ? 1 : 0) << '\n';
    return output.good();
}

bool restoreSnapshot() {
    std::ifstream input(snapshotPath());
    if (!input)
        return false;

    std::vector<std::pair<uint32_t, bool>> wanted;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream fields(line);
        std::string itemText, wornText;
        if (!std::getline(fields, itemText, '|') ||
            !std::getline(fields, wornText))
            continue;
        try {
            uint32_t item =
                static_cast<uint32_t>(std::stoul(itemText, nullptr, 16));
            wanted.emplace_back(item, wornText == "1");
        } catch (...) {
            continue;
        }
    }
    if (wanted.empty())
        return false;

    Entity ped =
        PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
    if (!ped.valid())
        return false;
    const int inventory =
        INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped);
    if (inventory <= 0)
        return false;

    const std::vector<OutfitItem> owned = ownedItems();
    bool restored = false;
    for (const auto& target : wanted) {
        for (const OutfitItem& item : owned) {
            if (item.item != target.first)
                continue;
            Guid copy = item.guid;
            const int result =
                INVENTORY::_INVENTORY_EQUIP_ITEM_WITH_GUID(
                    inventory,
                    reinterpret_cast<Any>(&copy),
                    target.second,
                    static_cast<Hash>(item.item)
                );
            if (result > 0)
                restored = true;
            break;
        }
    }
    return restored;
}

bool removeAllClothing() {
    Entity ped =
        PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
    if (!ped.valid())
        return false;

    const int inventory =
        INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped);
    if (inventory <= 0)
        return false;

    const std::vector<OutfitItem> items = ownedItems();
    if (items.empty())
        return false;

    bool removed = false;
    for (const OutfitItem& item : items) {
        if (!item.worn)
            continue;

        Guid copy = item.guid;
        const int result =
            INVENTORY::_INVENTORY_EQUIP_ITEM_WITH_GUID(
                inventory,
                reinterpret_cast<Any>(&copy),
                FALSE,
                static_cast<Hash>(item.item)
            );
        if (result > 0)
            removed = true;
    }
    Entity pedAgain =
        PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
    if (pedAgain.valid())
        _UNNAMED::_0x115D54F1C14FDA93(pedAgain);
    return removed;
}

void registerInventoryRows() {
    const std::vector<OutfitItem> items = ownedItems();
    auto& r = registry();
    for (size_t i = 0; i < items.size(); ++i) {
        std::ostringstream id;
        id << "wardrobe.items." << std::hex << items[i].item
           << "." << i;
        std::ostringstream name;
        name << "Clothing 0x"
             << std::hex << std::uppercase << items[i].item;
        r.add(makeToggle(
            id.str(),
            name.str(),
            items[i].worn
                ? "Owned wardrobe item; currently worn"
                : "Owned wardrobe item; not worn",
            Category::Settings,
            [guid = items[i].guid, value = items[i].item](bool enabled) {
                Entity ped =
                    PLAYER::GET_PLAYER_PED(PLAYER::GET_PLAYER_INDEX());
                if (!ped.valid())
                    return false;
                const int inventory =
                    INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped);
                if (inventory <= 0)
                    return false;
                Guid copy = guid;
                const int result =
                    INVENTORY::_INVENTORY_EQUIP_ITEM_WITH_GUID(
                        inventory,
                        reinterpret_cast<Any>(&copy),
                        enabled,
                        static_cast<Hash>(value)
                    );
                if (result <= 0)
                    return false;
                return true;
            }
        ));
    }
}

} // namespace

bool stayUndressedEnabled() {
    return stayUndressed;
}

bool captureAppearanceSnapshot() {
    return saveSnapshot();
}

bool restoreAppearanceSnapshot(Entity ped) {
    if (!ped.valid())
        return false;

    const int inventory =
        INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(ped);
    if (inventory <= 0)
        return false;
    return restoreSnapshot();
}

void registerWardrobeMods() {
    auto& r = registry();
    r.add(makeSubmenu(
        "wardrobe",
        "Wardrobe",
        "Scan, wear, remove, and snapshot clothing.",
        Category::Settings,
        "wardrobe."
    ));
    r.add(makeAction(
        "wardrobe.items.remove_all",
        "Take Off Everything",
        "Unequip owned clothes and strip the live character look.",
        Category::Settings,
        [] { return removeAllClothing(); }
    ));
    r.add(makeAction(
        "wardrobe.items.scan", "Scan Owned Wardrobe",
        "Read owned clothing IDs and worn state.",
        Category::Settings,
        [] {
            registerInventoryRows();
            return true;
        }
    ));
    r.add(makeAction(
        "wardrobe.items.snapshot", "Save Outfit Snapshot",
        "Persist owned item IDs and worn flags read-only.",
        Category::Settings,
        [] { return saveSnapshot(); }
    ));
    r.add(makeAction(
        "wardrobe.items.restore", "Restore Outfit Snapshot",
        "Restore worn flags from the last saved snapshot.",
        Category::Settings,
        [] { return restoreSnapshot(); }
    ));
    r.add(makeToggle(
        "wardrobe.items.stay_undressed",
        "Stay Undressed",
        "Keep stripping clothes if the game puts them back.",
        Category::Settings,
        [](bool enabled) {
            stayUndressed = enabled;
            if (enabled)
                removeAllClothing();
            return true;
        }
    ));
}

} // namespace supermenu
