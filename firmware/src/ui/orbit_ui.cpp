#include "orbit_ui.hpp"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cmath>
#include <cstdio>

namespace orbit {
namespace {

#include "coastlines.hpp"

constexpr Color rgb(int red, int green, int blue) {
    return static_cast<Color>(((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3));
}

constexpr Color background = rgb(8, 23, 19);
constexpr Color ocean = rgb(17, 59, 49);
constexpr Color rules = rgb(25, 59, 44);
constexpr Color gridLine = rgb(31, 73, 54);
constexpr Color muted = rgb(121, 169, 135);
constexpr Color coast = rgb(125, 191, 143);
constexpr Color green = rgb(161, 248, 162);
constexpr Color pale = rgb(197, 250, 190);
constexpr Color highlight = rgb(229, 255, 175);
constexpr Color orbitFar = rgb(78, 109, 72);
constexpr Color rowFill = rgb(22, 59, 43);
constexpr Color nightOcean = rgb(3, 15, 21);
constexpr Color twilightOcean = rgb(10, 37, 37);
constexpr Color amber = rgb(255, 190, 115);
constexpr Color nightCoast = rgb(61, 115, 96);
constexpr Color satelliteBeacon = rgb(120, 248, 255);
constexpr float radians = 0.01745329252f;
constexpr int globeX = 144;
constexpr int globeY = 166;
constexpr int globeRadius = 122;

using Glyph = std::array<uint8_t, 5>;

// Column bitmaps, with bit 0 at the top.
constexpr Glyph digits[] = {
    {0x3e,0x51,0x49,0x45,0x3e}, {0x00,0x42,0x7f,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4b,0x31},
    {0x18,0x14,0x12,0x7f,0x10}, {0x27,0x45,0x45,0x45,0x39},
    {0x3c,0x4a,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1e},
};
constexpr Glyph letters[] = {
    {0x7e,0x11,0x11,0x11,0x7e}, {0x7f,0x49,0x49,0x49,0x36},
    {0x3e,0x41,0x41,0x41,0x22}, {0x7f,0x41,0x41,0x22,0x1c},
    {0x7f,0x49,0x49,0x49,0x41}, {0x7f,0x09,0x09,0x09,0x01},
    {0x3e,0x41,0x49,0x49,0x7a}, {0x7f,0x08,0x08,0x08,0x7f},
    {0x00,0x41,0x7f,0x41,0x00}, {0x20,0x40,0x41,0x3f,0x01},
    {0x7f,0x08,0x14,0x22,0x41}, {0x7f,0x40,0x40,0x40,0x40},
    {0x7f,0x02,0x0c,0x02,0x7f}, {0x7f,0x04,0x08,0x10,0x7f},
    {0x3e,0x41,0x41,0x41,0x3e}, {0x7f,0x09,0x09,0x09,0x06},
    {0x3e,0x41,0x51,0x21,0x5e}, {0x7f,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31}, {0x01,0x01,0x7f,0x01,0x01},
    {0x3f,0x40,0x40,0x40,0x3f}, {0x1f,0x20,0x40,0x20,0x1f},
    {0x7f,0x20,0x18,0x20,0x7f}, {0x63,0x14,0x08,0x14,0x63},
    {0x03,0x04,0x78,0x04,0x03}, {0x61,0x51,0x49,0x45,0x43},
};

Glyph glyph(char ch) {
    if (ch >= 'A' && ch <= 'Z') return letters[ch - 'A'];
    if (ch >= '0' && ch <= '9') return digits[ch - '0'];

    switch (ch) {
    case 'i': return {0x00,0x44,0x7d,0x40,0x00};
    case 'k': return {0x7f,0x10,0x28,0x44,0x00};
    case 'm': return {0x7c,0x04,0x38,0x04,0x78};
    case 'n': return {0x7c,0x08,0x04,0x04,0x78};
    case 's': return {0x48,0x54,0x54,0x54,0x20};
    case ' ': return {};
    case '.': return {0x00,0x60,0x60,0x00,0x00};
    case ':': return {0x00,0x36,0x36,0x00,0x00};
    case '/': return {0x20,0x10,0x08,0x04,0x02};
    case '-': return {0x08,0x08,0x08,0x08,0x08};
    case '(': return {0x00,0x1C,0x22,0x41,0x00};
    case ')': return {0x00,0x41,0x22,0x1C,0x00};
    case '^': return {0x02,0x05,0x02,0x00,0x00}; // Degree mark.
    default:
        if (ch >= 'a' && ch <= 'z') return letters[ch - 'a'];
        return {0x02,0x01,0x51,0x09,0x06};
    }
}

void text(Surface& out, int x, int y, std::string_view value, Color color,
          int scale = 1, int right = width) {
    for (char ch : value) {
        if (x + 5 * scale > right) break;
        const auto columns = glyph(ch);
        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 7; ++row) {
                if (columns[col] & (1u << row)) {
                    out.fillRect(x + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }
        x += 6 * scale;
    }
}

void horizontal(Surface& out, int y, Color color = rules) {
    out.fillRect(12, y, 456, 1, color);
}

template <typename... Args>
void print(Surface& out, int x, int y, Color color, int scale, const char* format, Args... args) {
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, format, args...);
    text(out, x, y, buffer, color, scale);
}

struct Projected {
    float x;
    float y;
    float depth;
};

float dot(Position a, Position b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Position geographic(float latitude, float longitude) {
    const float lat = latitude * radians;
    const float lon = longitude * radians;
    return {std::cos(lat) * std::cos(lon), std::cos(lat) * std::sin(lon), std::sin(lat)};
}

Position unit(Position p) {
    const float length = std::sqrt(dot(p, p));
    return length > 0 ? Position{p.x / length, p.y / length, p.z / length} : Position{};
}

class GlobeProjection {
public:
    explicit GlobeProjection(GlobeCentre centre)
        : toward_(geographic(centre.latitude, centre.longitude)),
          east_(geographic(0, centre.longitude + 90)),
          north_(geographic(centre.latitude + 90, centre.longitude)) {}

    Projected project(Position position) const {
        return {globeX + globeRadius * dot(east_, position),
                globeY - globeRadius * dot(north_, position), dot(toward_, position)};
    }

private:
    Position toward_;
    Position east_;
    Position north_;
};

void segment(Surface& out, Projected a, Projected b, Color color) {
    out.line(std::lround(a.x), std::lround(a.y), std::lround(b.x), std::lround(b.y), color);
}

Projected horizon(Projected a, Projected b) {
    const float fraction = a.depth / (a.depth - b.depth);
    return {a.x + fraction * (b.x - a.x), a.y + fraction * (b.y - a.y), 0};
}

void frontSegment(Surface& out, Projected a, Projected b, Color color) {
    if (a.depth < 0 && b.depth < 0) return;
    if (a.depth < 0) a = horizon(a, b);
    if (b.depth < 0) b = horizon(a, b);
    segment(out, a, b, color);
}

void circle(Surface& out, int x, int y, int radius, Color color, bool filled = false) {
    for (int dy = -radius; dy <= radius; ++dy) {
        const int dx = static_cast<int>(std::sqrt(radius * radius - dy * dy));
        if (filled) {
            out.fillRect(x - dx, y + dy, 2 * dx + 1, 1, color);
        } else {
            const int innerRadius = radius - 1;
            const int innerSquared = innerRadius * innerRadius - dy * dy;
            if (innerSquared < 0) {
                out.fillRect(x - dx, y + dy, 2 * dx + 1, 1, color);
            } else {
                const int inner = static_cast<int>(std::sqrt(innerSquared));
                out.fillRect(x - dx, y + dy, dx - inner, 1, color);
                out.fillRect(x + inner + 1, y + dy, dx - inner, 1, color);
            }
        }
    }
}

void shadeGlobe(Surface& out, const GlobeProjection& projection, Position sun) {
    if (dot(sun, sun) < 0.5f) return;
    const auto lighting = projection.project(sun);
    const float sx = (lighting.x - globeX) / globeRadius;
    const float sy = (lighting.y - globeY) / globeRadius;
    // Paint runs of equal solar zenith angle in narrow horizontal bands.
    constexpr int block = 3;
    for (int y = -globeRadius; y <= globeRadius; y += block) {
        const int rows = std::min(block, globeRadius - y + 1);
        const int edge = std::max(std::abs(y), std::abs(y + rows - 1));
        const int radiusSquared = globeRadius * globeRadius - edge * edge;
        const int half = static_cast<int>(std::sqrt(radiusSquared));
        Color prior = ocean;
        int run = -half;
        for (int x = -half; x <= half; x += block) {
            const float depth = std::sqrt(float(radiusSquared - x * x));
            const float illumination = sx * x + sy * y + lighting.depth * depth;
            const auto shade = illumination < -0.1f * globeRadius ? nightOcean :
                               illumination < 0.06f * globeRadius ? twilightOcean : ocean;
            if (shade == prior) continue;
            if (prior != ocean) out.fillRect(globeX + run, globeY + y, x - run, rows, prior);
            run = x;
            prior = shade;
        }
        if (prior != ocean) out.fillRect(globeX + run, globeY + y, half - run + 1, rows, prior);
    }
}

void graticule(Surface& out, const GlobeProjection& projection) {
    for (int lat = -60; lat <= 60; lat += 30) {
        auto last = projection.project(geographic(lat, -180));
        for (int lon = -175; lon <= 180; lon += 5) {
            const auto point = projection.project(geographic(lat, lon));
            frontSegment(out, last, point, gridLine);
            last = point;
        }
    }
    for (int lon = -180; lon < 180; lon += 30) {
        auto last = projection.project(geographic(-90, lon));
        for (int lat = -85; lat <= 90; lat += 5) {
            const auto point = projection.project(geographic(lat, lon));
            frontSegment(out, last, point, gridLine);
            last = point;
        }
    }
}

void drawCoasts(Surface& out, const GlobeProjection& projection, Position sun) {
    std::size_t index = 0;
    for (auto size : coastRingSizes) {
        Projected last{};
        for (int i = 0; i < size; ++i) {
            const auto vertex = coastPoints[index++];
            const auto location = geographic(vertex.latitude * .01f, vertex.longitude * .01f);
            const auto point = projection.project(location);
            if (i > 0) frontSegment(out, last, point, dot(location, sun) < -.1f ? nightCoast : coast);
            last = point;
        }
    }
}

void drawOrbit(Surface& out, const Object& object, const GlobeProjection& projection) {
    const auto count = std::min(object.orbitCount, object.orbit.size());
    if (count < 2) return;
    std::array<Projected, maxOrbitPoints> path{};
    for (std::size_t i = 0; i < count; ++i)
        path[i] = projection.project(unit(object.orbit[i]));

    // Draw the far side first so a crossing stays readable. The last point
    // explicitly joins the first in both the far and near clipping passes.
    for (const bool farSide : {true, false}) {
        auto last = path[count - 1];
        for (std::size_t i = 0; i < count; ++i) {
            const auto point = path[i];
            if (farSide) {
                frontSegment(out, {last.x, last.y, -last.depth},
                             {point.x, point.y, -point.depth}, orbitFar);
            } else {
                frontSegment(out, last, point, highlight);
            }
            last = point;
        }
    }
}

void drawGroundTrack(Surface& out, const Object& object, const GlobeProjection& projection) {
    const auto& track = object.groundTrack;
    if (!track.valid) return;
    auto last = projection.project(unit(track.points.front()));
    for (std::size_t i = 1; i < track.points.size(); ++i) {
        const auto point = projection.project(unit(i == groundTrackNow ? object.position : track.points[i]));
        if (i <= groundTrackNow) {
            const Projected dash{(last.x + point.x) / 2, (last.y + point.y) / 2,
                                 (last.depth + point.depth) / 2};
            frontSegment(out, last, dash, orbitFar);
        } else {
            frontSegment(out, last, point, highlight);
        }
        last = point;
    }
}

std::size_t objectCount(const Scene& scene) {
    return std::min(scene.objectCount, scene.objects.size());
}

std::size_t categoryCount(const Scene& scene) {
    return std::min(scene.categoryCount, scene.categories.size());
}

std::size_t entryCount(const Category& category) {
    return std::max(category.totalEntries, category.entryCount);
}

std::size_t validRow(std::size_t index, std::size_t count) {
    return count == 0 ? 0 : std::min(index, count - 1);
}

std::size_t stepRow(std::size_t index, std::size_t count, bool forward) {
    const auto row = validRow(index, count);
    if (forward) return validRow(row + 1, count);
    return row == 0 ? 0 : row - 1;
}

struct Selection {
    CatalogEntry entry;
    const Object* object = nullptr;
};

Selection tracked(const Object& object) {
    return {{object.norad, object.name}, &object};
}

Selection selectedObject(const Scene& scene, uint32_t norad) {
    const auto objects = objectCount(scene);
    const auto categories = categoryCount(scene);
    if (norad != 0) {
        for (std::size_t i = 0; i < objects; ++i) {
            if (scene.objects[i].norad == norad) return tracked(scene.objects[i]);
        }
        for (std::size_t i = 0; i < categories; ++i) {
            const auto& category = scene.categories[i];
            for (std::size_t j = 0; j < category.entryCount; ++j) {
                const auto& entry = category.entries[j];
                if (entry.norad == norad) return {entry};
            }
        }
    }
    if (objects != 0) return tracked(scene.objects[0]);
    for (std::size_t i = 0; i < categories; ++i) {
        const auto& category = scene.categories[i];
        if (category.entryCount != 0) return {category.entries[0]};
    }
    return {};
}

template <typename RowName>
void picker(Surface& out, std::size_t count, std::size_t selected, RowName name,
            std::string_view empty) {
    constexpr std::size_t visibleRows = 7;
    constexpr int top = 43;
    constexpr int pitch = 36;
    constexpr int rowHeight = 31;

    if (count == 0) {
        text(out, 18, 55, empty, pale, 2);
        return;
    }

    selected = validRow(selected, count);
    const auto maxStart = count > visibleRows ? count - visibleRows : 0;
    const auto start = selected > 3 ? std::min(selected - 3, maxStart) : 0;
    const auto end = std::min(start + visibleRows, count);
    for (std::size_t i = start; i < end; ++i) {
        const int y = top + static_cast<int>(i - start) * pitch;
        if (i == selected) out.fillRect(12, y, 438, rowHeight, rowFill);
        text(out, 20, y + 8, name(i), i == selected ? pale : green, 2, 444);
        if (i + 1 < end) out.fillRect(12, y + rowHeight + 2, 438, 1, rules);
    }

    if (maxStart != 0) {
        constexpr int trackHeight = (visibleRows - 1) * pitch + rowHeight;
        const int thumbHeight = trackHeight * visibleRows / count;
        const int thumbOffset = (trackHeight - thumbHeight) * start / maxStart;
        out.fillRect(460, top, 2, trackHeight, rules);
        out.fillRect(459, top + thumbOffset, 4, thumbHeight, muted);
    }
    print(out, 410, 309, muted, 1, "%02u / %02u", static_cast<unsigned>(selected + 1),
          static_cast<unsigned>(count));
}

bool passEnded(const Pass& pass, int64_t now) {
    return pass.riseUtc + pass.durationSeconds <= now;
}

std::size_t passEnd(const Object& object) {
    return std::min(object.passCount, object.passes.size());
}

std::size_t firstPass(const Object& object, int64_t now) {
    const auto end = passEnd(object);
    std::size_t start = 0;
    while (start < end && passEnded(object.passes[start], now)) ++start;
    return start;
}

std::size_t wrapped(std::size_t index, std::size_t count, bool forward) {
    return (index + (forward ? 1 : count - 1)) % count;
}

void globe(Surface& out, const Scene& scene, const Object* selected,
           GlobeCentre centre, int64_t utc, int pulseRadius, bool ground) {
    const GlobeProjection projection(centre);
    circle(out, globeX, globeY, globeRadius, ocean, true);
    shadeGlobe(out, projection, scene.sun);
    graticule(out, projection);
    drawCoasts(out, projection, scene.sun);
    circle(out, globeX, globeY, globeRadius, coast);
    if (selected) {
        if (ground) drawGroundTrack(out, *selected, projection);
        else drawOrbit(out, *selected, projection);
    }
    for (std::size_t i = 0; i < objectCount(scene); ++i) {
        const auto& object = scene.objects[i];
        if (&object == selected) continue;
        const auto mark = projection.project(unit(object.position));
        if (mark.depth >= 0) out.fillRect(std::lround(mark.x) - 2, std::lround(mark.y) - 2, 5, 5, green);
    }
    if (!scene.observer.empty()) {
        const auto site = geographic(scene.observerLatitude, scene.observerLongitude);
        const auto mark = projection.project(site);
        if (mark.depth >= 0) {
            const int x = std::lround(mark.x), y = std::lround(mark.y);
            int ring = 4;
            if (selected) {
                const auto first = firstPass(*selected, utc);
                if (first < passEnd(*selected) && selected->passes[first].riseUtc - utc <= 300)
                    ring = 6 + (utc % 2 != 0 ? 2 : 0);
            }
            circle(out, x, y, ring, amber);
            out.fillRect(x, y, 1, 1, amber);
            text(out, x > globeX ? x - 33 : x + 9, y > globeY ? y - 13 : y + 8, "SITE", amber);
        }
    }
    if (!selected) return;
    const auto mark = projection.project(unit(selected->position));
    if (mark.depth >= 0) {
        const int x = std::lround(mark.x), y = std::lround(mark.y);
        circle(out, x, y, pulseRadius + 1, background);
        circle(out, x, y, pulseRadius, satelliteBeacon);
        circle(out, x, y, 4, background, true);
        circle(out, x, y, 2, satelliteBeacon, true);
    } else {
        const float dx = mark.x - globeX, dy = mark.y - globeY;
        const float length = std::hypot(dx, dy);
        if (length > 1) {
            const float scale = (globeRadius - 3) / length;
            const int x = std::lround(globeX + dx * scale), y = std::lround(globeY + dy * scale);
            circle(out, x, y, pulseRadius - 3, muted);
            out.fillRect(x, y, 1, 1, satelliteBeacon);
        }
    }
}

void earth(Surface& out, const Scene& scene, const Selection& selected,
           GlobeCentre centre, int64_t now, int pulseRadius, bool ground) {
    globe(out, scene, selected.object, centre, now, pulseRadius, ground);
    out.fillRect(294, 43, 1, 248, rules);
    if (selected.entry.norad == 0) {
        text(out, 308, 73, "NO OBJECTS", pale, 2);
        if (scene.sourceLabel == "NO WIFI") {
            text(out, 308, 121, "CONNECT WI-FI", green, 2);
            text(out, 308, 153, "USB SERIAL 115200", muted);
        } else if (scene.sourceLabel == "CLOCK") {
            text(out, 308, 121, "WAITING FOR UTC", muted);
        } else {
            text(out, 308, 121, "CHECK SERIAL LOG", muted);
        }
        return;
    }
    const auto nameScale = selected.entry.name.size() <= 8 ? 3 : 2;
    text(out, 308, 54, scene.favorite ? "FAVOURITE" : "TRACKING", muted);
    text(out, 308, 74, selected.entry.name, pale, nameScale, 468);
    print(out, 308, 103, muted, 1, "NORAD %" PRIu32, selected.entry.norad);
    if (const auto* object = selected.object) {
        text(out, 308, 123, "APOGEE", muted);
        text(out, 308, 158, "PERIGEE", muted);
        if (object->apsidesValid) {
            print(out, 308, 135, pale, 2, "%.1f km", object->apogeeKm);
            print(out, 308, 170, pale, 2, "%.1f km", object->perigeeKm);
        } else {
            text(out, 308, 135, "--", pale, 2);
            text(out, 308, 170, "--", pale, 2);
        }
        text(out, 308, 193, "ALTITUDE", muted);
        print(out, 308, 205, satelliteBeacon, 2, "%.1f km", object->altitudeKm);
        text(out, 308, 228, "VELOCITY", muted);
        print(out, 308, 240, satelliteBeacon, 2, "%.2f km/s", object->speedKmPerSecond);
    }
    if (scene.clockReady) {
        const auto seconds = now % 86400;
        print(out, 308, 276, green, 2, "%02" PRId64 ":%02" PRId64 " UTC",
              seconds / 3600, seconds / 60 % 60);
    }
}

void details(Surface& out, const Object& object, bool observerConfigured) {
    constexpr int left = 18;
    constexpr int right = 254;
    out.fillRect(237, 43, 1, 106, rules);
    horizontal(out, 155);

    text(out, left, 44, "TELEMETRY", green);
    text(out, right, 44, "LOOK ANGLES", green);
    text(out, left, 66, "ALTITUDE", muted);
    text(out, right, 66, "AZIMUTH", muted);
    text(out, left, 108, "SPEED", muted);
    text(out, right, 108, "ELEVATION", muted);
    print(out, left, 81, pale, 2, "%.1f km", object.altitudeKm);
    print(out, left, 123, pale, 2, "%.2f km/s", object.speedKmPerSecond);
    if (observerConfigured) {
        constexpr const char* directions[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
        const auto direction = static_cast<unsigned>(std::lround(object.azimuthDegrees / 45)) % 8;
        print(out, right, 81, pale, 2, "%05.1f^ %s", object.azimuthDegrees, directions[direction]);
        print(out, right, 123, pale, 2, "%.1f^", object.elevationDegrees);
    } else {
        text(out, right, 81, "--", pale, 2);
        text(out, right, 123, "--", pale, 2);
    }

    constexpr int middleOrbit = 174;
    constexpr int rightOrbit = 330;
    const auto& elements = object.elements;
    text(out, left, 169, "ORBIT", green);
    text(out, left, 191, "INCLINATION", muted);
    text(out, middleOrbit, 191, "PERIOD", muted);
    text(out, rightOrbit, 191, "ECCENTRICITY", muted);
    const auto element = [&](int x, int y, const char* format, float value) {
        if (std::isfinite(value)) print(out, x, y, pale, 2, format, value);
        else text(out, x, y, "--", pale, 2);
    };
    element(left, 206, "%.1f^", elements.inclinationDegrees);
    element(middleOrbit, 206, "%.1f min", elements.periodMinutes);
    element(rightOrbit, 206, "%.5f", elements.eccentricity);
    text(out, left, 245, "RAAN", muted);
    text(out, middleOrbit, 245, "ARG OF PERIGEE", muted);
    element(left, 260, "%.1f^", elements.raanDegrees);
    element(middleOrbit, 260, "%.1f^", elements.argumentOfPerigeeDegrees);
}

void countdown(Surface& out, const Pass& pass, int64_t now) {
    const auto remaining = pass.riseUtc - now;
    if (remaining <= 0) {
        text(out, 16, 65, "IN PROGRESS", amber, 2);
    } else if (remaining >= 3600) {
        print(out, 16, 62, highlight, 3, "%02" PRId64 ":%02" PRId64 ":%02" PRId64,
              remaining / 3600, remaining / 60 % 60, remaining % 60);
    } else {
        print(out, 16, 62, highlight, 3, "%02" PRId64 ":%02" PRId64,
              remaining / 60, remaining % 60);
    }
}

void passPage(Surface& out, const Scene& scene, const Object& object, std::size_t row,
              int chart, int preview, int64_t now) {
    const auto first = firstPass(object, now), end = passEnd(object);
    if (scene.observer.empty() || first == end) {
        text(out, 16, 63, scene.observer.empty() ? "SET OBSERVER" :
             scene.passPredictionsAvailable ? "NO UPCOMING PASSES" : "PREDICTING PASSES", pale, 2);
        return;
    }
    const auto index = first + validRow(row, end - first);
    const auto& pass = object.passes[index];
    text(out, 16, 43, "STARTS IN", muted);
    countdown(out, pass, now);
    const auto utc = pass.riseUtc % 86400;
    print(out, 16, 100, green, 1, "%02" PRId64 ":%02" PRId64 " UTC / PEAK %d^ / %02d:%02d",
          utc / 3600, utc / 60 % 60, pass.peakDegrees, pass.durationSeconds / 60, pass.durationSeconds % 60);
    horizontal(out, 119);

    if (chart == 0) {
        constexpr std::size_t rows = 4;
        const auto start = std::min(index, end > rows ? std::max(first, end - rows) : first);
        text(out, 18, 132, "RISE UTC", muted);
        text(out, 236, 132, "PEAK", muted);
        text(out, 351, 132, "DURATION", muted);
        for (std::size_t i = start; i < std::min(start + rows, end); ++i) {
            const int y = 149 + (i - start) * 33;
            if (i == index) out.fillRect(12, y, 456, 28, rowFill);
            const auto& item = object.passes[i];
            const auto seconds = item.riseUtc % 86400;
            print(out, 18, y + 7, pale, 2, "%02" PRId64 ":%02" PRId64 ":%02" PRId64,
                  seconds / 3600, seconds / 60 % 60, seconds % 60);
            print(out, 236, y + 7, pale, 2, "%d^", item.peakDegrees);
            print(out, 351, y + 7, pale, 2, "%02d:%02d", item.durationSeconds / 60, item.durationSeconds % 60);
        }
        return;
    }

    const auto& trace = scene.passTrace;
    if (trace.riseUtc != pass.riseUtc || trace.durationSeconds != pass.durationSeconds) {
        text(out, 16, 148, "CALCULATING PATH", muted, 2);
        return;
    }
    std::array<Projected, passSamples> points{};
    if (chart == 1) {
        constexpr int x = 136, y = 209, radius = 65;
        circle(out, x, y, radius, coast);
        circle(out, x, y, radius / 2, gridLine);
        out.line(x - radius, y, x + radius, y, gridLine);
        out.line(x, y - radius, x, y + radius, gridLine);
        text(out, x - 2, y - radius - 11, "N", green);
        text(out, x + radius + 5, y - 3, "E", green);
        text(out, x - 2, y + radius + 5, "S", green);
        text(out, x - radius - 11, y - 3, "W", green);
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto& look = trace.points[i];
            const float r = radius * (1 - std::clamp(look.elevation, 0.f, 90.f) / 90);
            const float angle = look.azimuth * radians;
            points[i] = {x + r * std::sin(angle), y - r * std::cos(angle), 1};
        }
        text(out, 245, 147, "SKY COMPASS", muted, 2);
        print(out, 245, 184, pale, 2, "START %03.0f^", trace.points.front().azimuth);
        print(out, 245, 218, pale, 2, "END   %03.0f^", trace.points.back().azimuth);
    } else {
        constexpr int x = 44, y = 265, plotWidth = 404, plotHeight = 110;
        for (const int degrees : {10, 30, 60, 90}) {
            const int lineY = y - plotHeight * degrees / 90;
            print(out, 14, lineY - 3, muted, 1, "%d^", degrees);
            out.line(x, lineY, x + plotWidth, lineY, gridLine);
        }
        for (std::size_t i = 0; i < points.size(); ++i)
            points[i] = {x + float(plotWidth * i) / (points.size() - 1),
                         y - plotHeight * std::clamp(trace.points[i].elevation, 0.f, 90.f) / 90, 1};
        text(out, x, 278, "START", muted);
        text(out, x + plotWidth - 17, 278, "END", muted);
    }
    for (std::size_t i = 1; i < points.size(); ++i) segment(out, points[i - 1], points[i], highlight);
    const auto peak = std::max_element(trace.points.begin(), trace.points.end(),
                                       [](auto a, auto b) { return a.elevation < b.elevation; });
    const auto marker = preview < 0 ? std::size_t(peak - trace.points.begin()) : std::size_t(preview);
    const auto point = points[marker];
    circle(out, std::lround(point.x), std::lround(point.y), 4, amber, true);
    if (preview >= 0) {
        const int seconds = pass.durationSeconds * marker / (points.size() - 1);
        print(out, 245, chart == 1 ? 257 : 132, amber, 1, "PREVIEW +%02d:%02d  EL %.0f^",
              seconds / 60, seconds % 60, trace.points[marker].elevation);
    }
}

void skyReadout(Surface& out, const Scene& scene, bool detailsPage) {
    const auto& sky = scene.sky;
    const int x = detailsPage ? 16 : 308;
    text(out, x, 52, sky.name, pale, sky.name.size() <= 8 ? 3 : 2, 468);
    if (!sky.ready) {
        text(out, x, 103, scene.observer.empty() ? "SET OBSERVER" :
             scene.sourceLabel == "SKY ERR" ? "UNAVAILABLE" : "WAITING FOR UTC", muted);
        return;
    }
    text(out, x, 101, "AZIMUTH", muted);
    print(out, x, 120, pale, 2, "%.1f^", sky.azimuth);
    text(out, x, 162, "ELEVATION", muted);
    print(out, x, 181, pale, 2, "%.1f^", sky.elevation);
    text(out, x, 235, sky.elevation >= 0 ? "ABOVE HORIZON" : "BELOW HORIZON", green);
    if (!detailsPage) return;
    text(out, 242, 101, "RIGHT ASCENSION / DECLINATION", muted);
    print(out, 242, 120, pale, 2, "%.3f H / %.2f^", sky.rightAscensionHours, sky.declination);
    text(out, 242, 162, "DISTANCE FROM OBSERVER", muted);
    print(out, 242, 181, pale, 2, "%.3f %.*s", sky.distance, int(sky.distanceUnit.size()), sky.distanceUnit.data());
}

} // namespace

void Ui::resetPass() {
    selectedPass_ = 0;
    previewPoint_ = -1;
}

GlobeCentre globeDirection(Position position) {
    return {std::atan2(position.z, std::hypot(position.x, position.y)) / radians,
            std::atan2(position.y, position.x) / radians};
}

GlobeCentre Ui::globeCentre(const Scene& scene) const {
    if (rotating_) return rotationCentre_;
    if (scene.sky.name.empty()) {
        const auto selected = selectedObject(scene, selectedNorad_);
        if (selected.object) return globeDirection(selected.object->position);
    }
    if (!scene.observer.empty()) return {float(scene.observerLatitude), float(scene.observerLongitude)};
    return rotationCentre_;
}

bool Ui::animate(uint32_t nowMs, bool pulseMarker) {
    constexpr uint32_t frameMs = 100;
    constexpr float degreesPerMs = 360.f / (3 * 60 * 1000);
    const auto elapsed = nowMs - lastAnimation_;
    if (elapsed < frameMs) return false;
    lastAnimation_ = nowMs;
    if (rotating_) {
        const float timeStep = std::min(elapsed, 1000u);
        rotationCentre_.longitude = std::fmod(rotationCentre_.longitude + timeStep * degreesPerMs, 360.f);
        const float tiltStep = timeStep * 0.005f;
        rotationCentre_.latitude += std::clamp(20.f - rotationCentre_.latitude, -tiltStep, tiltStep);
    }
    return globePage() && (rotating_ || pulseMarker);
}

const Pass* Ui::chartPass(const Scene& scene, int64_t nowUtc) const {
    if (view_ != View::passes || catalogue_ != Catalogue::closed || !chart_ || !scene.sky.name.empty()) return nullptr;
    const auto selected = selectedObject(scene, selectedNorad_);
    if (!selected.object) return nullptr;
    const auto& object = *selected.object;
    const auto first = firstPass(object, nowUtc), end = passEnd(object);
    return first < end ? &object.passes[first + validRow(selectedPass_, end - first)] : nullptr;
}

const char* Ui::pageName() const {
    if (catalogue_ == Catalogue::categories) return "CATEGORIES";
    if (catalogue_ == Catalogue::targets) return "TARGETS";
    if (view_ == View::details) return "TELEMETRY";
    if (view_ == View::passes) return chart_ == 0 ? "PASS LIST" : chart_ == 1 ? "PASS COMPASS" : "PASS ELEVATION";
    return "GLOBE";
}

void Ui::input(Action action, const Scene& scene, int64_t nowUtc) {
    switch (action) {
    case Action::viewPush:
        if (globePage()) {
            setRotation(!rotating_, scene);
            break;
        }
        [[fallthrough]];
    case Action::home:
        if (globePage() && rotating_ && !scene.observer.empty())
            rotationCentre_ = {float(scene.observerLatitude), float(scene.observerLongitude)};
        catalogue_ = Catalogue::closed;
        view_ = View::earth;
        previewPoint_ = -1;
        break;
    case Action::viewPrevious:
    case Action::viewNext:
        catalogue_ = Catalogue::closed;
        view_ = static_cast<View>(wrapped(static_cast<std::size_t>(view_), 3, action == Action::viewNext));
        previewPoint_ = -1;
        break;
    case Action::back:
        if (catalogue_ == Catalogue::targets) catalogue_ = Catalogue::categories;
        else if (catalogue_ == Catalogue::categories) catalogue_ = Catalogue::closed;
        else if (view_ == View::passes && chartPass(scene, nowUtc))
            previewPoint_ = previewPoint_ < 0 ? 0 : -1;
        break;
    case Action::push:
        push(scene);
        break;
    case Action::previous:
    case Action::next:
        turn(action == Action::next, scene, nowUtc);
        break;
    case Action::rotateOn: setRotation(true, scene); break;
    case Action::rotateOff: setRotation(false, scene); break;
    case Action::showOrbit: showingGround_ = false; break;
    case Action::showGround: showingGround_ = true; break;
    }
}

void Ui::setRotation(bool enabled, const Scene& scene) {
    if (enabled && !rotating_) rotationCentre_ = globeCentre(scene);
    rotating_ = enabled;
}

void Ui::push(const Scene& scene) {
    const auto count = categoryCount(scene);
    category_ = validRow(category_, count);
    if (catalogue_ == Catalogue::categories) {
        if (count) catalogue_ = Catalogue::targets;
    } else if (catalogue_ == Catalogue::targets) {
        const auto& category = scene.categories[category_];
        const auto entries = entryCount(category);
        if (!entries) return;
        const auto row = validRow(satelliteRows_[category_], entries);
        selectedNorad_ = category.at(row).norad;
        catalogue_ = Catalogue::closed;
        resetPass();
    } else if (view_ == View::passes) {
        if (previewPoint_ >= 0) previewPoint_ = -1;
        else chart_ = (chart_ + 1) % 3;
    } else if (count) {
        catalogue_ = Catalogue::categories;
    }
}

void Ui::turn(bool forward, const Scene& scene, int64_t now) {
    const auto count = categoryCount(scene);
    category_ = validRow(category_, count);
    if (catalogue_ == Catalogue::categories) {
        category_ = stepRow(category_, count, forward);
    } else if (catalogue_ == Catalogue::targets) {
        auto& row = satelliteRows_[category_];
        row = stepRow(row, entryCount(scene.categories[category_]), forward);
    } else if (view_ == View::passes) {
        if (previewPoint_ >= 0) {
            previewPoint_ = static_cast<int>(stepRow(previewPoint_, passSamples, forward));
            return;
        }
        const auto selected = selectedObject(scene, selectedNorad_);
        if (scene.sky.name.empty() && selected.object) {
            const auto& object = *selected.object;
            const auto size = passEnd(object) - firstPass(object, now);
            if (size) selectedPass_ = wrapped(validRow(selectedPass_, size), size, forward);
        }
    }
}

void Ui::draw(Surface& out, const Scene& scene, int64_t nowUtc) const {
    out.fillRect(0, 0, width, height, background);
    horizontal(out, 30);
    horizontal(out, 300);
    text(out, 390, 15, scene.sourceLabel, muted, 1, 468);

    const auto categories = categoryCount(scene);
    const auto categoryIndex = validRow(category_, categories);
    if (catalogue_ == Catalogue::categories) {
        text(out, 12, 10, "ORBIT / CATALOGUE", green, 2);
        picker(out, categories, categoryIndex,
               [&scene](std::size_t i) { return scene.categories[i].name; }, "NO CATEGORIES");
        return;
    }
    if (catalogue_ == Catalogue::targets) {
        const auto& category = scene.categories[categoryIndex];
        text(out, 12, 10, "ORBIT / ", green, 2);
        text(out, 108, 10, category.name, green, 2, 378);
        picker(out, entryCount(category), satelliteRows_[categoryIndex],
               [&category](std::size_t i) { return category.at(i).name; }, "WAITING FOR CATALOG");
        return;
    }

    const auto selected = selectedObject(scene, selectedNorad_);
    const bool sky = !scene.sky.name.empty();
    if (view_ == View::earth) {
        constexpr uint32_t halfPulseMs = 800;
        const auto phase = lastAnimation_ % (2 * halfPulseMs);
        const auto ramp = std::min(phase, 2 * halfPulseMs - phase);
        const int pulseRadius = 6 + 6 * ramp / halfPulseMs;
        text(out, 12, 10, "ORBIT / EARTH", green, 2);
        if (!sky) text(out, 227, 15, showingGround_ ? "GROUND TRACK" : "ORBITAL PATH", muted);
        if (!rotating_) text(out, 335, 15, "FOLLOW", amber);
        const auto centre = globeCentre(scene);
        if (sky) {
            globe(out, scene, nullptr, centre, nowUtc, pulseRadius, false);
            skyReadout(out, scene, false);
        } else {
            earth(out, scene, selected, centre, nowUtc, pulseRadius, showingGround_);
        }
        text(out, 12, 309, "VIEW PAGE  /  SELECT CATALOGUE  /  HOLD SELECT FAVOURITE", green);
    } else if (view_ == View::details) {
        text(out, 12, 10, "ORBIT / TELEMETRY", green, 2);
        if (sky) {
            skyReadout(out, scene, true);
        } else if (selected.object) {
            text(out, 222, 15, selected.entry.name, muted, 1, 384);
            details(out, *selected.object, !scene.observer.empty());
        } else {
            text(out, 18, 72, "TELEMETRY UNAVAILABLE", pale, 2);
        }
        text(out, 12, 309, "VIEW PAGE  /  SELECT CATALOGUE", green);
    } else {
        text(out, 12, 10, "ORBIT / NEXT PASS", green, 2);
        if (sky) {
            text(out, 16, 63, "SELECT A SATELLITE FOR PASSES", pale, 2);
        } else if (selected.object) {
            text(out, 222, 15, selected.entry.name, muted, 1, 384);
            passPage(out, scene, *selected.object, selectedPass_, chart_, previewPoint_, nowUtc);
        } else {
            text(out, 18, 72, "TELEMETRY UNAVAILABLE", pale, 2);
        }
        text(out, 12, 309, previewPoint_ >= 0 ? "TURN SELECT TO SCRUB  /  PRESS SELECT TO EXIT" :
             "TURN SELECT FOR PASS  /  PRESS FOR CHART  /  HOLD TO SCRUB", green);
    }
}

} // namespace orbit
