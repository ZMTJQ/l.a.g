#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>
#include "users.h"

const int ENTRY_THRESHOLD = -65;
const int EXIT_THRESHOLD = -75;
const unsigned long ENTRY_DURATION = 3000;
const unsigned long EXIT_DURATION = 3000;
const unsigned long BLE_TIMEOUT = 10000;
const unsigned long LOOP_INTERVAL = 10;
const int RSSI_BUFFER_LENGTH = 5;

enum SystemState
{
  SCAN,
  VERIFY,
  GREET,
  MONITOR
};

struct BeaconIdentity
{
  String uuid;
  uint16_t major;
  uint16_t minor;
};

SystemState currentState = SCAN;
BeaconIdentity candidate = {"", 0, 0};
BeaconIdentity activeBeacon = {"", 0, 0};
const User *activeUser = nullptr;

int rssiBuffer[RSSI_BUFFER_LENGTH] = {};
int rssiCount = 0;
int nextRSSIIndex = 0;

unsigned long lastSeenTime = 0;
unsigned long entryStartTime = 0;
unsigned long exitStartTime = 0;
unsigned long lastStateUpdate = 0;
bool entryTimerStarted = false;
bool exitTimerStarted = false;

#endif
