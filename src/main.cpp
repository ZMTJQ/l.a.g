#include <Arduino.h>
#include "clap_detector.h"
#include "board_comm.h"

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
}

void loop()
{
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
