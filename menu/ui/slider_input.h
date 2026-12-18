#pragma once

#include <algorithm>
#include <chrono>

namespace supermenu::ui {

class SliderInput {
public:
    using Clock = std::chrono::steady_clock;

    struct Config {
        int initialDelayMs = 1500;
        int repeatIntervalMs = 120;
    };

    explicit SliderInput(Config config = {})
        : config_(config) {}

    bool update(bool pressed) {
        const auto now = Clock::now();

        if (!pressed) {
            wasPressed_ = false;
            repeating_ = false;
            return false;
        }

        if (!wasPressed_) {
            wasPressed_ = true;
            repeating_ = false;
            pressedAt_ = now;
            lastRepeatAt_ = now;
            return true;
        }

        const auto heldMs =
            std::chrono::duration_cast<
                std::chrono::milliseconds
            >(now - pressedAt_).count();

        if (heldMs < config_.initialDelayMs)
            return false;

        if (!repeating_) {
            repeating_ = true;
            lastRepeatAt_ = now;
            return false;
        }

        const auto repeatMs =
            std::chrono::duration_cast<
                std::chrono::milliseconds
            >(now - lastRepeatAt_).count();

        if (repeatMs < config_.repeatIntervalMs)
            return false;

        lastRepeatAt_ = now;
        return true;
    }

    void reset() {
        wasPressed_ = false;
        repeating_ = false;
    }

private:
    Config config_;
    bool wasPressed_ = false;
    bool repeating_ = false;
    Clock::time_point pressedAt_{};
    Clock::time_point lastRepeatAt_{};
};

}
