#include <ArduinoBLE.h>
#include "ble.h"

// namespace isn't necessary, but it keeps helpers private to this file
// which is fine since we're keeping all BLE logic here
namespace
{
    // these values are fixed at compile time, and
    // help us confirm that we're receiving a BLE signal
    // from an iBeacon device, bc that's what FeasyBeacons
    // are. Other devices/brands are iBeacons too, but
    // this should decrease the amount of signals we consider.
    constexpr uint8_t APPLE_COMPANY_ID_LOW = 0x4C;
    constexpr uint8_t APPLE_COMPANY_ID_HIGH = 0x00;
    constexpr uint8_t IBEACON_TYPE = 0x02;
    constexpr uint8_t IBEACON_DATA_LENGTH = 0x15;
    constexpr int IBEACON_MANUFACTURER_DATA_LENGTH = 25;
    constexpr unsigned long SCAN_RESTART_INTERVAL = 1000;
    unsigned long scanStartedAt = 0;

    String formatUuid(const uint8_t *bytes)
    {
        // BLE standard UUID format is 128 bits arranged in
        // 8-4-4-4-12 hex pattern. We receive just the 16 raw bytes,
        // so we have reformat w hyphens, etc
        char uuid[37];
        snprintf(
            uuid,
            sizeof(uuid),
            "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
            bytes[0], bytes[1], bytes[2], bytes[3],
            bytes[4], bytes[5], bytes[6], bytes[7],
            bytes[8], bytes[9], bytes[10], bytes[11],
            bytes[12], bytes[13], bytes[14], bytes[15]);
        return String(uuid);
    }

    // this confirms BLE information is coming from an iBeacon
    // device. We reject if not, because FeasyBeacons are iBeacons
    bool parseIBeacon(BLEDevice device, BLEObservation &observation)
    {
        // if not enough data to be iBeacon, reject
        if (!device.hasManufacturerData() ||
            device.manufacturerDataLength() < IBEACON_MANUFACTURER_DATA_LENGTH)
        {
            return false;
        }

        uint8_t data[IBEACON_MANUFACTURER_DATA_LENGTH];
        if (device.manufacturerData(data, sizeof(data)) < sizeof(data))
        {
            return false;
        }

        // ensure company ID and iBeacon markers are present
        if (data[0] != APPLE_COMPANY_ID_LOW ||
            data[1] != APPLE_COMPANY_ID_HIGH ||
            data[2] != IBEACON_TYPE ||
            data[3] != IBEACON_DATA_LENGTH)
        {
            return false;
        }

        // format BLE observation as expected by state machine logic
        observation.uuid = formatUuid(&data[4]);
        observation.major = (static_cast<uint16_t>(data[20]) << 8) | data[21];
        observation.minor = (static_cast<uint16_t>(data[22]) << 8) | data[23];
        observation.rssi = device.rssi();
        return true;
    }
}

// start BLE scanning
bool initBLE()
{
    if (!BLE.begin())
    {
        Serial.println("BLE failed to start. Attempting an ESP32 reset...");
        Serial.println("The board may disconnect briefly; reopen Serial Monitor if needed.");
        delay(1000);

        static const char RESET[] = "AT+RESET\n";
        Serial2.write(RESET, sizeof(RESET) - 1);
        delay(2000);
        NVIC_SystemReset();
        return false;
    }

    const int scanResult = BLE.scan();
    scanStartedAt = millis();
    return scanResult != 0;
}

// Restart duplicate-filtered scanning to allow fresh reports from known devices.
void pollBLE()
{
    if (millis() - scanStartedAt < SCAN_RESTART_INTERVAL)
    {
        return;
    }

    BLE.stopScan();
    if (BLE.scan() == 0)
    {
        Serial.println("ERROR: BLE scan restart failed.");
    }
    scanStartedAt = millis();
}

// BLE.available() polls the BLE stack and returns at most one queued device.
bool getNextBLEObservation(BLEObservation &observation)
{
    BLEDevice device = BLE.available();
    if (!device)
    {
        return false;
    }

    return parseIBeacon(device, observation);
}