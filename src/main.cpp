#include <Arduino.h>
#include <WDT.h>
#include "clap_detector.h"
#include "board_comm.h"
#include "ble.h"
#include "state_machine.h"
#include "audio_player.h"
#include "led.h"
#include "track_link.h"

// latest selection from the secondary
static int enterTrack = 0;
static int exitTrack = 0;
static String initials = "";

// resets the board if loop() stops running for this long
static const long WATCHDOG_TIMEOUT_MS = 2000;

void setup()
{
    Serial.begin(115200);

    initLED();
    audioInit();
    initBoardComm();
    initTrackLink();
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

    if (!WDT.begin(WATCHDOG_TIMEOUT_MS)) {
        Serial.println("Watchdog failed to start");
    }

    Serial.println("L.A.G. system ready.");
}

void loop()
{
    WDT.refresh();
    clapUpdate();
    updateBoardComm();
    pollBLE();

    int newEnter, newExit;
    String newInitials;
    if (getNewGreeting(newEnter, newExit, newInitials) &&
        (newEnter != enterTrack || newExit != exitTrack || newInitials != initials)) {
        enterTrack = newEnter;
        exitTrack = newExit;
        initials = newInitials;
        Serial.println(String("New selection: initials=") + initials +
                       " enter=" + enterTrack + " exit=" + exitTrack);
    }

    FSMInput input = {};
    input.bleDetected = getNextBLEObservation(input.ble);
    input.clap = clapDetected();
    input.enterTrack = enterTrack;
    input.exitTrack = exitTrack;
    input.initials = initials.length() > 0 ? initials.c_str() : nullptr;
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
