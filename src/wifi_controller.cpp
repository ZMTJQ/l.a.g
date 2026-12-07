#include <Arduino.h>
#include <WiFiS3.h>
#include <ArduinoJson.h>
#include "wifi_controller.h"
#include "wifi_secrets.h"

// The plug's address on the current WiFi network.
// NOTE: It changes when you switch networks
static const char* kasaIP = "192.168.0.132";
static const uint16_t kasaPort = 9999;

constexpr unsigned long RETRY_MS = 10000;
constexpr unsigned long RESPONSE_TIMEOUT = 1500;

static unsigned long lastAttempt = 0;
static WiFiClient client;

// ---------------- WiFi Helpers ----------------

bool isWiFiConnected()
{
    return WiFi.status() == WL_CONNECTED;
}

bool initWiFi()
{
    if (isWiFiConnected()) {
        return true;
    }

    WiFi.begin(LAG_WIFI_SSID, LAG_WIFI_PASSWORD);
    lastAttempt = millis();

    if (isWiFiConnected()) {
        Serial.println("WiFi connected");
        Serial.println(WiFi.localIP());
        return true;
    }

    Serial.println("WiFi connection failed");
    return false;
}

void updateWiFi()
{
    if (!isWiFiConnected() &&
        millis() - lastAttempt >= RETRY_MS) {
        initWiFi();
    }
}

// ---------------- Kasa Helpers ----------------

// Read an exact number of bytes with a timeout.
static bool readBytes(uint8_t* buffer, size_t length)
{
    size_t received = 0;
    unsigned long start = millis();

    while (received < length) {
        if (millis() - start >= RESPONSE_TIMEOUT) {
            return false;
        }

        if (client.available()) {
            buffer[received++] = client.read();
        }
        else if (!client.connected()) {
            return false;
        }
        else {
            delay(1);
        }
    }

    return true;
}

static bool sendKasaCommand(
    const char* jsonPayload,
    JsonDocument &response)
{
    if (!isWiFiConnected()) {
        return false;
    }

    if (!client.connect(kasaIP, kasaPort)) {
        Serial.println("Kasa connection failed");
        return false;
    }

    uint32_t len = strlen(jsonPayload);

    // Send 4-byte big-endian header.
    uint8_t header[4] = {
        (uint8_t)(len >> 24),
        (uint8_t)(len >> 16),
        (uint8_t)(len >> 8),
        (uint8_t)len
    };

    if (client.write(header, 4) != 4) {
        client.stop();
        return false;
    }

    // Encrypt and send command.
    uint8_t key = 171;

    for (uint32_t i = 0; i < len; i++) {
        uint8_t encryptedByte = jsonPayload[i] ^ key;
        key = encryptedByte;

        if (client.write(encryptedByte) != 1) {
            client.stop();
            return false;
        }
    }

    // Read response header.
    if (!readBytes(header, 4)) {
        client.stop();
        return false;
    }

    uint32_t responseLength =
        ((uint32_t)header[0] << 24) |
        ((uint32_t)header[1] << 16) |
        ((uint32_t)header[2] << 8)  |
        (uint32_t)header[3];

    // Validate response size.
    static uint8_t buffer[4096];

    if (responseLength == 0 ||
        responseLength >= sizeof(buffer)) {
        client.stop();
        return false;
    }

    // Read encrypted response.
    if (!readBytes(buffer, responseLength)) {
        client.stop();
        return false;
    }

    // Decrypt response.
    key = 171;

    for (uint32_t i = 0; i < responseLength; i++) {
        uint8_t encryptedByte = buffer[i];
        buffer[i] = encryptedByte ^ key;
        key = encryptedByte;
    }

    buffer[responseLength] = '\0';

    client.stop();

    // Parse JSON response.
    return !deserializeJson(
        response,
        (const char*)buffer,
        responseLength
    );
}

// ---------------- Light Helpers ----------------

bool getLightState(bool &isOn)
{
    JsonDocument response;

    if (!sendKasaCommand(
        "{\"system\":{\"get_sysinfo\":{}}}",
        response)) {
        return false;
    }

    JsonVariant info =
        response["system"]["get_sysinfo"];

    if ((info["err_code"] | -1) != 0) {
        return false;
    }

    int relayState = info["relay_state"] | -1;

    if (relayState != 0 && relayState != 1) {
        return false;
    }

    isOn = relayState == 1;
    return true;
}

bool setLightState(bool isOn)
{
    JsonDocument response;

    const char* command = isOn
        ? "{\"system\":{\"set_relay_state\":{\"state\":1}}}"
        : "{\"system\":{\"set_relay_state\":{\"state\":0}}}";

    if (!sendKasaCommand(command, response)) {
        return false;
    }

    return (response["system"]["set_relay_state"]
                    ["err_code"] | -1) == 0;
}

bool toggleLight()
{
    bool isOn;

    if (!getLightState(isOn)) {
        return false;
    }

    return setLightState(!isOn);
}