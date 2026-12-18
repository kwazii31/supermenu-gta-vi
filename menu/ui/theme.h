#pragma once

#include <cstdint>

namespace supermenu::ui {

struct Theme {
    uint32_t canvas = 0x08090CFA;
    uint32_t panel = 0x111318FA;
    uint32_t panel2 = 0x171A20FA;
    uint32_t divider = 0x2A2D34FF;
    uint32_t accent = 0xA91F32FF;
    uint32_t accentSoft = 0xC62F42FF;
    uint32_t selected = 0x262A31FF;
    uint32_t text = 0xF7F7F8FF;
    uint32_t muted = 0x9EA3ADFF;
    uint32_t on = 0x64E58AFF;
    uint32_t off = 0xD96B72FF;
};

struct Layout {
    float width = 0.250f;
    float height = 0.815f;
    float x = 0.045f;
    float y = 0.065f;
    float header = 0.085f;
    float category = 0.055f;
    float row = 0.055f;
    float description = 0.085f;
    float footer = 0.045f;
    float padding = 0.014f;
};

struct Typography {
    float brand = 0.028f;
    float section = 0.014f;
    float category = 0.012f;
    float feature = 0.015f;
    float description = 0.012f;
    float footer = 0.0105f;
};

inline const Theme& theme() {
    static Theme value;
    return value;
}

inline Layout layout(float scale = 1.f) {
    Layout value;
    value.width = 0.250f * scale;
    value.height = 0.815f * scale;
    value.header *= scale;
    value.category *= scale;
    value.row *= scale;
    value.description *= scale;
    value.footer *= scale;
    value.padding *= scale;
    return value;
}

inline Typography typography(float scale = 1.f) {
    Typography value;
    value.brand *= scale;
    value.section *= scale;
    value.category *= scale;
    value.feature *= scale;
    value.description *= scale;
    value.footer *= scale;
    return value;
}

} // namespace supermenu::ui
