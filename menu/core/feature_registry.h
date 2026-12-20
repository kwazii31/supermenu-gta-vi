#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace supermenu {

enum class Category {
    Player,
    Spawners,
    Spawning,
    CriminalProfile,
    Movement,
    Vehicles,
    Weapons,
    World,
    Visuals,
    Teleport,
    Protection,
    Settings,
    NPC
};

enum class FeatureType {
    Toggle,
    Action,
    Slider
};

struct Feature {
    std::string id;
    std::string name;
    std::string description;
    Category category;
    FeatureType type;
    std::string group;
    bool available = false;
    bool enabled = false;
    bool favorite = false;
    float value = 0.f;
    float minValue = 0.f;
    float maxValue = 1.f;
    std::string unavailableReason;
    std::vector<std::string> aliases;
    std::string submenuPrefix;
    std::function<bool(bool)> onToggle;
    std::function<bool()> onAction;
    std::function<bool(float)> onValueChanged;
};

class FeatureRegistry {
public:
    void clear() { items_.clear(); }

    void add(Feature feature) {
        auto it = std::find_if(items_.begin(), items_.end(),
            [&](const Feature& item) {
                return item.id == feature.id;
            });

        if (it == items_.end())
            items_.push_back(std::move(feature));
        else
            *it = std::move(feature);
    }

    Feature* find(const std::string& id) {
        auto it = std::find_if(items_.begin(), items_.end(),
            [&](Feature& item) { return item.id == id; });
        return it == items_.end() ? nullptr : &*it;
    }

    const std::vector<Feature>& all() const { return items_; }
    std::vector<Feature>& all() { return items_; }

    std::vector<Feature*> byCategory(Category category) {
        std::vector<Feature*> result;
        for (Feature& feature : items_)
            if (feature.category == category)
                result.push_back(&feature);
        return result;
    }

    bool toggle(Feature& feature) {
        if (!feature.available ||
            feature.type != FeatureType::Toggle ||
            !feature.onToggle)
            return false;

        const bool next = !feature.enabled;
        if (!feature.onToggle(next))
            return false;

        feature.enabled = next;
        return true;
    }

    bool execute(Feature& feature) {
        return feature.available &&
            feature.type == FeatureType::Action &&
            feature.onAction &&
            feature.onAction();
    }

    bool setValue(Feature& feature, float value) {
        if (!feature.available ||
            feature.type != FeatureType::Slider ||
            !feature.onValueChanged)
            return false;

        const float minimum =
            feature.minValue;
        value = std::clamp(value, minimum, feature.maxValue);
        if (!feature.onValueChanged(value))
            return false;

        feature.value = value;
        return true;
    }

    void reset() {
        for (Feature& feature : items_) {
            if (feature.enabled && feature.onToggle &&
                feature.onToggle(false))
                feature.enabled = false;
        }
    }

private:
    std::vector<Feature> items_;
};

inline FeatureRegistry& registry() {
    static FeatureRegistry result;
    return result;
}

inline Feature makeToggle(
    std::string id,
    std::string name,
    std::string description,
    Category category,
    std::function<bool(bool)> callback = {}
) {
    Feature feature{
        std::move(id),
        std::move(name),
        std::move(description),
        category,
        FeatureType::Toggle
    };
    feature.available = static_cast<bool>(callback);
    feature.onToggle = std::move(callback);
    if (!feature.available)
        feature.unavailableReason = "SDK API not found";
    return feature;
}

inline Feature makeAction(
    std::string id,
    std::string name,
    std::string description,
    Category category,
    std::function<bool()> callback = {}
) {
    Feature feature{
        std::move(id),
        std::move(name),
        std::move(description),
        category,
        FeatureType::Action
    };
    feature.available = static_cast<bool>(callback);
    feature.onAction = std::move(callback);
    if (!feature.available)
        feature.unavailableReason = "SDK API not found";
    return feature;
}

inline Feature makeGroupedAction(
    std::string id,
    std::string name,
    std::string description,
    std::string group,
    Category category,
    std::function<bool()> callback = {}
) {
    Feature feature = makeAction(
        std::move(id),
        std::move(name),
        std::move(description),
        category,
        std::move(callback)
    );
    feature.group = std::move(group);
    return feature;
}

inline Feature makeSubmenu(
    std::string id,
    std::string name,
    std::string description,
    Category category,
    std::string submenuPrefix
) {
    Feature feature = makeAction(
        std::move(id),
        std::move(name),
        std::move(description),
        category,
        [] { return true; }
    );
    feature.submenuPrefix = std::move(submenuPrefix);
    return feature;
}

inline Feature makeSlider(
    std::string id,
    std::string name,
    std::string description,
    Category category,
    float minValue,
    float maxValue,
    std::function<bool(float)> callback = {}
) {
    Feature feature{
        std::move(id),
        std::move(name),
        std::move(description),
        category,
        FeatureType::Slider
    };
    feature.minValue = minValue;
    feature.maxValue = maxValue;
    feature.value = minValue;
    feature.available = static_cast<bool>(callback);
    feature.onValueChanged = std::move(callback);
    if (!feature.available)
        feature.unavailableReason = "SDK API not found";
    return feature;
}

} // namespace supermenu
