#include "encoder.hpp"

#include <Arduino.h>

#include <atomic>

namespace orbit {
namespace {
struct EncoderPins {
    int a, b, push;
    Action previous, next, click, hold;
};
constexpr EncoderPins viewPins{4, 5, 6, Action::viewPrevious, Action::viewNext, Action::home, Action::home};
constexpr EncoderPins selectPins{16, 17, 18, Action::previous, Action::next, Action::push, Action::back};
constexpr int holdPin = 7;
constexpr int gridPin = 8;
constexpr auto samplePeriod = pdMS_TO_TICKS(1);
static_assert(samplePeriod > 0);

QueueHandle_t actions{};
std::atomic<uint8_t> transitionsPerDetent{4};

struct Encoder {
    explicit Encoder(const EncoderPins& wiring) : pins(wiring), rotation(phase()),
        button(digitalRead(pins.push) == LOW, millis()) {}

    uint8_t phase() const {
        return (digitalRead(pins.a) == HIGH ? 2 : 0) | (digitalRead(pins.b) == HIGH ? 1 : 0);
    }

    void sample(uint8_t transitions) {
        const auto step = rotation.sample(phase(), transitions);
        if (step) {
            const auto action = step > 0 ? pins.next : pins.previous;
            xQueueSend(actions, &action, 0);
        }
        if (const auto press = button.sample(digitalRead(pins.push) == LOW, millis())) {
            const auto action = *press == Action::push ? pins.click : pins.hold;
            xQueueSend(actions, &action, 0);
        }
    }

    const EncoderPins& pins;
    Quadrature rotation;
    EncoderButton button;
};

struct Toggle {
    void sample(uint32_t now) {
        const bool closed = digitalRead(pin) == LOW;
        if (closed != raw) {
            raw = closed;
            changed = now;
        }
        if ((!initialized || stable != raw) && now - changed >= 25) {
            stable = raw;
            const auto action = stable ? on : off;
            initialized = xQueueSend(actions, &action, 0) == pdPASS;
        }
    }

    int pin;
    Action on, off;
    bool raw{}, stable{}, initialized{};
    uint32_t changed{};
};

void sampleControls(void*) {
    // The TFT can occupy the main loop for an entire frame. Sample independently.
    auto lastSample = xTaskGetTickCount();
    auto transitions = transitionsPerDetent.load(std::memory_order_relaxed);
    Encoder view(viewPins), select(selectPins);
    Toggle hold{holdPin, Action::holdOn, Action::holdOff};
    Toggle grid{gridPin, Action::gridOn, Action::gridOff};
    while (true) {
        vTaskDelayUntil(&lastSample, samplePeriod);
        const auto setting = transitionsPerDetent.load(std::memory_order_relaxed);
        if (setting != transitions) {
            view.rotation = Quadrature(view.phase());
            select.rotation = Quadrature(select.phase());
            transitions = setting;
        }
        view.sample(transitions);
        select.sample(transitions);
        const auto now = millis();
        hold.sample(now);
        grid.sample(now);
    }
}
} // namespace

bool startEncoder() {
    for (const int pin : {viewPins.a, viewPins.b, viewPins.push, selectPins.a, selectPins.b, selectPins.push,
                          holdPin, gridPin}) pinMode(pin, INPUT_PULLUP);
    actions = xQueueCreate(64, sizeof(orbit::Action));
    if (!actions) return false;
    if (xTaskCreate(sampleControls, "orbit-controls", 3072, nullptr, 2, nullptr) == pdPASS) return true;
    vQueueDelete(actions);
    actions = nullptr;
    return false;
}

void printControlInputs() {
    Serial.printf("VIEW %d%d%d | SELECT %d%d%d | HOLD %s | GRID %s\n",
        digitalRead(viewPins.a), digitalRead(viewPins.b), digitalRead(viewPins.push),
        digitalRead(selectPins.a), digitalRead(selectPins.b), digitalRead(selectPins.push),
        digitalRead(holdPin) == LOW ? "on" : "off", digitalRead(gridPin) == LOW ? "on" : "off");
}

bool readEncoder(orbit::Action& action) {
    return actions && xQueueReceive(actions, &action, 0) == pdPASS;
}

void setEncoderTransitions(uint8_t transitions) {
    transitionsPerDetent.store(transitions, std::memory_order_relaxed);
}

} // namespace orbit
