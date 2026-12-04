#include <Arduino.h>
#include <WDT.h>
#include "clap_detector.h"
#include "board_comm.h"

// Reset if loop() stops running for this long
static const unsigned long WATCHDOG_TIMEOUT_MS = 4000;

void setup()
{
    Serial.begin(115200);

    initBoardComm();

    if (clapInit(300)) {
        clapEnable();
        Serial.println("Clap detection enabled");
    } else {
        Serial.println("Microphone initialization failed");
    }

    // Start last so slow setup steps can't trigger a reset
    if (WDT.begin(WATCHDOG_TIMEOUT_MS)) {
        Serial.println("Watchdog enabled");
    } else {
        Serial.println("Watchdog initialization failed");
    }
}

void loop()
{
    WDT.refresh();  // pet the watchdog

    clapUpdate();
    updateBoardComm();

    if (clapDetected()) {
        clapClearFlag();

        Serial.println("Clap detected!");

        if (sendLightToggle()) {
            Serial.println("Toggle request sent");
        } else {
            Serial.println("Request rejected");
        }
    }

    if (isToggleAcknowledged()) {
        Serial.println("Light toggled successfully");
    }

    if (hasToggleTimedOut()) {
        Serial.println("Light toggle timed out");
    }
}
