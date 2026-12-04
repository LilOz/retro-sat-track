#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace orbit {

// Fixed-size records allow the display to seek directly to a catalogue page in flash.
struct Elements {
    char name[48]{};
    uint32_t id{};
    double epoch{}; // fractional Unix seconds, UTC
    double motion{}; // revolutions/day
    double eccentricity{};
    double inclination{}, node{}, perigee{}, anomaly{}; // degrees
    double bstar{};
};

class GpCsv {
public:
    bool header(char* line);
    bool record(char* line, Elements& result) const;

private:
    std::array<size_t, 10> columns_{};
    size_t columnCount_{};
};

} // namespace orbit
