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

// Services BLE and periodically restarts duplicate-filtered scanning.
void pollBLE();

// Processes at most one queued BLE device; BLE.available() polls the stack.
// Returns false if no device is queued or the device is not a valid iBeacon.
bool getNextBLEObservation(BLEObservation &observation);

#endif