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

// Restarts duplicate-filtered scanning periodically.
void pollBLE();

// Processes at most one queued device and returns true for a valid iBeacon.
bool getNextBLEObservation(BLEObservation &observation);

#endif