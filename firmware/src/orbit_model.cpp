#include "orbit_model.hpp"

#include <algorithm>
#include <cmath>

namespace orbit {
namespace {
constexpr double radians = 0.017453292519943295;
constexpr double wgs84Radius = 6378.137;
constexpr double flattening = 1.0 / 298.257223563;
constexpr double e2 = flattening * (2 - flattening);
constexpr double mask = 10.0;

using Vector = std::array<double, 3>;
double siderealAngle(double utc) { return gstime(2440587.5 + utc / 86400.0); }

Vector earthFixed(const Vector& teme, double angle) {
    const double c = std::cos(angle), s = std::sin(angle);
    return {c * teme[0] + s * teme[1], -s * teme[0] + c * teme[1], teme[2]};
}

Position globePoint(const Vector& r) {
    return {float(r[0] / wgs84Radius), float(r[1] / wgs84Radius), float(r[2] / wgs84Radius)};
}

double altitude(const Vector& r) {
    // Bowring's geodetic latitude; project onto the ellipsoid normal for height.
    const double p = std::hypot(r[0], r[1]);
    const double theta = std::atan2(r[2], p * (1 - flattening));
    const double s = std::sin(theta), c = std::cos(theta);
    const double lat = std::atan2(r[2] + wgs84Radius * e2 / (1 - flattening) * s*s*s,
                                  p - wgs84Radius * e2 * c*c*c);
    const double sl = std::sin(lat);
    return p * std::cos(lat) + r[2] * sl - wgs84Radius * std::sqrt(1 - e2 * sl * sl);
}
} // namespace

bool OrbitModel::select(const Elements& e) {
    searching_ = false;
    satellite_ = {};
    elements_ = e;
    // Vallado's epoch origin is 1949-12-31. GP mean motion is supplied in rev/day.
    const bool initialized = sgp4init(wgs72, 'i', e.id, e.epoch / 86400.0 + 7306.0,
        e.bstar, e.eccentricity, e.perigee * radians, e.inclination * radians,
        e.anomaly * radians, e.motion * 360 * radians / 1440, e.node * radians, satellite_);
    return initialized && satellite_.error == 0;
}

bool OrbitModel::propagate(double utc, Vector& r, Vector& v) {
    return sgp4(wgs72, satellite_, (utc - elements_.epoch) / 60.0, r.data(), v.data()) &&
           !satellite_.error && std::isfinite(r[0]) && std::isfinite(r[1]) && std::isfinite(r[2]);
}

void OrbitModel::setSite(const Observer& observer) {
    const double lat = observer.latitude * radians, lon = observer.longitude * radians;
    sinLat_ = std::sin(lat);
    cosLat_ = std::cos(lat);
    sinLon_ = std::sin(lon);
    cosLon_ = std::cos(lon);
    const double n = wgs84Radius / std::sqrt(1 - e2 * sinLat_ * sinLat_);
    const double h = observer.altitudeMeters / 1000;
    site_ = {(n + h) * cosLat_ * cosLon_, (n + h) * cosLat_ * sinLon_,
             (n * (1 - e2) + h) * sinLat_};
}

double OrbitModel::lookAngles(const Vector& fixed, double* azimuth) const {
    const double x = fixed[0] - site_[0], y = fixed[1] - site_[1], z = fixed[2] - site_[2];
    const double radial = cosLon_ * x + sinLon_ * y;
    const double east = -sinLon_ * x + cosLon_ * y, north = -sinLat_ * radial + cosLat_ * z;
    if (azimuth) *azimuth = std::fmod(std::atan2(east, north) / radians + 360, 360);
    return std::atan2(cosLat_ * radial + sinLat_ * z, std::hypot(east, north)) / radians;
}

bool OrbitModel::update(Object& object, int64_t utc, const Observer& observer) {
    Vector r, v;
    if (!propagate(utc, r, v)) return false;
    const auto fixed = earthFixed(r, siderealAngle(utc));
    object.norad = elements_.id;
    object.name = elements_.name;
    object.position = globePoint(fixed);
    object.altitudeKm = altitude(fixed);
    object.speedKmPerSecond = std::hypot(v[0], v[1], v[2]);
    object.elements = {float(elements_.inclination), float(1440 / elements_.motion),
        float(elements_.eccentricity), float(elements_.node), float(elements_.perigee)};
    if (observer.configured) {
        setSite(observer);
        double azimuth;
        object.elevationDegrees = lookAngles(fixed, &azimuth);
        object.azimuthDegrees = azimuth;
    }
    return true;
}

void OrbitModel::updateTrack(Object& object, int64_t utc) {
    const double period = 86400 / elements_.motion;
    object.orbitCount = 0;
    Vector r, v;
    for (size_t i = 0; i < object.orbit.size(); ++i) {
        const double sampleUtc = utc + period * (int(i) - int(pastTrackPoints)) / object.orbit.size();
        if (!propagate(sampleUtc, r, v)) return;
        object.orbit[i] = globePoint(earthFixed(r, siderealAngle(sampleUtc)));
    }
    object.orbitCount = object.orbit.size();
}

bool OrbitModel::tracePass(const Pass& pass, PassTrace& trace) {
    Vector r, v;
    for (size_t i = 0; i < trace.points.size(); ++i) {
        const double utc = pass.riseUtc + double(pass.durationSeconds) * i / (trace.points.size() - 1);
        if (!propagate(utc, r, v)) return false;
        double azimuth;
        const double elevation = lookAngles(earthFixed(r, siderealAngle(utc)), &azimuth);
        trace.points[i] = {float(azimuth), float(elevation)};
    }
    trace.riseUtc = pass.riseUtc;
    trace.durationSeconds = pass.durationSeconds;
    return true;
}

double OrbitModel::elevationAt(int64_t utc) {
    Vector r, v;
    if (!propagate(utc, r, v)) return NAN;
    return lookAngles(earthFixed(r, siderealAngle(utc)));
}

int64_t OrbitModel::crossing(int64_t lo, int64_t hi, bool rising) {
    while (hi - lo > 1) {
        const auto mid = lo + (hi - lo) / 2;
        if ((elevationAt(mid) >= mask) == rising) hi = mid;
        else lo = mid;
    }
    return hi;
}

void OrbitModel::startForecast(Object& object, int64_t utc, const Observer& observer) {
    object.passCount = 0;
    searching_ = observer.configured;
    if (!searching_) return;
    setSite(observer);
    forecastStart_ = utc;
    end_ = utc + 48 * 3600;
    // Include the real rise of a pass already above the mask.
    cursor_ = utc;
    if (elevationAt(utc) >= mask) cursor_ -= std::min<int64_t>(86400, std::ceil(86400 / elements_.motion));
    previousElevation_ = elevationAt(cursor_);
    rise_ = 0;
    peak_ = 0;
}

bool OrbitModel::advanceForecast(Object& object) {
    if (!searching_) return false;
    bool changed = false;
    constexpr int step = 30;
    for (int i = 0; i < 24; ++i) {
        const int64_t next = cursor_ + step;
        const double el = elevationAt(next);
        if (!std::isfinite(el)) {
            rise_ = 0;
        } else if (previousElevation_ < mask && el >= mask && cursor_ < end_) {
            rise_ = crossing(cursor_, next, true);
            peak_ = el;
        } else if (rise_ && el < mask) {
            const auto set = crossing(cursor_, next, false);
            if (set > forecastStart_ && rise_ < end_) {
                object.passes[object.passCount++] = {rise_, int(set - rise_), int(std::lround(peak_))};
                changed = true;
            }
            rise_ = 0;
        } else if (rise_) {
            peak_ = std::max(peak_, el);
        }
        cursor_ = next;
        previousElevation_ = el;
        if (object.passCount == object.passes.size() || (cursor_ >= end_ && !rise_) ||
            cursor_ >= end_ + 86400) {
            searching_ = false;
            return true;
        }
    }
    return changed;
}
} // namespace orbit
