#include "elements.hpp"
#include "orbit_model.hpp"
#include <cassert>
#include <cmath>
#include <cstring>

// Independent Skyfield reference for the CelesTrak Stations record of 2026-12-03.
int main() {
    char header[] = "NORAD_CAT_ID,OBJECT_NAME,EPOCH,MEAN_MOTION,ECCENTRICITY,INCLINATION,"
                    "RA_OF_ASC_NODE,ARG_OF_PERICENTER,MEAN_ANOMALY,BSTAR";
    char iss[] = "25544,ISS (ZARYA),2026-12-03T21:48:28.371744,15.49704486,.00073722,"
                 "51.6310,180.1497,92.8449,267.3383,.12189874E-3";
    orbit::GpCsv csv;
    orbit::Elements elements;
    assert(csv.header(header));
    assert(csv.record(iss, elements));

    orbit::OrbitModel model;
    orbit::Object object;
    constexpr int64_t utc = 1796342400;
    const orbit::Observer observer{51.5, -0.12, 25, true};
    assert(model.select(elements));
    assert(model.update(object, utc, observer));
    assert(std::abs(object.altitudeKm - 415.4444) < 0.05);
    assert(std::abs(object.speedKmPerSecond - 7.666708) < 0.001);
    assert(std::abs(object.azimuthDegrees - 286.7709) < 0.05);
    assert(std::abs(object.elevationDegrees + 34.4131) < 0.05);
    model.updateOrbit(object, utc);
    assert(object.orbitCount == orbit::maxOrbitPoints);
    assert(std::abs(object.position.x - object.orbit[0].x) < 0.00001);
    model.startForecast(object, utc, observer);
    while (model.forecasting()) model.advanceForecast(object);
    assert(object.passCount > 0);
    const auto first = object.passes[0];
    assert(std::abs(first.riseUtc - (utc + 10 * 3600 + 25 * 60 + 49)) <= 3);
    assert(std::abs(first.peakDegrees - 31) <= 1);
    assert(std::abs(first.durationSeconds - 360) <= 4);
    model.startForecast(object, first.riseUtc + 150, observer);
    while (model.forecasting()) model.advanceForecast(object);
    assert(std::abs(first.riseUtc - object.passes[0].riseUtc) <= 2);
    model.startForecast(object, utc, {});
    assert(!model.forecasting() && object.passCount == 0);

    char quoted[] = "100123,\"SAT, \"\"A\"\"\",2024-02-29T00:00:00.5Z,1.0027,0.001,1,2,3,4,0";
    assert(csv.record(quoted, elements));
    assert(elements.id == 100123 && std::strcmp(elements.name, "SAT, \"A\"") == 0);
    assert(elements.epoch == 1709164800.5);
    assert(model.select(elements) && model.update(object, 1709164800, {}));
    assert(object.altitudeKm > 35000 && object.altitudeKm < 36500);
    char invalid[] = "1,BAD,2025-02-29T00:00:00,14,0.1,10,20,30,40,0";
    assert(!csv.record(invalid, elements));
    char shortRow[] = "1,BAD";
    assert(!csv.record(shortRow, elements));
}
