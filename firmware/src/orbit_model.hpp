#pragma once

#include "elements.hpp"
#include "observer.hpp"
#include "ui/orbit_ui.hpp"
#include <sgp4unit.h>
#undef pi

namespace orbit {

class OrbitModel {
public:
    bool select(const Elements& elements);
    bool update(Object& object, int64_t utc, const Observer& observer);
    void sampleGroundTrack(GroundTrack& track, int64_t utc);
    bool tracePass(const Pass& pass, PassTrace& trace);
    // Each step advances a bounded chunk of the 48-hour geometric pass search.
    void startForecast(Object& object, int64_t utc, const Observer& observer);
    bool advanceForecast(Object& object);
    bool forecasting() const { return searching_; }
    const Elements& elements() const { return elements_; }

private:
    using Vector = std::array<double, 3>;
    bool propagate(double utc, Vector& position, Vector& velocity);
    double elevationAt(int64_t utc);
    int64_t crossing(int64_t lo, int64_t hi, bool rising);

    Elements elements_{};
    elsetrec satellite_{};
    Vector site_{};
    double sinLat_{}, cosLat_{}, sinLon_{}, cosLon_{};
    void setSite(const Observer& observer);
    double lookAngles(const Vector& fixed, double* azimuth = nullptr) const;

    int64_t cursor_{}, end_{}, forecastStart_{}, rise_{};
    double previousElevation_{}, peak_{};
    bool searching_{};
};
} // namespace orbit
