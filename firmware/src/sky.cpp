#include "sky.hpp"
#include <astronomy.h>
#include <cmath>
#include <iterator>

namespace orbit {
namespace {
// The target index is persisted. Keep each list's order stable.
struct Body { const char* name; astro_body_t body; };
constexpr Body bodies[] = {
    {"MOON", BODY_MOON}, {"SUN", BODY_SUN}, {"MERCURY", BODY_MERCURY}, {"VENUS", BODY_VENUS},
    {"MARS", BODY_MARS}, {"JUPITER", BODY_JUPITER}, {"SATURN", BODY_SATURN},
    {"URANUS", BODY_URANUS}, {"NEPTUNE", BODY_NEPTUNE}
};
// ESA Hipparcos I/239: ICRS degrees at J1991.25, parallax in mas,
// proper motions in mas/year (RA includes cos(dec)).
struct Star { const char* name; double ra, dec, parallax, pmRa, pmDec; };
constexpr Star stars[] = {
    {"SIRIUS", 101.28854105, -16.71314306, 379.21, -546.01, -1223.08},
    {"POLARIS", 37.94614689, 89.26413805, 7.56, 44.22, -11.74},
    {"VEGA", 279.23410832, 38.78299311, 128.93, 201.02, 287.46},
    {"ARCTURUS", 213.91811403, 19.18726997, 88.85, -1093.45, -1999.40},
    {"CAPELLA", 79.17206517, 45.99902927, 77.29, 75.52, -427.13},
    {"ALTAIR", 297.69450860, 8.86738491, 194.44, 536.82, 385.54},
    {"DENEB", 310.35797270, 45.28033423, 1.01, 1.56, 1.55},
    {"BETELGEUSE", 88.79287161, 7.40703634, 7.63, 27.33, 10.86}
};
constexpr size_t firstStar = 100; // distinct from the solar-system indices

template<typename Entry, size_t Count>
void populate(Category& category, const char* name, const Entry (&entries)[Count]) {
    static_assert(Count <= maxEntriesPerCategory);
    category.name = name;
    category.entryCount = category.totalEntries = std::size(entries);
    for (size_t i = 0; i < category.entryCount; ++i)
        category.entries[i] = {0, entries[i].name}; // sky targets have no NORAD number
}
} // namespace

void populateSkyCatalog(Scene& scene) {
    populate(scene.categories[0], "SOLAR SYSTEM", bodies);
    populate(scene.categories[1], "BRIGHT STARS", stars);
}

size_t skyId(size_t category, size_t row) { return category == 0 ? row : firstStar + row; }

std::string_view skyName(size_t id) {
    if (id < std::size(bodies)) return bodies[id].name;
    if (id >= firstStar && id - firstStar < std::size(stars)) return stars[id - firstStar].name;
    return {};
}

bool observeSky(size_t id, int64_t utc, const Observer& observer, SkyPosition& result) {
    result = {};
    result.name = skyName(id);
    if (result.name.empty() || !observer.configured) return false;
    auto time = Astronomy_TimeFromDays((utc - 946728000.0) / 86400.0);
    astro_body_t body;
    if (id >= firstStar) {
        const auto& star = stars[id - firstStar];
        const double years = (2000.0 - 1991.25) + time.ut / 365.25;
        const double ra = star.ra + years * star.pmRa / (3600000 * std::cos(star.dec * DEG2RAD));
        const double dec = star.dec + years * star.pmDec / 3600000;
        body = BODY_STAR1;
        if (Astronomy_DefineStar(body, ra / 15, dec, 3261.56378 / star.parallax) != ASTRO_SUCCESS)
            return false;
    } else {
        body = bodies[id].body;
    }
    const astro_observer_t site{observer.latitude, observer.longitude, observer.altitudeMeters};
    const auto equ = Astronomy_Equator(body, &time, site, EQUATOR_OF_DATE, ABERRATION);
    if (equ.status != ASTRO_SUCCESS) return false;
    const auto horizon = Astronomy_Horizon(&time, site, equ.ra, equ.dec, REFRACTION_NONE);
    result.azimuth = horizon.azimuth;
    result.elevation = horizon.altitude;
    result.rightAscensionHours = equ.ra;
    result.declination = equ.dec;
    if (id >= firstStar) {
        result.distance = equ.dist / AU_PER_LY;
        result.distanceUnit = "LY";
    } else if (body == BODY_MOON) {
        result.distance = equ.dist * KM_PER_AU;
        result.distanceUnit = "KM";
    } else {
        result.distance = equ.dist;
        result.distanceUnit = "AU";
    }
    result.ready = std::isfinite(result.elevation) && std::isfinite(result.azimuth);
    return result.ready;
}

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
