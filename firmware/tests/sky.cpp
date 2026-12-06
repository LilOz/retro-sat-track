#include "sky.hpp"
#include <cmath>
#include <cstdio>

int main() {
    const orbit::Observer london{51.5074, -0.1278, 25, true};
    constexpr int64_t utc = 1796342400;
    orbit::Scene scene;
    orbit::populateSkyCatalog(scene);
    orbit::SkyPosition sky;
    if (scene.categories[0].entryCount != 9 || scene.categories[1].entryCount != 8) return 1;
    for (size_t group = 0; group < orbit::skyCategoryCount; ++group) {
        const auto& category = scene.categories[group];
        for (size_t row = 0; row < category.entryCount; ++row) {
            if (!orbit::observeSky(orbit::skyId(group, row), utc, london, sky) ||
                sky.name != category.at(row).name || sky.distance <= 0 ||
                sky.azimuth < 0 || sky.azimuth >= 360 || std::abs(sky.elevation) > 90) return 1;
        }
    }
    // JPL Horizons observer table, airless, at Charing Cross on 2026-12-04 00:00 UTC.
    for (const auto& reference : {std::array<double, 3>{0, 72.056918, -26.452771},
                                   std::array<double, 3>{5, 91.931941, 18.640187}}) {
        if (!orbit::observeSky(size_t(reference[0]), utc, london, sky) ||
            std::abs(sky.azimuth - reference[1]) > 0.04 || std::abs(sky.elevation - reference[2]) > 0.04) {
            std::fprintf(stderr, "Horizon mismatch: az %.4f, el %.4f\n", sky.azimuth, sky.elevation);
            return 1;
        }
    }
    if (!orbit::observeSky(orbit::skyId(1, 1), utc, london, sky) || sky.name != "POLARIS" ||
        std::abs(sky.elevation - london.latitude) > 1 || sky.distanceUnit != "LY") return 1;
    if (orbit::observeSky(0, utc, {}, sky) || sky.ready || sky.name != "MOON") return 1;
    const auto sun = orbit::sunDirection(utc);
    if (std::abs(std::hypot(sun.x, sun.y, sun.z) - 1) > 1e-5 || sun.x > -0.9 || sun.z > -.3) return 1;
    return orbit::observeSky(9999, utc, london, sky) ? 1 : 0;
}
