#include <Arduino.h>
#include "board_comm.h"
#include "track_link.h"
#include "greeting_api.h"
#include "wifi_controller.h"

static long GREETING_POLL_MS = 25000;

static long lastPoll = 0;
static bool polledOnce = false;

// Current selection (empty initials and 0/0 tracks = nobody selected)
static int enterTrack = 0;
static int exitTrack = 0;
static String initials = "";

static void pollGreeting()
{
    // fetch on boot, then every GREETING_POLL_MS
    if (polledOnce && millis() - lastPoll < GREETING_POLL_MS) return;
    if (!isWiFiConnected()) return;

    polledOnce = true;
    lastPoll = millis();

    Greeting greeting = fetchGreeting();
    switch (greeting.result) {
        case GREETING_OK:
            if (greeting.enterTrack != enterTrack || greeting.exitTrack != exitTrack ||
                greeting.initials != initials) {
                enterTrack = greeting.enterTrack;
                exitTrack = greeting.exitTrack;
                initials = greeting.initials;
                Serial.println("Selection changed");
            }
            break;

        case GREETING_NONE:
            enterTrack = 0;
            exitTrack = 0;
            initials = "";
            break;

        case GREETING_ERROR:
            return;
    }

    if (!sendGreeting(enterTrack, exitTrack, initials)) {
        Serial.println("Sending greeting to primary failed");
    }
}

void setup()
{
    Serial.begin(115200);

    initBoardComm();
    initTrackLink();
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
    pollGreeting();
}
