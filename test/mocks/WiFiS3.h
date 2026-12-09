#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

constexpr int WL_CONNECTED = 3;
struct IPAddress {
    uint32_t value;
    IPAddress(int a, int b, int c, int d)
        : value((uint32_t(a) << 24) | (b << 16) | (c << 8) | d) {}
    bool operator!=(const IPAddress &other) const { return value != other.value; }
};
struct FakeWiFi {
    int statusValue = WL_CONNECTED;
    IPAddress address{192, 168, 0, 2};
    int beginCalls = 0;
    int status() { return statusValue; }
    IPAddress localIP() { return address; }
    void begin(const char*, const char*) { ++beginCalls; }
};
inline FakeWiFi WiFi;

struct WiFiClient {
    bool connectResult = true;
    bool online = false;
    bool disconnectWhenEmpty = false;
    bool pauseBeforeByte = false;
    unsigned long byteDelay = 0;
    unsigned long readyAt = 0;
    int connectCalls = 0;
    int stopCalls = 0;
    std::deque<std::vector<uint8_t>> responses;
    std::deque<uint8_t> incoming;
    std::vector<std::vector<uint8_t>> writes;

    bool connect(const char*, uint16_t) {
        ++connectCalls;
        online = connectResult;
        if (online && !responses.empty()) {
            incoming.assign(responses.front().begin(), responses.front().end());
            responses.pop_front();
        }
        return online;
    }
    size_t write(const uint8_t* data, size_t size) {
        writes.emplace_back(data, data + size);
        return size;
    }
    int available() {
        if (pauseBeforeByte) {
            readyAt = millis() + byteDelay;
            pauseBeforeByte = false;
        }
        return !incoming.empty() && millis() >= readyAt;
    }
    int read() {
        if (incoming.empty()) return -1;
        int byte = incoming.front();
        incoming.pop_front();
        pauseBeforeByte = byteDelay != 0;
        return byte;
    }
    bool connected() { return online && !(disconnectWhenEmpty && incoming.empty()); }
    void stop() { ++stopCalls; online = false; incoming.clear(); }
};
