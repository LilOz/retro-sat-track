#include "catalog.hpp"

#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_http_client.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <ctime>
#include <memory>
#include <sys/stat.h>

extern const char rootCertificate[] asm("_binary_certs_celestrak_root_pem_start");

namespace orbit {
namespace {
constexpr int64_t refreshSeconds = 6 * 3600;
constexpr char temporary[] = "/downloading";
struct Header {
    uint32_t magic{0x4f475031}; // OGP1, versioned binary record layout
    uint32_t count{};
    int64_t downloaded{};
};
QueueHandle_t requests{}, changes{};
bool mounted{};
std::atomic<int> httpError{};
std::atomic<bool> resumeRequested{};

String path(size_t group) { return String("/") + groups[group].key + ".gp"; }

bool exists(const String& file) {
    struct stat entry{};
    return stat(("/littlefs" + file).c_str(), &entry) == 0;
}

CatalogInfo info(File& file) {
    Header h{};
    if (!file || file.read(reinterpret_cast<uint8_t*>(&h), sizeof h) != sizeof h ||
        h.magic != Header{}.magic || h.count == 0 ||
        file.size() != sizeof h + uint64_t(h.count) * sizeof(Elements)) return {};
    return {h.count, h.downloaded};
}

class Download {
public:
    explicit Download(File& file) : file_(file) {}

    bool accept(const char* buffer, int length) {
        for (int i = 0; i < length; ++i) {
            const char byte = buffer[i];
            if (byte == '\n') {
                if (!finishLine()) return false;
            } else {
                if (used_ + 1 == line_.size() || !byte) return false;
                line_[used_++] = byte;
            }
        }
        return true;
    }

    bool finish(Header& header) {
        if (!finishLine() || !count_) return false;
        header.count = count_;
        return file_.seek(0) && file_.write(reinterpret_cast<const uint8_t*>(&header), sizeof header) == sizeof header;
    }

private:
    bool finishLine() {
        if (!used_) return true;
        line_[used_] = 0;
        used_ = 0;
        if (!haveHeader_) return haveHeader_ = csv_.header(line_.data());
        Elements row;
        if (!csv_.record(line_.data(), row) ||
            file_.write(reinterpret_cast<const uint8_t*>(&row), sizeof row) != sizeof row) return false;
        ++count_;
        return true;
    }
    File& file_;
    GpCsv csv_;
    std::array<char, 768> line_{};
    size_t used_{};
    uint32_t count_{};
    bool haveHeader_{};
};

bool fetch(size_t group, int64_t now, int& status) {
    char url[128];
    snprintf(url, sizeof url, "https://celestrak.org/NORAD/elements/gp.php?GROUP=%s&FORMAT=csv", groups[group].key);
    esp_http_client_config_t config{};
    config.url = url;
    config.cert_pem = rootCertificate;
    config.timeout_ms = 10000;
    config.disable_auto_redirect = true;
    auto client = std::unique_ptr<esp_http_client, decltype(&esp_http_client_cleanup)>(
        esp_http_client_init(&config), esp_http_client_cleanup);
    if (!client || esp_http_client_open(client.get(), 0) != ESP_OK) {
        Serial.println("CelesTrak connection failed (DNS, TLS or network)");
        return false;
    }
    const auto length = esp_http_client_fetch_headers(client.get());
    status = esp_http_client_get_status_code(client.get());
    Serial.printf("CelesTrak %s HTTP %d\n", groups[group].key, status);
    if (status != 200 || length < 0) return false;

    auto file = LittleFS.open(temporary, "w");
    Header header;
    header.downloaded = now;
    if (!file || file.write(reinterpret_cast<const uint8_t*>(&header), sizeof header) != sizeof header) return false;
    Download download(file);
    std::array<char, 1024> buffer;
    int received;
    while ((received = esp_http_client_read(client.get(), buffer.data(), buffer.size())) > 0) {
        if (!download.accept(buffer.data(), received)) return false;
    }
    if (received < 0 || !esp_http_client_is_complete_data_received(client.get()) || !download.finish(header)) return false;
    file.close();
    if (!LittleFS.rename(temporary, path(group))) return false;
    Serial.printf("Cached %lu satellites in %s\n", static_cast<unsigned long>(header.count), groups[group].key);
    return true;
}

void worker(void*) {
    Preferences limits;
    if (!limits.begin("orbit-download", false)) {
        Serial.println("Cannot store CelesTrak refresh times");
        vTaskDelete(nullptr);
        return;
    }
    size_t group;
    httpError = limits.getInt("http-error", 0);
    if (httpError) Serial.printf("Downloads paused after CelesTrak HTTP %d\n", httpError.load());
    for (;;) {
        if (xQueueReceive(requests, &group, portMAX_DELAY) != pdTRUE) continue;
        if (resumeRequested.exchange(false) && limits.putInt("http-error", 0)) httpError = 0;
        if (httpError) continue;
        const int64_t now = time(nullptr);
        if (WiFi.status() != WL_CONNECTED || now < 1704067200) continue;
        if (now < catalogInfo(group).downloaded + refreshSeconds ||
            now < limits.getLong64(groups[group].key, 0)) continue;
        // Persist the cooldown before opening HTTPS, even across resets or failed reads.
        if (!limits.putLong64(groups[group].key, now + 2 * 3600)) continue;
        int status = 0;
        if (fetch(group, now, status)) xQueueSend(changes, &group, portMAX_DELAY);
        else {
            if (exists(temporary)) LittleFS.remove(temporary);
            if (status > 0 && status != 200) {
                httpError = status;
                limits.putInt("http-error", status);
                Serial.println("Downloads paused. Investigate the HTTP error, then enter resume.");
            } else Serial.println("Keeping previous catalogue; next attempt in two hours");
        }
    }
}
} // namespace

bool startCatalog() {
    mounted = LittleFS.begin(true);
    if (!mounted) return false;
    requests = xQueueCreate(1, sizeof(size_t));
    changes = xQueueCreate(std::size(groups), sizeof(size_t));
    return requests && changes && xTaskCreate(worker, "celestrak", 8192, nullptr, 1, nullptr) == pdPASS;
}

CatalogInfo catalogInfo(size_t group) {
    if (!mounted || !exists(path(group))) return {};
    auto file = LittleFS.open(path(group), "r");
    return info(file);
}

size_t readElements(size_t group, size_t first, Elements* destination, size_t count) {
    if (!mounted || !exists(path(group))) return 0;
    auto file = LittleFS.open(path(group), "r");
    const size_t total = info(file).count;
    if (first >= total || !file.seek(sizeof(Header) + first * sizeof(Elements))) return 0;
    const size_t bytes = std::min(count, total - first) * sizeof(Elements);
    return file.read(reinterpret_cast<uint8_t*>(destination), bytes) / sizeof(Elements);
}

void requestCatalog(size_t group) { if (requests) xQueueOverwrite(requests, &group); }
bool catalogChanged(size_t& group) { return changes && xQueueReceive(changes, &group, 0) == pdTRUE; }
int catalogHttpError() { return httpError.load(); }
void resumeCatalog() { resumeRequested = true; }
} // namespace orbit
