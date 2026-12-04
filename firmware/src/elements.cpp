#include "elements.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace orbit {
namespace {
using Fields = std::array<char*, 32>;

// Unquote CSV fields in place, including escaped quotes in satellite names.
size_t split(char* line, Fields& fields) {
    size_t count = 0;
    char* out = line;
    while (count < fields.size()) {
        fields[count++] = out;
        if (*line == '"') {
            ++line;
            for (;;) {
                if (!*line) return 0;
                if (*line == '"') {
                    ++line;
                    if (*line != '"') break;
                }
                *out++ = *line++;
            }
        } else {
            while (*line && *line != ',' && *line != '\r') *out++ = *line++;
        }
        const char separator = *line;
        if (separator == ',') ++line;
        *out++ = '\0';
        if (separator != ',') return separator == '\0' || separator == '\r' ? count : 0;
    }
    return 0;
}

bool number(const char* field, double& value) {
    char* end = nullptr;
    value = std::strtod(field, &end);
    return end != field && !*end && std::isfinite(value);
}

bool epochUtc(const char* text, double& epoch) {
    int year, month, day, hour, minute, consumed = 0;
    double second;
    if (std::sscanf(text, "%4d-%2d-%2dT%2d:%2d:%lf%n",
                    &year, &month, &day, &hour, &minute, &second, &consumed) != 6 ||
        (text[consumed] && std::strcmp(text + consumed, "Z") != 0) ||
        year < 1957 || year > 2099 || month < 1 || month > 12 ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
        !std::isfinite(second) || second < 0 || second >= 60) return false;

    constexpr int monthDays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    const auto leap = [year](int m) { return m == 2 && year % 4 == 0; };
    if (day < 1 || day > monthDays[month - 1] + leap(month)) return false;
    int days = 365 * (year - 1970) + (year - 1) / 4 - 1969 / 4 + day - 1;
    for (int m = 1; m < month; ++m) days += monthDays[m - 1] + leap(m);
    epoch = days * 86400.0 + hour * 3600 + minute * 60 + second;
    return true;
}
} // namespace

bool GpCsv::header(char* line) {
    constexpr const char* required[] = {"OBJECT_NAME", "NORAD_CAT_ID", "EPOCH", "MEAN_MOTION",
        "ECCENTRICITY", "INCLINATION", "RA_OF_ASC_NODE", "ARG_OF_PERICENTER", "MEAN_ANOMALY", "BSTAR"};
    Fields fields{};
    columnCount_ = split(line, fields);
    for (size_t i = 0; i < columns_.size(); ++i) {
        const auto end = fields.begin() + columnCount_;
        const auto match = std::find_if(fields.begin(), end, [&](const char* field) {
            return std::strcmp(field, required[i]) == 0;
        });
        if (match == end) {
            columnCount_ = 0;
            return false;
        }
        columns_[i] = match - fields.begin();
    }
    return true;
}

bool GpCsv::record(char* line, Elements& result) const {
    Fields fields{};
    if (!columnCount_ || split(line, fields) != columnCount_) return false;
    const auto field = [&](size_t i) { return fields[columns_[i]]; };
    const char* id = field(1);
    if (!*id || std::strlen(id) > 9 || id[std::strspn(id, "0123456789")]) return false;

    Elements e{};
    e.id = std::strtoul(id, nullptr, 10);
    if (!e.id || !*field(0) || !epochUtc(field(2), e.epoch)) return false;
    std::snprintf(e.name, sizeof e.name, "%s", field(0));
    double* values[] = {&e.motion, &e.eccentricity, &e.inclination, &e.node, &e.perigee,
                        &e.anomaly, &e.bstar};
    for (size_t i = 0; i < 7; ++i) if (!number(field(i + 3), *values[i])) return false;
    if (e.motion <= 0 || e.motion > 20 || e.eccentricity < 0 || e.eccentricity >= 1 ||
        e.inclination < 0 || e.inclination > 180) return false;
    result = e;
    return true;
}
} // namespace orbit
