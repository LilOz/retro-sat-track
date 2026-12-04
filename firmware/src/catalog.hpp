#pragma once

#include "elements.hpp"

namespace orbit {

struct Group {
    const char* key;
    const char* label;
};
// Group indices are part of the saved satellite selection. Append new groups.
inline constexpr Group groups[] = {
    {"stations", "STATIONS"}, {"weather", "WEATHER"}, {"science", "SCIENCE"},
    {"amateur", "AMATEUR RADIO"}, {"gps-ops", "GPS"}, {"visual", "BRIGHT SATELLITES"},
    {"last-30-days", "RECENT LAUNCHES"}, {"resource", "EARTH RESOURCES"}, {"sarsat", "SEARCH AND RESCUE"},
    {"tdrss", "TRACKING AND DATA RELAY"}, {"galileo", "GALILEO"}, {"glo-ops", "GLONASS"},
    {"beidou", "BEIDOU"}, {"sbas", "NAVIGATION AUGMENTATION"}, {"iridium-NEXT", "IRIDIUM NEXT"},
    {"globalstar", "GLOBALSTAR"}, {"cubesat", "CUBESATS"}, {"education", "EDUCATION"},
    {"geodetic", "GEODESY"}, {"engineering", "ENGINEERING"}
};

struct CatalogInfo {
    uint32_t count{};
    int64_t downloaded{};
};

bool startCatalog();
CatalogInfo catalogInfo(size_t group);
size_t readElements(size_t group, size_t first, Elements* destination, size_t count);
void requestCatalog(size_t group);
bool catalogChanged(size_t& group);
int catalogHttpError();
void resumeCatalog();

} // namespace orbit
