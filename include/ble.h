#ifndef BLE_H
#define BLE_H

#include <Arduino.h>

// ble signal info state machine utilizes
struct BLEObservation
{
    String uuid;
    uint16_t major;
    uint16_t minor;
    int rssi;
};

// init ble hardware, start scanning
bool initBLE();

// Services the BLE stack. Call once per main-loop iteration.
void pollBLE();

// Returns the next valid iBeacon observation, or false when none are available.
bool getNextBLEObservation(BLEObservation &observation);

#endif