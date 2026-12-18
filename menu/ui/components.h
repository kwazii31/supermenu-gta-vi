#pragma once

#include "theme.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace supermenu::ui {

enum class RowType {
    Action,
    Toggle,
    Slider,
    Submenu
};

struct RowInfo {
    RowType type = RowType::Action;
    std::string name;
    std::string detail;
    std::string value;
    bool enabled = false;
    bool available = true;
    bool favorite = false;
};

struct MenuHeader {
    std::string brand = "KWAZIKO";
    std::string title = "SUPERMENU";
    std::string version = "GTA VI";
};

struct CategoryInfo {
    std::string name;
    std::string breadcrumb;
    int index = 0;
    int count = 1;
};

} // namespace supermenu::ui
