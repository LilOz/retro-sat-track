#include "encoder.hpp"

#include <Arduino.h>

#include <atomic>

namespace orbit {
namespace {
constexpr int channelA = 4;
constexpr int channelB = 5;
constexpr int pushSwitch = 6;
constexpr auto samplePeriod = pdMS_TO_TICKS(1);
static_assert(samplePeriod > 0);

QueueHandle_t actions{};
std::atomic<uint8_t> transitionsPerDetent{4};

uint8_t phase() {
    return (digitalRead(channelA) == HIGH ? 2 : 0) | (digitalRead(channelB) == HIGH ? 1 : 0);
}

void sampleEncoder(void*) {
    // The TFT can occupy the main loop for an entire frame. Sample independently.
    auto lastSample = xTaskGetTickCount();
    auto transitions = transitionsPerDetent.load(std::memory_order_relaxed);
    Quadrature rotation(phase());
    EncoderButton button(digitalRead(pushSwitch) == LOW, millis());
    while (true) {
        vTaskDelayUntil(&lastSample, samplePeriod);
        const auto pins = phase();
        const auto setting = transitionsPerDetent.load(std::memory_order_relaxed);
        if (setting != transitions) {
            rotation = Quadrature(pins);
            transitions = setting;
        }
        const auto step = rotation.sample(pins, transitions);
        if (step != 0) {
            const auto action = step > 0 ? orbit::Action::next : orbit::Action::previous;
            xQueueSend(actions, &action, 0);
        }
        const auto press = button.sample(digitalRead(pushSwitch) == LOW, millis());
        if (press) xQueueSend(actions, &*press, 0);
    }
}
} // namespace

bool startEncoder() {
    pinMode(channelA, INPUT_PULLUP);
    pinMode(channelB, INPUT_PULLUP);
    pinMode(pushSwitch, INPUT_PULLUP);
    actions = xQueueCreate(64, sizeof(orbit::Action));
    if (!actions) return false;
    if (xTaskCreate(sampleEncoder, "orbit-encoder", 2048, nullptr, 2, nullptr) == pdPASS) return true;
    vQueueDelete(actions);
    actions = nullptr;
    return false;
}

bool readEncoder(orbit::Action& action) {
    return actions && xQueueReceive(actions, &action, 0) == pdPASS;
}

void setEncoderTransitions(uint8_t transitions) {
    transitionsPerDetent.store(transitions, std::memory_order_relaxed);
}

} // namespace orbit
