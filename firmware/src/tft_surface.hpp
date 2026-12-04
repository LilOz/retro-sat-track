#pragma once

#include "ui/orbit_ui.hpp"
#include <TFT_eSPI.h>

namespace orbit {
constexpr int bandHeight = 16;
static_assert(orbit::height % bandHeight == 0);
static_assert(orbit::width % 2 == 0);
constexpr size_t bandBytes = orbit::width * bandHeight / 2;
class TftSurface final : public orbit::Surface {
public:
    explicit TftSurface(TFT_eSPI& display) : sprite_(&display) {}

    bool begin() {
        sprite_.setColorDepth(4);
        pixels_ = static_cast<const uint8_t*>(sprite_.createSprite(orbit::width, orbit::height));
        return pixels_ != nullptr;
    }

    void fillRect(int x, int y, int w, int h, orbit::Color color) override {
        sprite_.fillRect(x, y, w, h, index(color));
    }

    void line(int x1, int y1, int x2, int y2, orbit::Color color) override {
        sprite_.drawLine(x1, y1, x2, y2, index(color));
    }

    void present() {
        if (firstFrame_) {
            const auto start = millis();
            sprite_.pushSprite(0, 0);
            Serial.printf("First frame sent in %lu ms\n", millis() - start);
        }
        for (size_t band = 0; band < hashes_.size(); ++band) {
            const auto* start = pixels_ + band * bandBytes;
            uint32_t hash = 2166136261u;
            for (size_t i = 0; i < bandBytes; ++i) hash = (hash ^ start[i]) * 16777619u;
            if (!firstFrame_ && hash != hashes_[band]) {
                const int y = band * bandHeight;
                sprite_.pushSprite(0, y, 0, y, orbit::width, bandHeight);
            }
            hashes_[band] = hash;
        }
        firstFrame_ = false;
    }

private:
    uint8_t index(orbit::Color color) {
        for (uint8_t i = 0; i < paletteSize_; ++i) {
            if (palette_[i] == color) return i;
        }
        if (paletteSize_ == palette_.size()) {
            if (!paletteOverflow_) Serial.println("Display palette exceeds 16 colours");
            paletteOverflow_ = true;
            return 0;
        }
        palette_[paletteSize_] = color;
        sprite_.setPaletteColor(paletteSize_, color);
        return paletteSize_++;
    }

    // Packed pixels preserve the renderer's RGB565 palette using 75 KiB of RAM.
    TFT_eSprite sprite_;
    const uint8_t* pixels_{};
    std::array<orbit::Color, 16> palette_{};
    std::array<uint32_t, orbit::height / bandHeight> hashes_{};
    uint8_t paletteSize_{};
    bool firstFrame_{true};
    bool paletteOverflow_{};
};

} // namespace orbit
