#include "tracker.hpp"
#include "sky.hpp"

#include <Arduino.h>
#include <WiFi.h>
#include <algorithm>
#include <cinttypes>
#include <cmath>
#include <cstring>
#include <ctime>

namespace orbit {
namespace {
constexpr int64_t earliestUtc = 1704067200; // 2024-01-01
constexpr uint32_t skyGroup = UINT32_MAX;
static_assert(std::size(groups) + skyCategoryCount <= maxCategories);
}

void Tracker::begin() {
    settings_.begin("orbit-tracker", false);
    if (settings_.isKey("favourites") && settings_.getBytesLength("favourites") == sizeof favorites_)
        settings_.getBytes("favourites", favorites_.data(), sizeof favorites_);
    const uint64_t saved = settings_.getULong64("target", 25544);
    if ((saved >> 32) < std::size(groups) ||
        ((saved >> 32) == skyGroup && !skyName(static_cast<uint32_t>(saved)).empty())) {
        selectedGroup_ = saved >> 32;
        selectedId_ = static_cast<uint32_t>(saved);
    }
    if (settings_.isKey("observer") && settings_.getBytesLength("observer") == sizeof observer_)
        settings_.getBytes("observer", &observer_, sizeof observer_);
    scene_.observer = observer_.configured ? "LOCAL" : "";
    scene_.observerLatitude = observer_.latitude;
    scene_.observerLongitude = observer_.longitude;
    scene_.categoryCount = skyCategoryCount + std::size(groups);
    populateSkyCatalog(scene_);
    catalogReady_ = startCatalog();
    Serial.println(catalogReady_ ? "Catalogue storage and downloader ready" : "Catalogue storage or downloader unavailable");
    for (size_t i = 0; i < std::size(groups); ++i) {
        scene_.categories[skyCategoryCount + i].name = groups[i].label;
        reload(i);
    }
    if (selectedGroup_ == skyGroup) selectSky(selectedId_);
}

void Tracker::loadPage(size_t group, size_t row) {
    auto& category = scene_.categories[skyCategoryCount + group];
    const size_t total = category.totalEntries;
    if (!total) return;
    if (pageGroup_ != group) {
        if (pageGroup_ < std::size(groups)) scene_.categories[skyCategoryCount + pageGroup_].entryCount = 0;
        pageGroup_ = group;
    }
    row = std::min(row, total - 1);
    const size_t firstVisible = row > 3 ? row - 3 : 0;
    const size_t lastVisible = std::min(total, row + 7);
    if (category.entryCount && firstVisible >= category.firstEntry &&
        lastVisible <= category.firstEntry + category.entryCount) return;
    const size_t start = row > page_.size() / 2 ? row - page_.size() / 2 : 0;
    category.firstEntry = std::min(start, total > page_.size() ? total - page_.size() : 0);
    category.entryCount = readElements(group, category.firstEntry, page_.data(), page_.size());
    for (size_t i = 0; i < category.entryCount; ++i) {
        auto& name = names_[i];
        std::memcpy(name.data(), page_[i].name, name.size());
        category.entries[i] = {page_[i].id, name.data()};
    }
}

void Tracker::select(size_t group, const Elements& elements) {
    scene_.sky = {};
    selected_ = model_.select(elements);
    selectedGroup_ = group;
    selectedId_ = elements.id;
    ui_.selectSatellite(selectedId_);
    scene_.objectCount = 0;
    scene_.objects[0] = {};
    scene_.passTrace = {};
    forecastUtc_ = 0;
    groundUtc_ = 0;
    saveSelection();
    Serial.printf("Selected %s, NORAD %" PRIu32 "%s\n", elements.name, elements.id,
                  selected_ ? "" : " (SGP4 initialization failed)");
    if (validTime_ && selected_) updateTelemetry();
    dirty_ = true;
}

uint64_t Tracker::targetKey() const {
    return uint64_t(selectedGroup_) << 32 | selectedId_;
}

void Tracker::saveSelection() {
    const auto target = targetKey();
    if (settings_.getULong64("target", 0) != target) settings_.putULong64("target", target);
    scene_.favorite = std::find(favorites_.begin(), favorites_.end(), target) != favorites_.end();
}

void Tracker::selectSky(size_t id) {
    selectedGroup_ = skyGroup;
    selectedId_ = id;
    selected_ = true;
    scene_.objectCount = 0;
    scene_.sky = {};
    scene_.passTrace = {};
    ui_.resetPass();
    scene_.sky.name = skyName(id);
    saveSelection();
    if (validTime_) updateTelemetry();
    dirty_ = true;
}

bool Tracker::findSatellite(size_t group, uint32_t id, Elements& elements) {
    const size_t total = scene_.categories[skyCategoryCount + group].totalEntries;
    for (size_t offset = 0; offset < total; offset += page_.size()) {
        const auto count = readElements(group, offset, page_.data(), page_.size());
        if (!count) break;
        const auto end = page_.begin() + count;
        const auto match = std::find_if(page_.begin(), end, [id](const Elements& e) { return e.id == id; });
        if (match != end) {
            elements = *match;
            return true;
        }
    }
    return false;
}

void Tracker::toggleFavorite() {
    if (!selected_) return;
    const auto target = targetKey();
    auto slot = std::find(favorites_.begin(), favorites_.end(), target);
    const bool removing = slot != favorites_.end();
    if (!removing) slot = std::find(favorites_.begin(), favorites_.end(), uint64_t{0});
    if (slot == favorites_.end()) {
        Serial.println("Favourites full (8 targets)");
        return;
    }
    const auto previous = *slot;
    *slot = removing ? 0 : target;
    if (settings_.putBytes("favourites", favorites_.data(), sizeof favorites_) != sizeof favorites_) {
        *slot = previous;
        Serial.println("Could not save favourites");
        return;
    }
    scene_.favorite = !removing;
    Serial.println(removing ? "Favourite removed" : "Favourite saved");
}

void Tracker::cycleFavorite(bool forward) {
    const auto current = std::find(favorites_.begin(), favorites_.end(), targetKey());
    const auto count = favorites_.size();
    auto index = current == favorites_.end() ? (forward ? count - 1 : 0) : size_t(current - favorites_.begin());
    for (size_t i = 0; i < count; ++i) {
        index = (index + (forward ? 1 : count - 1)) % count;
        const auto target = favorites_[index];
        if (!target || target == targetKey()) continue;
        const auto group = target >> 32;
        const auto id = static_cast<uint32_t>(target);
        if (group == skyGroup && !skyName(id).empty()) {
            selectSky(id);
            return;
        }
        Elements elements{};
        if (group < std::size(groups) && findSatellite(group, id, elements)) {
            select(group, elements);
            return;
        }
    }
}

void Tracker::reload(size_t group) {
    auto& category = scene_.categories[skyCategoryCount + group];
    category.totalEntries = catalogInfo(group).count;
    category.entryCount = 0;
    size_t browsingGroup, row = 0;
    if (ui_.browsing(browsingGroup, row) && browsingGroup == skyCategoryCount + group)
        loadPage(group, row);
    if (group == selectedGroup_ && category.totalEntries) {
        Elements elements{};
        if (findSatellite(group, selectedId_, elements) || readElements(group, 0, &elements, 1))
            select(group, elements);
    }
    dirty_ = true;
}

void Tracker::navigate(Action action) {
    if (ui_.globePage()) {
        if (action == Action::back) toggleFavorite();
        if (action == Action::next || action == Action::previous) cycleFavorite(action == Action::next);
    }
    size_t category, row;
    const bool choosing = ui_.browsing(category, row) && action == Action::push;
    ui_.input(action, scene_, utc_);
    if (choosing && scene_.categories[category].totalEntries) {
        row = std::min(row, scene_.categories[category].totalEntries - 1);
        if (category < skyCategoryCount) selectSky(skyId(category, row));
        else {
            const auto group = category - skyCategoryCount;
            Elements e{};
            if (readElements(group, row, &e, 1)) select(group, e);
        }
    }
    if (ui_.browsing(category, row) && category >= skyCategoryCount)
        loadPage(category - skyCategoryCount, row);
    dirty_ = true;
}

void Tracker::setObserver(const Observer& observer) {
    observer_ = observer;
    settings_.putBytes("observer", &observer_, sizeof observer_);
    scene_.observer = observer.configured ? "LOCAL" : "";
    scene_.observerLatitude = observer.latitude;
    scene_.observerLongitude = observer.longitude;
    scene_.passTrace = {};
    forecastUtc_ = 0;
    if (validTime_ && selected_) updateTelemetry();
    dirty_ = true;
}

void Tracker::updateTelemetry() {
    if (selectedGroup_ == skyGroup) {
        const bool ready = observeSky(selectedId_, utc_, observer_, scene_.sky);
        setLabel(ready ? "SKY" : observer_.configured ? "SKY ERR" : "SET SITE");
        return;
    }
    auto& object = scene_.objects[0];
    if (!model_.update(object, utc_, observer_)) {
        scene_.objectCount = 0;
        setLabel("SGP4 ERR");
        return;
    }
    scene_.objectCount = 1;
    if (utc_ < forecastUtc_ || utc_ - forecastUtc_ >= 1800) {
        model_.startForecast(object, utc_, observer_);
        forecastUtc_ = utc_;
    }
    scene_.passPredictionsAvailable = !model_.forecasting() || object.passCount;
    const bool old = std::abs(utc_ - model_.elements().epoch) > 7 * 86400;
    setLabel(old ? "OLD GP" : connected_ ? "LIVE" : "CACHED");
}

void Tracker::updatePassTrace() {
    const auto* pass = ui_.chartPass(scene_, utc_);
    if (!pass || !observer_.configured) return;
    if (scene_.passTrace.riseUtc == pass->riseUtc &&
        scene_.passTrace.durationSeconds == pass->durationSeconds) return;
    if (model_.tracePass(*pass, scene_.passTrace)) dirty_ = true;
}

void Tracker::updateGroundTrack() {
    if (!ui_.showingGround() || !ui_.globePage() || !scene_.objectCount) return;
    constexpr int64_t refreshSeconds = 10;
    if (utc_ >= groundUtc_ && utc_ - groundUtc_ < refreshSeconds) return;
    auto& track = scene_.objects[0].groundTrack;
    model_.sampleGroundTrack(track, utc_);
    groundUtc_ = utc_;
    dirty_ = true;
}

void Tracker::setLabel(std::string_view label) {
    if (scene_.sourceLabel == label) return;
    scene_.sourceLabel = label;
    Serial.printf("Tracker %.*s\n", int(label.size()), label.data());
    dirty_ = true;
}

bool Tracker::tick() {
    const auto now = time(nullptr);
    const bool connected = WiFi.status() == WL_CONNECTED;
    const bool clockReady = now >= earliestUtc;
    const bool changed = connected != connected_ || clockReady != validTime_;
    if (connected != connected_) Serial.println(connected ? "Wi-Fi connected" : "Wi-Fi disconnected");
    if (clockReady && !validTime_) Serial.println("UTC clock ready");
    connected_ = connected;
    validTime_ = clockReady;
    scene_.clockReady = clockReady;

    size_t group, row;
    while (catalogChanged(group)) reload(group);
    size_t category;
    group = selectedGroup_;
    if (ui_.browsing(category, row)) group = category < skyCategoryCount ? skyGroup : category - skyCategoryCount;
    const uint32_t ms = millis();
    if (ui_.animate(ms, scene_.objectCount > 0)) dirty_ = true;
    if (group < std::size(groups) && catalogReady_ && connected_ && validTime_ &&
        (changed || group != requestedGroup_ || ms - lastRequest_ >= 60000)) {
        requestCatalog(group);
        requestedGroup_ = group;
        lastRequest_ = ms;
    }

    if (!catalogReady_ && selectedGroup_ != skyGroup) setLabel("STORAGE");
    else if (!selected_ || !validTime_)
        setLabel(!connected_ ? "NO WIFI" : !validTime_ ? "CLOCK" : catalogHttpError() ? "HTTP ERR" :
                 model_.elements().id ? "SGP4 ERR" : "NO DATA");

    if (validTime_ && (utc_ != now || changed)) {
        utc_ = now;
        if (utc_ < sunUtc_ || utc_ - sunUtc_ >= 60) {
            scene_.sun = sunDirection(utc_);
            sunUtc_ = utc_;
        }
        dirty_ = true;
        if (selected_) {
            updateTelemetry();
            dirty_ = true;
        }
    }
    if (scene_.objectCount && model_.advanceForecast(scene_.objects[0])) {
        scene_.passPredictionsAvailable = !model_.forecasting() || scene_.objects[0].passCount;
        dirty_ = true;
    }
    updatePassTrace();
    updateGroundTrack();
    const bool draw = dirty_;
    dirty_ = false;
    return draw;
}

void Tracker::status() const {
    if (const int code = catalogHttpError()) Serial.printf("Downloads paused after CelesTrak HTTP %d\n", code);
    Serial.printf("Tracker %.*s | Wi-Fi %s | UTC %" PRId64 " | heap %u | observer %s\n",
        int(scene_.sourceLabel.size()), scene_.sourceLabel.data(), connected_ ? "connected" : "offline",
        utc_, ESP.getFreeHeap(), observer_.configured ? "set" : "unset");
    const auto* pass = ui_.chartPass(scene_, utc_);
    const bool traceReady = pass && scene_.passTrace.riseUtc == pass->riseUtc &&
                            scene_.passTrace.durationSeconds == pass->durationSeconds;
    const auto centre = ui_.globeCentre(scene_);
    Serial.printf("UI %s | globe lat %.2f lon %.2f | ROTATE %s | PATH %s | chart %s\n",
                  ui_.pageName(), centre.latitude, centre.longitude,
                  ui_.rotating() ? "on" : "off", ui_.showingGround() ? "GROUND" : "ORBIT", traceReady ? "ready" : "-");
    if (!scene_.sky.name.empty()) {
        const auto& sky = scene_.sky;
        Serial.printf("Sky %.*s", int(sky.name.size()), sky.name.data());
        if (sky.ready) Serial.printf(" | az %.2f deg | el %.2f deg | %.3f %.*s",
            sky.azimuth, sky.elevation, sky.distance, int(sky.distanceUnit.size()), sky.distanceUnit.data());
        Serial.println();
    } else if (scene_.objectCount) {
        const auto& obj = scene_.objects[0];
        Serial.printf("NORAD %" PRIu32 " %.*s | %.1f km | %.3f km/s | %u passes\n",
            obj.norad, int(obj.name.size()), obj.name.data(), obj.altitudeKm, obj.speedKmPerSecond,
            unsigned(obj.passCount));
        const auto direction = globeDirection(obj.position);
        Serial.printf("Satellite direction lat %.2f lon %.2f\n", direction.latitude, direction.longitude);
        if (ui_.showingGround() && obj.groundTrack.valid) {
            const auto from = globeDirection(obj.groundTrack.points.front());
            const auto to = globeDirection(obj.groundTrack.points.back());
            Serial.printf("Ground track | start %.2f %.2f | end %.2f %.2f\n",
                          from.latitude, from.longitude, to.latitude, to.longitude);
        }
        if (obj.apsidesValid) Serial.printf("APOGEE %.1f km | PERIGEE %.1f km\n", obj.apogeeKm, obj.perigeeKm);
    }
}
} // namespace orbit
