#include "elements.hpp"
#include "orbit_model.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <vector>

namespace {
struct Drawing : orbit::Surface {
    using Shape = std::array<int, 4>;
    std::vector<Shape> lines, fills;

    void line(int x1, int y1, int x2, int y2, orbit::Color) override {
        lines.push_back({x1, y1, x2, y2});
    }
    void fillRect(int x, int y, int w, int h, orbit::Color) override {
        fills.push_back({x, y, w, h});
    }
};

void checkOrbitZoom() {
    orbit::Scene scene;
    scene.observer = "LOCAL";
    scene.objectCount = 1;
    auto& object = scene.objects[0];
    // View an eccentric equatorial orbit edge-on, with both apsides on the limb.
    object.position = {0, 1.2f, 0};
    object.orbit = {object.position, orbit::Position{2, 0, 0},
                    orbit::Position{0, -6.1f, 0}, orbit::Position{-2, 0, 0}};
    object.orbitCount = 4;
    orbit::Ui ui;
    ui.input(orbit::Action::home, scene, 0); // centre on (0, 0)
    auto check = [&](int earthRadius, int perigee, int apogee) {
        Drawing drawing;
        ui.draw(drawing, scene, 0);
        constexpr int x = 144, y = 166;
        auto contains = [](const auto& shapes, Drawing::Shape shape) {
            return std::find(shapes.begin(), shapes.end(), shape) != shapes.end();
        };
        assert(contains(drawing.fills, {x - earthRadius, y, 2 * earthRadius + 1, 1}));
        assert(contains(drawing.lines, {x + perigee, y, x, y}));
        assert(contains(drawing.lines, {x, y, x - apogee, y}));
        assert(contains(drawing.fills, {x + perigee - 2, y, 5, 1})); // beacon centre
    };
    check(122, 122, 122);
    ui.input(orbit::Action::zoomWide, scene, 0);
    check(20, 24, 122);
    ui.input(orbit::Action::zoomClose, scene, 0);
    check(122, 122, 122);
}
} // namespace

// Independent Skyfield reference for the CelesTrak Stations record of 2026-12-03.
int main() {
    checkOrbitZoom();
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
    assert(object.apsidesValid && object.apogeeKm > object.perigeeKm);
    assert(object.apogeeKm > 400 && object.apogeeKm < 450);
    assert(object.perigeeKm > 380 && object.perigeeKm < 430);
    assert(object.perigeeKm <= object.altitudeKm && object.altitudeKm <= object.apogeeKm);
    assert(object.orbitCount == orbit::maxOrbitPoints);
    assert(std::abs(object.position.x - object.orbit.front().x) < 0.00001);
    assert(std::abs(object.position.y - object.orbit.front().y) < 0.00001);
    assert(std::abs(object.position.z - object.orbit.front().z) < 0.00001);
    const auto distance = [](orbit::Position a, orbit::Position b) {
        return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
    };
    assert(distance(object.orbit.back(), object.orbit.front()) <
           1.05f * distance(object.orbit.front(), object.orbit[1]));
    model.startForecast(object, utc, observer);
    while (model.forecasting()) model.advanceForecast(object);
    assert(object.passCount > 0);
    const auto first = object.passes[0];
    orbit::PassTrace trace;
    assert(model.tracePass(first, trace));
    assert(trace.riseUtc == first.riseUtc && trace.durationSeconds == first.durationSeconds);
    assert(std::abs(trace.points.front().elevation - 10) < 0.2);
    assert(std::abs(trace.points.back().elevation - 10) < 0.2);
    assert(std::abs(trace.points[trace.points.size() / 2].elevation - 31) < 2);

    orbit::Scene scene;
    scene.observer = "LOCAL";
    scene.observerLatitude = observer.latitude;
    scene.observerLongitude = observer.longitude;
    scene.objects[0] = object;
    scene.objectCount = 1;
    scene.categoryCount = 1;
    scene.categories[0].entries[0] = {object.norad, object.name};
    scene.categories[0].entryCount = 1;
    orbit::Ui ui;
    using Action = orbit::Action;
    assert(ui.animate(300, true));
    assert(std::abs(ui.globeCentre(scene).longitude - 8.6f) < 0.001f);
    ui.input(Action::viewPush, scene, utc);
    assert(!ui.rotating());
    ui.input(Action::zoomWide, scene, utc);
    assert(ui.wideZoom() && !ui.rotating());
    scene.objects[0].position = {0, 1, 1};
    assert(std::abs(ui.globeCentre(scene).latitude - 45) < 0.001f);
    assert(std::abs(ui.globeCentre(scene).longitude - 90) < 0.001f);
    assert(ui.animate(650, true) && !ui.rotating());
    ui.input(Action::home, scene, utc);
    assert(std::abs(ui.globeCentre(scene).longitude - 90) < 0.001f);
    scene.objects[0].position = {0, 1, -1};
    assert(std::abs(ui.globeCentre(scene).latitude + 45) < 0.001f);
    scene.objectCount = 0;
    assert(std::abs(ui.globeCentre(scene).latitude - observer.latitude) < 0.001f);
    assert(std::abs(ui.globeCentre(scene).longitude - observer.longitude) < 0.001f);
    scene.objectCount = 1;
    scene.objects[0].position = object.position;
    const auto followed = ui.globeCentre(scene);
    ui.input(Action::viewPush, scene, utc);
    assert(ui.wideZoom() && ui.rotating());
    ui.input(Action::zoomClose, scene, utc);
    assert(!ui.wideZoom() && ui.rotating());
    assert(std::abs(ui.globeCentre(scene).longitude - followed.longitude) < 0.001f);
    assert(ui.animate(950, true));
    assert(std::abs(ui.globeCentre(scene).longitude - followed.longitude - 0.6f) < 0.001f);
    ui.input(Action::viewNext, scene, utc);
    assert(std::strcmp(ui.pageName(), "TELEMETRY") == 0 && !ui.animate(1250, true));
    ui.input(Action::viewNext, scene, utc);
    assert(std::strcmp(ui.pageName(), "PASS LIST") == 0);
    ui.input(Action::push, scene, utc);
    assert(ui.chartPass(scene, utc)->riseUtc == first.riseUtc);
    ui.input(Action::back, scene, utc);
    ui.input(Action::next, scene, utc);
    assert(ui.chartPass(scene, utc)->riseUtc == first.riseUtc);
    ui.input(Action::push, scene, utc);
    ui.input(Action::push, scene, utc);
    assert(std::strcmp(ui.pageName(), "PASS ELEVATION") == 0);
    ui.input(Action::viewNext, scene, utc);
    assert(ui.globePage());
    ui.input(Action::push, scene, utc);
    ui.input(Action::push, scene, utc);
    size_t group, row;
    assert(ui.browsing(group, row) && group == 0 && row == 0);
    ui.input(Action::push, scene, utc);
    assert(ui.globePage());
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
