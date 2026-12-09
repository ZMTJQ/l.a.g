#include <iostream>
#include <vector>
#include <string>
#include "mocks/ArduinoBLE.h"
#include "ble.h"

unsigned long fakeMillis = 0;
unsigned long totalDelayMs = 0;
bool resetRequested = false;
BLEClass BLE;

static int passed = 0;
static int failed = 0;
void check(const char *id, const char *description, bool condition) {
    if (condition) { ++passed; std::cout << "PASS [" << id << "] " << description << '\n'; }
    else { ++failed; std::cout << "FAIL [" << id << "] " << description << '\n'; }
}

std::vector<uint8_t> makeIBeacon(
    const std::vector<uint8_t> &uuidBytes,
    uint16_t major, uint16_t minor) {
    std::vector<uint8_t> d(25, 0);
    d[0] = 0x4C; d[1] = 0x00; d[2] = 0x02; d[3] = 0x15;
    for (size_t i = 0; i < 16; ++i) d[4 + i] = uuidBytes[i];
    d[20] = static_cast<uint8_t>(major >> 8);
    d[21] = static_cast<uint8_t>(major & 0xFF);
    d[22] = static_cast<uint8_t>(minor >> 8);
    d[23] = static_cast<uint8_t>(minor & 0xFF);
    d[24] = 0xC5; // measured power; parser currently does not consume it
    return d;
}

BLEDevice deviceWith(const std::vector<uint8_t> &data, int rssi) {
    BLEDevice d; d.present = true; d.hasData = true; d.manufacturer = data; d.signal = rssi; return d;
}

void resetFakes() {
    fakeMillis = 0; totalDelayMs = 0; resetRequested = false;
    BLE = BLEClass{};
}

void testInitialization() {
    resetFakes();
    check("BLE-INIT-01", "initBLE succeeds when BLE.begin and BLE.scan succeed", initBLE());
    check("BLE-INIT-02", "BLE.begin is called once", BLE.beginCalls == 1);
    check("BLE-INIT-03", "BLE.scan starts once", BLE.scanCalls == 1);

    resetFakes(); BLE.scanResult = 0;
    check("BLE-INIT-04", "initBLE reports scan-start failure", !initBLE());

    resetFakes(); BLE.beginResult = false;
    check("BLE-INIT-05", "initBLE reports BLE.begin failure", !initBLE());
    check("BLE-INIT-06", "BLE.begin failure requests board reset", resetRequested);
}

void testScanRestart() {
    resetFakes();
    initBLE();
    fakeMillis = 999; pollBLE();
    check("BLE-POLL-01", "scan is not restarted before 1000 ms", BLE.scanCalls == 1 && BLE.stopScanCalls == 0);
    fakeMillis = 1000; pollBLE();
    check("BLE-POLL-02", "scan restarts at 1000 ms", BLE.scanCalls == 2 && BLE.stopScanCalls == 1);
    fakeMillis = 1999; pollBLE();
    check("BLE-POLL-03", "next restart waits another full interval", BLE.scanCalls == 2);
    fakeMillis = 2000; BLE.scanResult = 0; pollBLE();
    check("BLE-POLL-04", "failed scan restart is attempted and scan timer resets", BLE.scanCalls == 3 && BLE.stopScanCalls == 2);
}

void testObservationParsing() {
    const std::vector<uint8_t> uuid = {
        0x34,0x00,0x28,0x11,0x88,0x09,0x31,0x11,
        0x11,0x11,0x11,0x11,0x11,0x11,0x11,0x11
    };
    const auto valid = makeIBeacon(uuid, 0x1234, 0xABCD);
    BLEObservation out;
    out.uuid = "UNCHANGED"; out.major = 77; out.minor = 88; out.rssi = -1;

    resetFakes(); BLE.nextDevice = deviceWith(valid, -63);
    check("BLE-PARSE-01", "valid iBeacon is returned as an observation", getNextBLEObservation(out));
    check("BLE-PARSE-02", "UUID is formatted in canonical 8-4-4-4-12 form", out.uuid == "34002811-8809-3111-1111-111111111111");
    check("BLE-PARSE-03", "major is decoded big-endian", out.major == 0x1234);
    check("BLE-PARSE-04", "minor is decoded big-endian", out.minor == 0xABCD);
    check("BLE-PARSE-05", "RSSI is copied from BLE device", out.rssi == -63);

    resetFakes(); BLE.nextDevice = BLEDevice{};
    check("BLE-PARSE-06", "no queued BLE device returns false", !getNextBLEObservation(out));

    auto noMarkers = valid; noMarkers[0] = 0xFF;
    resetFakes(); BLE.nextDevice = deviceWith(noMarkers, -50);
    check("BLE-PARSE-07", "non-Apple manufacturer data is rejected", !getNextBLEObservation(out));

    auto wrongType = valid; wrongType[2] = 0x03;
    resetFakes(); BLE.nextDevice = deviceWith(wrongType, -50);
    check("BLE-PARSE-08", "non-iBeacon manufacturer type is rejected", !getNextBLEObservation(out));

    auto wrongLengthMarker = valid; wrongLengthMarker[3] = 0x14;
    resetFakes(); BLE.nextDevice = deviceWith(wrongLengthMarker, -50);
    check("BLE-PARSE-09", "incorrect iBeacon data-length marker is rejected", !getNextBLEObservation(out));

    auto shortData = valid; shortData.resize(24);
    resetFakes(); BLE.nextDevice = deviceWith(shortData, -50);
    check("BLE-PARSE-10", "manufacturer data shorter than 25 bytes is rejected", !getNextBLEObservation(out));

    BLEDevice noManufacturer; noManufacturer.present = true; noManufacturer.hasData = false;
    resetFakes(); BLE.nextDevice = noManufacturer;
    check("BLE-PARSE-11", "device without manufacturer data is rejected", !getNextBLEObservation(out));

    BLEDevice truncated = deviceWith(valid, -50); truncated.copyLimit = 24;
    resetFakes(); BLE.nextDevice = truncated;
    check("BLE-PARSE-12", "truncated manufacturer-data read is rejected", !getNextBLEObservation(out));
}

int main() {
    std::cout << "====================================\nL.A.G. BLE UNIT TESTS\n====================================\n";
    testInitialization();
    testScanRestart();
    testObservationParsing();
    std::cout << "====================================\nRESULTS: " << passed << " passed, " << failed << " failed\n====================================\n";
    return failed == 0 ? 0 : 1;
}
