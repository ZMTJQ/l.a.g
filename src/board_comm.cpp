
#include <Arduino.h>
#include "board_comm.h"

constexpr int REQUEST_PIN = 7;
constexpr int ACK_PIN = 8;

#ifdef LAG_PRIMARY

constexpr unsigned long TIMEOUT_MS = 5000;

enum class LinkState {
    IDLE,
    WAIT_ACK,
    WAIT_CLEAR,
    FAULT
};

static LinkState state;
static unsigned long started;
static bool ackEvent;
static bool timeoutEvent;

#else

static bool armed;
static bool pending;
static bool inProgress;

#endif

void initBoardComm()
{
#ifdef LAG_PRIMARY
#ifndef LAG_MOCK_TOGGLE
    pinMode(REQUEST_PIN, OUTPUT);
    digitalWrite(REQUEST_PIN, LOW);
    pinMode(ACK_PIN, INPUT);
#endif

    state = LinkState::WAIT_CLEAR;
    started = millis();
    ackEvent = false;
    timeoutEvent = false;
#else
    pinMode(ACK_PIN, OUTPUT);
    digitalWrite(ACK_PIN, LOW);
    pinMode(REQUEST_PIN, INPUT);

    armed = digitalRead(REQUEST_PIN) == LOW;
    pending = false;
    inProgress = false;
#endif
}

void updateBoardComm()
{
#ifdef LAG_PRIMARY
#ifndef LAG_MOCK_TOGGLE
    switch (state) {
        case LinkState::IDLE:
            break;

        case LinkState::WAIT_ACK:
            if (digitalRead(ACK_PIN) == HIGH) {
                digitalWrite(REQUEST_PIN, LOW);
                ackEvent = true;
                started = millis();
                state = LinkState::WAIT_CLEAR;
            }
            else if (millis() - started >= TIMEOUT_MS) {
                digitalWrite(REQUEST_PIN, LOW);
                timeoutEvent = true;
                state = LinkState::FAULT;
            }
            break;

        case LinkState::WAIT_CLEAR:
            if (digitalRead(ACK_PIN) == LOW) {
                state = LinkState::IDLE;
            }
            else if (millis() - started >= TIMEOUT_MS) {
                timeoutEvent = true;
                state = LinkState::FAULT;
            }
            break;

        case LinkState::FAULT:
            // Recover once the secondary is idle again
            if (digitalRead(ACK_PIN) == LOW) {
                state = LinkState::IDLE;
            }
            break;
    }
#endif
#else
    if (digitalRead(REQUEST_PIN) == LOW) {
        digitalWrite(ACK_PIN, LOW);
        armed = true;
        pending = false;
        inProgress = false;
    }
    else if (armed) {
        armed = false;
        pending = true;
    }
#endif
}

#ifdef LAG_PRIMARY

bool sendLightToggle()
{
#ifdef LAG_MOCK_TOGGLE
    Serial.println("MOCK: Light toggle requested; no smart plug action performed.");
    return true;
#else
    if (state != LinkState::IDLE ||
        digitalRead(ACK_PIN) != LOW) {
        return false;
    }

    started = millis();
    digitalWrite(REQUEST_PIN, HIGH);
    state = LinkState::WAIT_ACK;

    return true;
#endif
}

bool isToggleAcknowledged()
{
    bool result = ackEvent;
    ackEvent = false;
    return result;
}

bool hasToggleTimedOut()
{
    bool result = timeoutEvent;
    timeoutEvent = false;
    return result;
}

#else

bool hasToggleRequest()
{
    if (!pending || digitalRead(REQUEST_PIN) == LOW) {
        return false;
    }

    pending = false;
    inProgress = true;
    return true;
}

void acknowledgeToggle()
{
    if (inProgress && digitalRead(REQUEST_PIN) == HIGH) {
        digitalWrite(ACK_PIN, HIGH);
    }

    inProgress = false;
}

#endif
