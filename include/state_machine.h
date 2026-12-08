#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>
#include "ble.h"

// FSM states (numbered to match the spec's transition table)
enum State
{
    SCAN = 1,
    VERIFY = 2,
    GREET = 3,
    MONITOR = 4
};

// Everything the FSM reads each tick. Filled in by main (or by mock mode).
struct FSMInput
{
    bool bleDetected;    // true if a new BLE observation arrived this tick
    BLEObservation ble;  // bleID (uuid/major/minor) and bleRSSI; only valid if bleDetected
    bool clap;           // true if a clap was detected this tick
    int enterTrack;      // track to play on greet 
    int exitTrack;       // track to play on goodbye
    const char *initials; // initials to show on greet
};

// Tunable constants (spec section 4)
const int ENTRY_THRESHOLD = -37;              // dBm
const int EXIT_THRESHOLD = -50;               // dBm
const unsigned long ENTRY_DURATION = 2000;    // ms
const unsigned long EXIT_DURATION = 2000;     // ms
const unsigned long BLE_TIMEOUT = 5000;       // ms, no readings from tracked beacon -> treat as gone
const int RSSI_BUF_SIZE = 5;

// Start -> 1: reset all state variables and enter SCAN. Call once from setup().
void initFSM();

// Advance the FSM by one tick. Reads only its arguments and the FSM's own
// state variables (no sensor calls), so tests can feed it any input.
// Returns the state after the update.
State updateFSM(const FSMInput &input, unsigned long clock);

#endif
