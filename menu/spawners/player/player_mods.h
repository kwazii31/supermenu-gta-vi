
#pragma once

#include <string>
#include <vector>
#include <functional>
#include <cstddef>

namespace player_mods {

enum class Category {
    Survival,
    Movement,
    Appearance,
    Combat,
    Wanted,
    Physics,
    Utility
};

enum class Type {
    Toggle,
    Action
};

struct Mod {
    std::string id;
    std::string name;
    std::string description;
    Category category;
    Type type;
    bool enabled = false;
    bool available = false;
};

using ToggleCallback = std::function<bool(const std::string&, bool)>;
using ActionCallback = std::function<bool(const std::string&)>;

void initialize();
void setToggleCallback(ToggleCallback callback);
void setActionCallback(ActionCallback callback);

std::vector<Mod>& getMods();
const char* categoryName(Category category);

bool toggle(size_t index);
bool execute(size_t index);
void reset();

void setAvailable(const std::string& id, bool available);
void setEnabled(const std::string& id, bool enabled);

std::vector<size_t> search(const std::string& query);
std::vector<size_t> getCategory(Category category);

}
