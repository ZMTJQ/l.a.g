#include <Arduino.h>
#include "ble.h"
#include "led.h"
#include "audio_player.h"
#include "state_machine.h"
#include <ArduinoBLE.h>

void setup()
{
  Serial.begin(115200);
  while (!Serial)
  {
  }

  initLED();
  audioInit();
  if (!initBLE())
  {
    Serial.println("ERROR: BLE initialization or scan start failed.");
    while (true)
    {
      delay(1000);
    }
  }
  Serial.println("L.A.G. BLE state machine ready.");
}

bool sameBeacon(const BeaconIdentity &identity, const BLEObservation &observation)
{
  return identity.uuid.equalsIgnoreCase(observation.uuid) &&
         identity.major == observation.major &&
         identity.minor == observation.minor;
}

void clearRSSIWindow()
{
  rssiCount = 0;
  nextRSSIIndex = 0;
}

void addRSSI(int rssi)
{
  rssiBuffer[nextRSSIIndex] = rssi;
  nextRSSIIndex = (nextRSSIIndex + 1) % RSSI_BUFFER_LENGTH;
  if (rssiCount < RSSI_BUFFER_LENGTH)
  {
    ++rssiCount;
  }
}

int averageRSSI()
{
  int total = 0;
  for (int i = 0; i < rssiCount; ++i)
  {
    total += rssiBuffer[i];
  }
  return rssiCount == 0 ? 0 : total / rssiCount;
}

void clearCandidate()
{
  candidate = {"", 0, 0};
  entryStartTime = 0;
  entryTimerStarted = false;
  lastSeenTime = 0;
  clearRSSIWindow();
}

void returnToScan()
{
  clearLED();
  audioPlay(STARK_LEFT);
  activeBeacon = {"", 0, 0};
  activeUser = nullptr;
  exitStartTime = 0;
  exitTimerStarted = false;
  clearCandidate();
  currentState = SCAN;
  Serial.println("Returning to SCAN.");
}

void startCandidate(const BLEObservation &observation, unsigned long now)
{
  candidate = {observation.uuid, observation.major, observation.minor};
  addRSSI(observation.rssi);
  lastSeenTime = now;
  entryStartTime = now;
  entryTimerStarted = true;
  currentState = VERIFY;

  Serial.print("Candidate selected: ");
  Serial.print(observation.uuid);
  Serial.print(" major=");
  Serial.print(observation.major);
  Serial.print(" minor=");
  Serial.print(observation.minor);
  Serial.print(" RSSI=");
  Serial.println(observation.rssi);
  Serial.println("Entering VERIFY.");
}

void greetUser()
{
  activeUser = findUser(activeBeacon.uuid, activeBeacon.major, activeBeacon.minor);

  if (activeUser != nullptr)
  {
    audioPlay(STARK_ARRIVED);
    displayInitials(activeUser->initials);
    Serial.print("Recognized user: ");
    Serial.println(activeUser->name);
  }
  else
  {
    displayInitials("AH");
    Serial.println("Unrecognized iBeacon.");
  }

  clearRSSIWindow();
  exitStartTime = millis();
  exitTimerStarted = true;
  currentState = MONITOR;
  Serial.println("Entering MONITOR.");
}

void updateState(const BLEObservation *observation, unsigned long now)
{
  switch (currentState)
  {
  case SCAN:
    if (observation != nullptr && observation->rssi >= ENTRY_THRESHOLD)
    {
      startCandidate(*observation, now);
    }
    break;

  case VERIFY:
    if (observation != nullptr && sameBeacon(candidate, *observation))
    {
      addRSSI(observation->rssi);
      lastSeenTime = now;
    }

    if (currentState == VERIFY)
    {
      if (entryTimerStarted && now - entryStartTime >= ENTRY_DURATION)
      {
        const int average = averageRSSI();
        if (rssiCount > 0 && average >= ENTRY_THRESHOLD)
        {
          activeBeacon = candidate;
          entryTimerStarted = false;
          entryStartTime = 0;
          exitStartTime = 0;
          exitTimerStarted = false;
          activeUser = findUser(activeBeacon.uuid, activeBeacon.major, activeBeacon.minor);
          lastSeenTime = now;
          currentState = GREET;
          Serial.println("Candidate verified; entering GREET.");
          greetUser();
        }
        else
        {
          Serial.println("Candidate failed VERIFY; returning to SCAN.");
          clearCandidate();
          currentState = SCAN;
        }
      }
    }
    break;

  case GREET:
    greetUser();
    break;

  case MONITOR:
    if (observation != nullptr && sameBeacon(activeBeacon, *observation))
    {
      addRSSI(observation->rssi);
      lastSeenTime = now;
    }

    if (now - lastSeenTime >= BLE_TIMEOUT)
    {
      Serial.println("Active beacon timed out.");
      returnToScan();
    }
    else if (exitTimerStarted && now - exitStartTime >= EXIT_DURATION)
    {
      if (rssiCount > 0 && averageRSSI() < EXIT_THRESHOLD)
      {
        Serial.println("Exit verified.");
        returnToScan();
      }
      else
      {
        clearRSSIWindow();
        exitStartTime = now;
      }
    }
    break;
  }
}

void loop()
{
  pollBLE();

  BLEObservation observation;
  const unsigned long callStartedAt = millis();
  const bool hasObservation = getNextBLEObservation(observation);
  const unsigned long callDuration = millis() - callStartedAt;
  if (callDuration > 100)
  {
    Serial.print("BLE observation read took ");
    Serial.print(callDuration);
    Serial.println(" ms.");
  }

  const unsigned long now = millis();
  updateState(hasObservation ? &observation : nullptr, now);
}
