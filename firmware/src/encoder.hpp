#pragma once

#include "ui/orbit_ui.hpp"

#include <optional>

namespace orbit {

class Quadrature {
public:
    explicit Quadrature(uint8_t phase) : phase_(phase) {}

    int sample(uint8_t phase, uint8_t transitionsPerDetent) {
        // One-bit transitions add or subtract. Contact bounce retraces the same step.
        constexpr int8_t steps[4][4] = {{0, -1, 1, 0}, {1, 0, 0, -1},
                                         {-1, 0, 0, 1}, {0, 1, -1, 0}};
        if ((phase_ ^ phase) == 3) {
            // Both inputs changed between samples. Discard the incomplete detent.
            progress_ = 0;
        } else {
            progress_ += steps[phase_][phase];
        }
        phase_ = phase;

        if (progress_ == transitionsPerDetent || progress_ == -transitionsPerDetent) {
            const int direction = progress_ > 0 ? 1 : -1;
            progress_ = 0;
            return direction;
        }
        return 0;
    }

private:
    uint8_t phase_;
    int8_t progress_{};
};

class EncoderButton {
public:
    EncoderButton(bool down, uint32_t now) : rawDown_(down), down_(down), changedAt_(now) {}

    std::optional<orbit::Action> sample(bool rawDown, uint32_t now) {
        constexpr uint32_t debounceMs = 25;
        constexpr uint32_t holdMs = 600;
        if (rawDown != rawDown_) {
            rawDown_ = rawDown;
            changedAt_ = now;
        }
        if (rawDown_ != down_ && now - changedAt_ >= debounceMs) {
            down_ = rawDown_;
            if (down_) {
                pressedAt_ = changedAt_;
                armed_ = true;
            } else if (armed_) {
                armed_ = false;
                return changedAt_ - pressedAt_ >= holdMs ? orbit::Action::back : orbit::Action::push;
            }
        }
        if (armed_ && rawDown_ && now - pressedAt_ >= holdMs) {
            armed_ = false;
            return orbit::Action::back;
        }
        return std::nullopt;
    }

private:
    bool rawDown_;
    bool down_;
    uint32_t changedAt_;
    uint32_t pressedAt_{};
    bool armed_{};
};

bool startEncoder();
void printControlInputs();
bool readEncoder(orbit::Action& action);
void setEncoderTransitions(uint8_t transitions);

} // namespace orbit
