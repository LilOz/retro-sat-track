#pragma once

#include "catalog.hpp"
#include "orbit_model.hpp"
#include <Preferences.h>

namespace orbit {

class Tracker {
public:
    void begin();
    bool tick();
    void navigate(Action action);
    void setObserver(const Observer& observer);
    void status() const;
    void draw(Surface& surface) const { ui_.draw(surface, scene_, utc_); }

private:
    void loadPage(size_t group, size_t row);
    void reload(size_t group);
    void select(size_t group, const Elements& elements);
    void selectSky(size_t id);
    void saveSelection();
    uint64_t targetKey() const;
    void toggleFavorite();
    void cycleFavorite(bool forward);
    bool findSatellite(size_t group, uint32_t id, Elements& elements);
    void updateTelemetry();
    void updateGroundTrack();
    void updatePassTrace();
    void setLabel(std::string_view label);

    Scene scene_;
    Ui ui_;
    OrbitModel model_;
    Observer observer_;
    Preferences settings_;
    std::array<uint64_t, 8> favorites_{};
    std::array<std::array<char, 48>, maxEntriesPerCategory> names_{};
    size_t pageGroup_{std::size(groups)};
    std::array<Elements, maxEntriesPerCategory> page_{};
    size_t selectedGroup_{};
    uint32_t selectedId_{25544};
    int64_t utc_{}, forecastUtc_{}, sunUtc_{}, groundUtc_{};
    uint32_t lastRequest_{};
    size_t requestedGroup_{std::size(groups)};
    bool selected_{}, connected_{}, validTime_{}, catalogReady_{}, dirty_{true};
};
} // namespace orbit
