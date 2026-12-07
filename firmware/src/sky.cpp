#include "sky.hpp"
#include <astronomy.h>
#include <cmath>

namespace orbit {
Position sunDirection(int64_t utc) {
    auto time = Astronomy_TimeFromDays((utc - 946728000.0) / 86400.0);
    const auto equatorial = Astronomy_GeoVector(BODY_SUN, time, ABERRATION);
    const auto sun = Astronomy_RotateVector(Astronomy_Rotation_EQJ_EQD(&time), equatorial);
    if (sun.status != ASTRO_SUCCESS) return {};
    const double earthAngle = Astronomy_SiderealTime(&time) * 15 * DEG2RAD;
    const double length = std::hypot(sun.x, sun.y, sun.z);
    const double c = std::cos(earthAngle), s = std::sin(earthAngle);
    return {float((c * sun.x + s * sun.y) / length), float((c * sun.y - s * sun.x) / length),
            float(sun.z / length)};
}
} // namespace orbit
