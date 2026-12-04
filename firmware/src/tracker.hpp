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
    void updateTelemetry();
    void setLabel(std::string_view label);

    Scene scene_;
    Ui ui_;
    OrbitModel model_;
    Observer observer_;
    Preferences settings_;
    std::array<std::array<char, 48>, maxEntriesPerCategory> names_{};
    size_t pageGroup_{std::size(groups)};
    std::array<Elements, maxEntriesPerCategory> page_{};
    size_t selectedGroup_{};
    uint32_t selectedId_{25544};
    int64_t utc_{}, orbitUtc_{}, forecastUtc_{};
    uint32_t lastRequest_{};
    size_t requestedGroup_{std::size(groups)};
    bool selected_{}, connected_{}, validTime_{}, catalogReady_{}, dirty_{true};
};
} // namespace orbit
