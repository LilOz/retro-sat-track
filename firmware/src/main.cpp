#include "encoder.hpp"
#include "msp3525.hpp"
#include "tft_surface.hpp"
#include "tracker.hpp"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <cmath>
#include <cstring>
#include <string_view>

namespace {
TFT_eSPI display;
orbit::TftSurface surface(display);
orbit::Tracker tracker;
bool displayReady{};
bool wifiConfigured{};
uint32_t lastWifiAttempt{};

void retryWifi() {
    constexpr uint32_t retryIntervalMs = 30000;
    if (!wifiConfigured || millis() - lastWifiAttempt < retryIntervalMs) return;
    lastWifiAttempt = millis();
    // Leave an existing association (including DHCP) alone. The framework can stop
    // reconnecting after an association failure during startup.
    wifi_ap_record_t accessPoint{};
    if (esp_wifi_sta_get_ap_info(&accessPoint) == ESP_OK) return;
    if (esp_wifi_connect() == ESP_OK) Serial.println("Retrying saved Wi-Fi network");
}

void help() {
    Serial.println("wifi <SSID>|<password>  - save a 2.4 GHz network and connect");
    Serial.println("observer <lat> <lon> <meters>  |  observer off");
    Serial.println("VIEW: view next / view prev / view press / home. SELECT: next / prev / push / back.");
    Serial.println("status  inputs  rotate on  rotate off  path orbit  path ground  help  resume  encoder 2  encoder 4");
}

void command(char* buffer) {
    const std::string_view line = buffer;
    constexpr struct { std::string_view word; orbit::Action action; } buttons[] = {
        {"next", orbit::Action::next}, {"prev", orbit::Action::previous}, {"push", orbit::Action::push},
        {"back", orbit::Action::back}, {"rotate on", orbit::Action::rotateOn}, {"rotate off", orbit::Action::rotateOff},
        {"path orbit", orbit::Action::showOrbit}, {"path ground", orbit::Action::showGround},
        {"view next", orbit::Action::viewNext}, {"view prev", orbit::Action::viewPrevious},
        {"view press", orbit::Action::viewPush}, {"home", orbit::Action::home}};
    for (const auto& button : buttons) {
        if (line == button.word) {
            tracker.navigate(button.action);
            return;
        }
    }
    if (line == "status") {
        tracker.status();
    } else if (line == "inputs") {
        orbit::printControlInputs();
    } else if (line == "resume") {
        orbit::resumeCatalog();
        Serial.println("Downloads enabled at the next scheduled check");
    } else if (line == "encoder 2" || line == "encoder 4") {
        orbit::setEncoderTransitions(line.back() - '0');
        Serial.println("Encoder spacing set");
    } else if (line == "observer off") {
        tracker.setObserver({});
        Serial.println("Observer cleared");
    } else if (line.substr(0, 9) == "observer ") {
        orbit::Observer site;
        char extra;
        if (sscanf(buffer + 9, "%lf %lf %lf %c", &site.latitude, &site.longitude, &site.altitudeMeters, &extra) != 3 ||
            !std::isfinite(site.latitude) || !std::isfinite(site.longitude) || !std::isfinite(site.altitudeMeters) ||
            std::abs(site.latitude) > 90 || std::abs(site.longitude) > 180 ||
            site.altitudeMeters < -500 || site.altitudeMeters > 10000) {
            Serial.println("Use observer <latitude -90..90> <longitude -180..180> <altitude meters -500..10000>");
            return;
        }
        site.configured = true;
        tracker.setObserver(site);
        Serial.println("Observer saved");
    } else if (line.substr(0, 5) == "wifi ") {
        char* ssid = buffer + 5;
        char* divider = std::strchr(ssid, '|');
        if (!divider || divider == ssid || divider - ssid > 32 || std::strlen(divider + 1) > 64) {
            Serial.println("Use wifi <SSID>|<password>");
            return;
        }
        *divider = 0;
        WiFi.disconnect();
        WiFi.begin(ssid, divider + 1);
        wifiConfigured = true;
        lastWifiAttempt = millis();
        Serial.println("Joining Wi-Fi");
    } else {
        help();
    }
}

void pollSerial() {
    static std::array<char, 128> buffer{};
    static size_t size{};
    static bool overflow{};
    while (Serial.available()) {
        const char ch = static_cast<char>(Serial.read());
        if (ch == '\n' || ch == '\r') {
            if (overflow) Serial.println("Command too long");
            else if (size) {
                buffer[size] = 0;
                command(buffer.data());
            }
            buffer.fill(0);
            overflow = false;
            size = 0;
        } else if (ch == '\b' || ch == 127) {
            if (size) --size;
        } else if (size + 1 < buffer.size()) {
            buffer[size++] = ch;
        } else {
            overflow = true;
        }
    }
}
} // namespace

void setup() {
    Serial.begin(115200);
    Serial.println("ORBIT ESP32-S3 tracker starting");
    initMsp3525(display);
    displayReady = display.width() == orbit::width && display.height() == orbit::height && surface.begin();
    Serial.printf("MSP3525 %dx%d %s\n", display.width(), display.height(), displayReady ? "ready" : "failed");
    Serial.println(orbit::startEncoder() ? "VIEW, SELECT and ORBIT / GROUND inputs ready" : "Controls unavailable");
    tracker.begin();
    WiFi.persistent(true);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    wifi_config_t saved{};
    wifiConfigured = esp_wifi_get_config(WIFI_IF_STA, &saved) == ESP_OK && saved.sta.ssid[0];
    if (wifiConfigured) WiFi.begin();
    else Serial.println("Wi-Fi setup needed; enter wifi <SSID>|<password>");
    configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
    help();
}

void loop() {
    pollSerial();
    retryWifi();
    orbit::Action action;
    while (orbit::readEncoder(action)) tracker.navigate(action);
    if (tracker.tick() && displayReady) {
        tracker.draw(surface);
        surface.present();
    }
    delay(5);
}
