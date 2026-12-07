#include "state_machine.h"
#include "audio_player.h"
#include "board_comm.h"
#include "led.h"
#include "users.h"

namespace
{
    constexpr unsigned long NO_TIME = 0xFFFFFFFFUL;

    struct Beacon
    {
        bool valid;
        String uuid;
        uint16_t major;
        uint16_t minor;
        float avgRSSI;
    };

    State currentState = SCAN;
    Beacon candidate = {};
    Beacon activeBeacon = {};
    const User *activeUser = nullptr;

    int rssiBuffer[RSSI_BUF_SIZE] = {};
    int rssiCount = 0;
    int rssiHead = 0;

    unsigned long entryStartTime = NO_TIME;
    unsigned long exitStartTime = NO_TIME;
    unsigned long lastSeenTime = NO_TIME;

    bool sameBeacon(const Beacon &beacon, const BLEObservation &observation)
    {
        return beacon.valid &&
               beacon.uuid.equalsIgnoreCase(observation.uuid) &&
               beacon.major == observation.major &&
               beacon.minor == observation.minor;
    }

    void clearRSSI()
    {
        rssiCount = 0;
        rssiHead = 0;
    }

    void addRSSI(int rssi)
    {
        rssiBuffer[rssiHead] = rssi;
        rssiHead = (rssiHead + 1) % RSSI_BUF_SIZE;
        if (rssiCount < RSSI_BUF_SIZE)
        {
            ++rssiCount;
        }
    }

    float averageRSSI()
    {
        if (rssiCount == 0)
        {
            return 0.0f;
        }

        long total = 0;
        for (int i = 0; i < rssiCount; ++i)
        {
            total += rssiBuffer[i];
        }
        return static_cast<float>(total) / rssiCount;
    }

    void clearCandidate()
    {
        candidate = {};
        clearRSSI();
        entryStartTime = NO_TIME;
        lastSeenTime = NO_TIME;
    }

    void endVisit(int exitTrack)
    {
        if (activeUser != nullptr)
        {
            audioPlay(exitTrack);
        }

        clearLED();
        activeBeacon = {};
        activeUser = nullptr;
        clearCandidate();
        exitStartTime = NO_TIME;
        currentState = SCAN;
        Serial.println("Returning to SCAN.");
    }
}

void initFSM()
{
    currentState = SCAN;
    candidate = {};
    activeBeacon = {};
    activeUser = nullptr;
    clearRSSI();
    entryStartTime = NO_TIME;
    exitStartTime = NO_TIME;
    lastSeenTime = NO_TIME;
}

