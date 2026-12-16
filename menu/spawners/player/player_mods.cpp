
#include "player_mods.h"

#include <algorithm>
#include <cctype>

namespace player_mods {

static std::vector<Mod> mods;
static ToggleCallback toggleCallback;
static ActionCallback actionCallback;

static void add(
    const char* id,
    const char* name,
    const char* description,
    Category category,
    Type type
) {
    mods.push_back({
        id,
        name,
        description,
        category,
        type,
        false,
        false
    });
}

void initialize() {
    mods.clear();

    // SURVIVAL
    add("god_mode", "God Mode", "Prevent player damage.", Category::Survival, Type::Toggle);
    add("infinite_health", "Infinite Health", "Maintain player health.", Category::Survival, Type::Toggle);
    add("infinite_stamina", "Infinite Stamina", "Prevent stamina depletion.", Category::Survival, Type::Toggle);
    add("infinite_oxygen", "Infinite Oxygen", "Maintain underwater oxygen.", Category::Survival, Type::Toggle);
    add("no_fall_damage", "No Fall Damage", "Prevent fall damage.", Category::Survival, Type::Toggle);
    add("no_ragdoll", "No Ragdoll", "Prevent ragdoll reactions.", Category::Survival, Type::Toggle);
    add("no_critical_damage", "No Critical Damage", "Disable critical damage effects.", Category::Survival, Type::Toggle);
    add("auto_health", "Auto Health Regen", "Automatically restore health.", Category::Survival, Type::Toggle);
    add("auto_armor", "Auto Armor Regen", "Automatically restore armor.", Category::Survival, Type::Toggle);
    add("infinite_armor", "Infinite Armor", "Maintain armor.", Category::Survival, Type::Toggle);

    // MOVEMENT
    add("super_run", "Super Run", "Increase running speed.", Category::Movement, Type::Toggle);
    add("super_sprint", "Super Sprint", "Increase sprint speed.", Category::Movement, Type::Toggle);
    add("super_jump", "Super Jump", "Increase jump height.", Category::Movement, Type::Toggle);
    add("double_jump", "Double Jump", "Allow an additional jump.", Category::Movement, Type::Toggle);
    add("air_control", "Air Control", "Adjust movement while airborne.", Category::Movement, Type::Toggle);
    add("fast_swim", "Fast Swimming", "Increase swimming speed.", Category::Movement, Type::Toggle);
    add("underwater_walk", "Underwater Walking", "Enable underwater movement.", Category::Movement, Type::Toggle);
    add("no_slide", "No Sliding", "Reduce unwanted sliding.", Category::Movement, Type::Toggle);
    add("walk_speed", "Custom Walk Speed", "Customize walking speed.", Category::Movement, Type::Toggle);
    add("swim_speed", "Custom Swim Speed", "Customize swimming speed.", Category::Movement, Type::Toggle);

    // APPEARANCE
    add("invisibility", "Invisibility", "Hide the player model.", Category::Appearance, Type::Toggle);
    add("transparency", "Semi Transparency", "Make the player partially transparent.", Category::Appearance, Type::Toggle);
    add("freeze_animation", "Freeze Animation", "Freeze the current player animation.", Category::Appearance, Type::Toggle);
    add("random_outfit", "Random Outfit", "Choose a random outfit.", Category::Appearance, Type::Action);
    add("save_outfit", "Save Outfit", "Save the current outfit.", Category::Appearance, Type::Action);
    add("load_outfit", "Load Outfit", "Load a saved outfit.", Category::Appearance, Type::Action);
    add("random_variation", "Random Ped Variation", "Randomize supported appearance variations.", Category::Appearance, Type::Action);
    add("change_model", "Change Player Model", "Open the player model selector.", Category::Appearance, Type::Action);
    add("change_voice", "Change Player Voice", "Open the voice selector.", Category::Appearance, Type::Action);
    add("reset_appearance", "Reset Appearance", "Restore the default appearance.", Category::Appearance, Type::Action);

    // COMBAT
    add("infinite_ammo", "Infinite Ammo", "Prevent ammunition depletion.", Category::Combat, Type::Toggle);
    add("no_reload", "No Reload", "Remove reload delays where supported.", Category::Combat, Type::Toggle);
    add("instant_reload", "Instant Reload", "Reduce reload time.", Category::Combat, Type::Toggle);
    add("fast_switch", "Fast Weapon Switching", "Speed up weapon switching.", Category::Combat, Type::Toggle);
    add("aim_stability", "Aim Stability", "Reduce aim movement.", Category::Combat, Type::Toggle);
    add("custom_recoil", "Custom Recoil", "Customize weapon recoil.", Category::Combat, Type::Toggle);
    add("weapon_damage", "Custom Weapon Damage", "Adjust weapon damage settings.", Category::Combat, Type::Toggle);
    add("melee_damage", "Custom Melee Damage", "Adjust melee damage settings.", Category::Combat, Type::Toggle);
    add("fast_melee", "Fast Melee", "Increase melee attack speed.", Category::Combat, Type::Toggle);
    add("special_ability", "Infinite Special Ability", "Maintain special ability charge.", Category::Combat, Type::Toggle);

    // WANTED
    add("never_wanted", "Never Wanted", "Prevent wanted-level increases.", Category::Wanted, Type::Toggle);
    add("remove_wanted", "Remove Wanted Level", "Clear the current wanted level.", Category::Wanted, Type::Action);
    add("lock_wanted", "Lock Wanted Level", "Keep the current wanted level.", Category::Wanted, Type::Toggle);
    add("custom_wanted", "Custom Wanted Level", "Open wanted-level settings.", Category::Wanted, Type::Action);
    add("disable_dispatch", "Disable Dispatch", "Disable police dispatch systems.", Category::Wanted, Type::Toggle);
    add("disable_helicopters", "Disable Police Helicopters", "Disable police helicopter dispatch.", Category::Wanted, Type::Toggle);
    add("disable_search", "Disable Police Search", "Disable police search behavior.", Category::Wanted, Type::Toggle);
    add("hide_blip", "Hide Player Blip", "Hide the player map marker.", Category::Wanted, Type::Toggle);
    add("fake_blip", "Fake Player Blip", "Use a custom player map marker.", Category::Wanted, Type::Toggle);
    add("clear_pursuit", "Clear Pursuit Status", "Clear pursuit status.", Category::Wanted, Type::Action);

    // PHYSICS
    add("super_punch", "Super Punch", "Increase punch strength.", Category::Physics, Type::Toggle);
    add("super_kick", "Super Kick", "Increase kick strength.", Category::Physics, Type::Toggle);
    add("low_gravity", "Low Gravity", "Adjust player gravity.", Category::Physics, Type::Toggle);
    add("high_gravity", "High Gravity", "Increase player gravity.", Category::Physics, Type::Toggle);
    add("moon_jump", "Moon Jump", "Use a low-gravity jump effect.", Category::Physics, Type::Toggle);
    add("freeze_player", "Freeze Player", "Freeze player movement.", Category::Physics, Type::Toggle);
    add("launch_up", "Launch Upward", "Launch the player upward.", Category::Physics, Type::Action);
    add("launch_forward", "Launch Forward", "Launch the player forward.", Category::Physics, Type::Action);
    add("spin_player", "Spin Player", "Apply a spinning animation.", Category::Physics, Type::Action);
    add("slow_motion", "Player Slow Motion", "Adjust player movement speed.", Category::Physics, Type::Toggle);

    // UTILITY
    add("waypoint_tp", "Teleport to Waypoint", "Teleport to the map waypoint.", Category::Utility, Type::Action);
    add("coordinate_tp", "Teleport to Coordinates", "Open coordinate teleport settings.", Category::Utility, Type::Action);
    add("save_position", "Save Position", "Save the current player position.", Category::Utility, Type::Action);
    add("load_position", "Load Position", "Return to a saved position.", Category::Utility, Type::Action);
    add("heal_player", "Heal Player", "Restore player health.", Category::Utility, Type::Action);
    add("restore_armor", "Restore Armor", "Restore player armor.", Category::Utility, Type::Action);
    add("clean_player", "Clean Player", "Clean the player model.", Category::Utility, Type::Action);
    add("set_heading", "Set Heading", "Open player heading settings.", Category::Utility, Type::Action);
    add("disable_controls", "Disable Controls", "Disable player controls.", Category::Utility, Type::Toggle);
    add("reset_all", "Reset All Mods", "Disable all active player mods.", Category::Utility, Type::Action);
}

void setToggleCallback(ToggleCallback callback) {
    toggleCallback = callback;
}

void setActionCallback(ActionCallback callback) {
    actionCallback = callback;
}

std::vector<Mod>& getMods() {
    return mods;
}

const char* categoryName(Category category) {
    switch (category) {
        case Category::Survival: return "SURVIVAL";
        case Category::Movement: return "MOVEMENT";
        case Category::Appearance: return "APPEARANCE";
        case Category::Combat: return "COMBAT";
        case Category::Wanted: return "WANTED";
        case Category::Physics: return "PHYSICS";
        case Category::Utility: return "UTILITY";
    }
    return "UNKNOWN";
}

bool toggle(size_t index) {
    if (index >= mods.size()) return false;

    Mod& mod = mods[index];

    if (mod.type != Type::Toggle || !mod.available)
        return false;

    bool next = !mod.enabled;

    if (toggleCallback && !toggleCallback(mod.id, next))
        return false;

    mod.enabled = next;
    return true;
}

bool execute(size_t index) {
    if (index >= mods.size()) return false;

    Mod& mod = mods[index];

    if (mod.type != Type::Action || !mod.available)
        return false;

    if (mod.id == "reset_all") {
        reset();
        return true;
    }

    return actionCallback && actionCallback(mod.id);
}

void reset() {
    for (Mod& mod : mods) {
        if (mod.type == Type::Toggle && mod.enabled) {
            if (!toggleCallback || toggleCallback(mod.id, false))
                mod.enabled = false;
        }
    }
}

void setAvailable(const std::string& id, bool available) {
    for (Mod& mod : mods) {
        if (mod.id == id) {
            mod.available = available;
            if (!available) mod.enabled = false;
            return;
        }
    }
}

void setEnabled(const std::string& id, bool enabled) {
    for (Mod& mod : mods) {
        if (mod.id == id && mod.type == Type::Toggle) {
            if (!mod.available) return;

            if (!toggleCallback || toggleCallback(id, enabled))
                mod.enabled = enabled;

            return;
        }
    }
}

static std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

    return value;
}

std::vector<size_t> search(const std::string& query) {
    std::vector<size_t> results;
    const std::string term = lower(query);

    for (size_t i = 0; i < mods.size(); ++i) {
        if (term.empty() ||
            lower(mods[i].name).find(term) != std::string::npos ||
            lower(mods[i].description).find(term) != std::string::npos ||
            lower(mods[i].id).find(term) != std::string::npos) {
            results.push_back(i);
        }
    }

    return results;
}

std::vector<size_t> getCategory(Category category) {
    std::vector<size_t> results;

    for (size_t i = 0; i < mods.size(); ++i) {
        if (mods[i].category == category)
            results.push_back(i);
    }

    return results;
}

}
