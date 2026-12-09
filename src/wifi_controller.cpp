#include <Arduino.h>
#include <WiFiS3.h>
#include <ArduinoJson.h>
#include "wifi_controller.h"
#include "wifi_secrets.h"

static const char* kasaIP = "192.168.0.132";
static const uint16_t kasaPort = 9999;

constexpr unsigned long RETRY_MS = 10000;
constexpr unsigned long RESPONSE_TIMEOUT = 1500;

static unsigned long lastAttempt = 0;
static WiFiClient client;

bool isWiFiConnected()
{
    return WiFi.status() == WL_CONNECTED &&
           WiFi.localIP() != IPAddress(0, 0, 0, 0);
}

bool initWiFi()
{
    if (!isWiFiConnected()) {
        WiFi.begin(LAG_WIFI_SSID, LAG_WIFI_PASSWORD);
        lastAttempt = millis();
    }

    return isWiFiConnected();
}

void updateWiFi()
{
    if (!isWiFiConnected() &&
        millis() - lastAttempt >= RETRY_MS) {
        initWiFi();
    }
}

static void encrypt(uint8_t* data, size_t length)
{
    uint8_t key = 171;

    for (size_t i = 0; i < length; i++) {
        data[i] ^= key;
        key = data[i];
    }
}

static void decrypt(uint8_t* data, size_t length)
{
    uint8_t key = 171;

    for (size_t i = 0; i < length; i++) {
        uint8_t encrypted = data[i];
        data[i] ^= key;
        key = encrypted;
    }
}

static bool readBytes(uint8_t* buffer, size_t length)
{
    size_t received = 0;
    unsigned long start = millis();

    while (received < length) {
        if (millis() - start >= RESPONSE_TIMEOUT) {
            return false;
        }

        if (client.available()) {
            int byte = client.read();

            if (byte >= 0) {
                buffer[received++] = byte;
            }
        } else if (!client.connected()) {
            return false;
        } else {
            delay(1);
        }
    }

    return true;
}

static bool sendPayload(const char* payload)
{
    uint32_t length = strlen(payload);
    uint8_t buffer[128];

    if (length > sizeof(buffer)) {
        return false;
    }

    uint8_t header[4] = {
        (uint8_t)(length >> 24),
        (uint8_t)(length >> 16),
        (uint8_t)(length >> 8),
        (uint8_t)length
    };

    memcpy(buffer, payload, length);
    encrypt(buffer, length);

    return client.write(header, 4) == 4 &&
           client.write(buffer, length) == length;
}

static bool receiveResponse(JsonDocument &response)
{
    uint8_t header[4];
    static uint8_t buffer[4096];

    if (!readBytes(header, 4)) {
        return false;
    }

    uint32_t length =
        ((uint32_t)header[0] << 24) |
        ((uint32_t)header[1] << 16) |
        ((uint32_t)header[2] << 8) |
        header[3];

    if (length == 0 || length > sizeof(buffer)) {
        return false;
    }

    if (!readBytes(buffer, length)) {
        return false;
    }

    decrypt(buffer, length);

    return !deserializeJson(
        response, (const char*)buffer, length
    );
}

static bool sendKasaCommand(
    const char* payload,
    JsonDocument &response)
{
    if (!isWiFiConnected()) {
        return false;
    }

    if (!client.connect(kasaIP, kasaPort)) {
        return false;
    }

    bool success =
        sendPayload(payload) &&
        receiveResponse(response);

    client.stop();

    return success;
}

bool getLightState(bool &isOn)
{
    JsonDocument response;

    if (!sendKasaCommand(
        R"({"system":{"get_sysinfo":{}}})",
        response)) {
        return false;
    }

    JsonVariant info = response["system"]["get_sysinfo"];

    int state = info["relay_state"] | -1;
    int error = info["err_code"] | -1;

    if (error != 0 || (state != 0 && state != 1)) {
        return false;
    }

    isOn = state == 1;
    return true;
}

bool setLightState(bool isOn)
{
    JsonDocument response;

    const char* command = isOn
        ? R"({"system":{"set_relay_state":{"state":1}}})"
        : R"({"system":{"set_relay_state":{"state":0}}})";

    return sendKasaCommand(command, response) &&
        (response["system"]["set_relay_state"]
                 ["err_code"] | -1) == 0;
}

bool toggleLight()
{
    bool isOn;

    return getLightState(isOn) &&
           setLightState(!isOn);
}