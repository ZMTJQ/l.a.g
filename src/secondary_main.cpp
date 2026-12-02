#include <Arduino.h>
#include "board_comm.h"
#include "wifi_controller.h"

void setup()
{
    Serial.begin(115200);

    initBoardComm();
    initWiFi();
}

void loop()
{
    updateBoardComm();

    if (hasToggleRequest()) {
        Serial.println("Toggle request received");

        if (toggleLight()) {
            acknowledgeToggle();
            Serial.println("Light toggled successfully");
        } else {
            Serial.println("Light toggle failed");
        }
    }

    updateWiFi();
}