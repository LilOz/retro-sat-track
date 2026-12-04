#pragma once

namespace orbit {
struct Observer {
    double latitude{}, longitude{}, altitudeMeters{};
    bool configured{};
};
} // namespace orbit