State updateFSM(const FSMInput &input, unsigned long clock)
{
    switch (currentState)
    {
    case SCAN:
        if (!input.bleDetected ||
            input.ble.rssi < ENTRY_THRESHOLD ||
            findUser(input.ble.uuid, input.ble.major, input.ble.minor) == nullptr)
        {
            // Transition 1 -> 1: no strong, registered beacon is available.
            break;
        }

        // Transition 1 -> 2: select the first strong registered beacon.
        candidate = {
            true,
            input.ble.uuid,
            input.ble.major,
            input.ble.minor,
            static_cast<float>(input.ble.rssi)};
        clearRSSI();
        addRSSI(input.ble.rssi);
        entryStartTime = clock;
        lastSeenTime = clock;
        currentState = VERIFY;
        Serial.println("Entering VERIFY.");
        break;

    case VERIFY:
        if (input.bleDetected && sameBeacon(candidate, input.ble))
        {
            if (rssiCount < RSSI_BUF_SIZE)
            {
                // Transition 2 -> 2(a): collect a sample before the buffer fills.
            }
            else
            {
                // Transition 2 -> 2(b): roll the full five-sample window.
            }
            addRSSI(input.ble.rssi);
            candidate.avgRSSI = averageRSSI();
            lastSeenTime = clock;
        }
        else if (input.bleDetected)
        {
            // Transition 2 -> 2(c): ignore observations for other beacons.
        }

        if (lastSeenTime != NO_TIME && clock - lastSeenTime >= BLE_TIMEOUT)
        {
            // Transition 2 -> 1(a): the selected candidate timed out.
            Serial.println("Candidate timed out during VERIFY.");
            clearCandidate();
            currentState = SCAN;
        }
        else if (entryStartTime != NO_TIME &&
                 clock - entryStartTime >= ENTRY_DURATION)
        {
            candidate.avgRSSI = averageRSSI();
            if (rssiCount > 0 && candidate.avgRSSI >= ENTRY_THRESHOLD)
            {
                // Transition 2 -> 3: the verification window passed.
                activeBeacon = candidate;
                activeUser = findUser(activeBeacon.uuid, activeBeacon.major, activeBeacon.minor);
                candidate = {};
                clearRSSI();
                entryStartTime = NO_TIME;
                lastSeenTime = clock;
                currentState = GREET;
                Serial.println("Candidate verified; entering GREET.");
            }
            else
            {
                // Transition 2 -> 1(b): the verification window failed.
                Serial.println("Candidate failed VERIFY; returning to SCAN.");
                clearCandidate();
                currentState = SCAN;
            }
        }
        else if (!input.bleDetected)
        {
            // Transition 2 -> 2(d): wait for another sample or a timed decision.
        }
        break;

    case GREET:
        if (activeUser != nullptr)
        {
            // Transition 3 -> 4(a): greet a registered user.
            audioPlay(input.enterTrack);
            // Show the website selection's initials, or the beacon user's if
            // nobody is selected
            displayInitials(input.initials != nullptr ? input.initials : activeUser->initials);
            Serial.print("Recognized user: ");
            Serial.println(activeUser->name);
        }
        else
        {
            // Transition 3 -> 4(b): defensive fallback if lookup no longer resolves.
            displayInitials("AH");
            Serial.println("Unrecognized beacon.");
        }

        clearRSSI();
        exitStartTime = clock;
        lastSeenTime = clock;
        currentState = MONITOR;
        Serial.println("Entering MONITOR.");
        break;

    case MONITOR:
        if (input.bleDetected && sameBeacon(activeBeacon, input.ble))
        {
            // Transition 4 -> 4(a): update the active beacon's RSSI window.
            addRSSI(input.ble.rssi);
            activeBeacon.avgRSSI = averageRSSI();
            lastSeenTime = clock;
        }

        if (lastSeenTime != NO_TIME && clock - lastSeenTime >= BLE_TIMEOUT)
        {
            // Transition 4 -> 1(b): no tracked beacon observation before timeout.
            Serial.println("Active beacon timed out.");
            endVisit(input.exitTrack);
        }
        else if (input.clap)
        {
            // Transition 4 -> 4(b): request a light toggle and keep monitoring.
            if (sendLightToggle())
            {
                Serial.println("Clap detected; light toggle requested.");
            }
            else
            {
                Serial.println("Clap detected; light toggle request rejected.");
            }
        }
        else if (exitStartTime != NO_TIME &&
                 clock - exitStartTime >= EXIT_DURATION)
        {
            if (rssiCount > 0 && activeBeacon.avgRSSI < EXIT_THRESHOLD)
            {
                // Transition 4 -> 1(a): the completed RSSI window verifies exit.
                Serial.println("Exit verified.");
                endVisit(input.exitTrack);
            }
            else
            {
                if (rssiCount == 0)
                {
                    // Transition 4 -> 4(d): no samples this window; keep waiting.
                }
                else
                {
                    // Transition 4 -> 4(e): RSSI is not low enough to verify exit.
                }
                clearRSSI();
                exitStartTime = clock;
            }
        }
        else
        {
            // Transition 4 -> 4(c): continue until the RSSI window is evaluated.
        }
        break;
    }

    return currentState;
}
