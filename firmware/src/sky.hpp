#pragma once

#include "observer.hpp"
#include "ui/orbit_ui.hpp"

namespace orbit {

inline constexpr size_t skyCategoryCount = 2;
void populateSkyCatalog(Scene& scene);
size_t skyId(size_t category, size_t row);
std::string_view skyName(size_t id);
bool observeSky(size_t id, int64_t utc, const Observer& observer, SkyPosition& result);
Position sunDirection(int64_t utc);

} // namespace orbit
