#ifndef TEST_ARDUINO_BLE_H
#define TEST_ARDUINO_BLE_H
#include "Arduino.h"
#include <vector>

class BLEDevice {
public:
    bool present = false;
    bool hasData = false;
    std::vector<uint8_t> manufacturer;
    int signal = 0;
    int copyLimit = -1;

    explicit operator bool() const { return present; }
    bool hasManufacturerData() const { return hasData; }
    int manufacturerDataLength() const { return static_cast<int>(manufacturer.size()); }
    int manufacturerData(uint8_t *out, int capacity) const {
        int n = static_cast<int>(manufacturer.size());
        if (copyLimit >= 0 && n > copyLimit) n = copyLimit;
        if (n > capacity) n = capacity;
        for (int i = 0; i < n; ++i) out[i] = manufacturer[i];
        return n;
    }
    int rssi() const { return signal; }
};

class BLEClass {
public:
    bool beginResult = true;
    int scanResult = 1;
    int beginCalls = 0;
    int scanCalls = 0;
    int stopScanCalls = 0;
    BLEDevice nextDevice;

    bool begin() { ++beginCalls; return beginResult; }
    int scan() { ++scanCalls; return scanResult; }
    void stopScan() { ++stopScanCalls; }
    BLEDevice available() { BLEDevice d = nextDevice; nextDevice = BLEDevice{}; return d; }
};
extern BLEClass BLE;
#endif
