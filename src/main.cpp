#include <Arduino.h>
#include "clap_detector.h"
#include "board_comm.h"
#include "ble.h"
#include "state_machine.h"
#include "audio_player.h"
#include "led.h"

void setup()
{
    Serial.begin(115200);

    initLED();
    audioInit();
    initBoardComm();
    initFSM();

    if (clapInit(300)) {
        clapEnable();
        Serial.println("Clap detection enabled");
    } else {
        Serial.println("Microphone initialization failed");
    }

    if (!initBLE()) {
        Serial.println("BLE initialization or scan start failed.");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("L.A.G. system ready.");
}

void loop()
{
    clapUpdate();
    updateBoardComm();
    pollBLE();

    FSMInput input = {};
    input.bleDetected = getNextBLEObservation(input.ble);
    input.clap = clapDetected();
    if (input.clap) {
        clapClearFlag();
    }

    updateFSM(input, millis());

    if (isToggleAcknowledged()) {
        Serial.println("Light toggled successfully.");
    }
    if (hasToggleTimedOut()) {
        Serial.println("Light toggle timed out.");
    }
}
