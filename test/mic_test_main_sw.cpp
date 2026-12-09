
#include <iostream>
#include <cassert>
#include <cstdlib>

#include "mocks/Arduino.h"
#include "mocks/FspTimer.h"
#include "clap_detector.h"

unsigned long fakeMillis = 1000;
unsigned long totalDelayMs = 0;
bool resetRequested = false;

int passed = 0;

void check(bool condition, const char* name) {
    if (condition) {
        std::cout << "[PASS] " << name << "\n";
        passed++;
    } else {
        std::cout << "[FAIL] " << name << "\n";
    }
}

int main() {

    std::cout << "\n=== MICROPHONE UNIT TESTS ===\n\n";

    FspTimer::timerAvailable = false;

    int readsBefore = analogReadCallCount;
    bool result = clapInit(300);

    check(!result, "Initialization fails when timer unavailable");
    check(
        analogReadCallCount - readsBefore == 64,
        "Initialization takes 64 baseline readings"
    );

    FspTimer::timerAvailable = true;

    readsBefore = analogReadCallCount;
    result = clapInit(300);

    check(result, "Microphone initialization succeeds");
    check(
        analogReadCallCount - readsBefore == 64,
        "Successful initialization takes 64 baseline readings"
    );

    check(
        mockAnalogReadResolution == 12,
        "ADC resolution configured to 12 bits"
    );

    check(FspTimer::beginCalled, "Timer begin called");
    check(FspTimer::setupCalled, "Timer IRQ configured");
    check(FspTimer::openCalled, "Timer opened");
    check(FspTimer::startCalled, "Timer started");

    mockAnalogReadValue = 2400;
    FspTimer::trigger();
    clapUpdate();

    check(!clapDetected(), "No clap detected while detection disabled");

    clapEnable();

    fakeMillis = 1000;
    mockAnalogReadValue = 2350;

    FspTimer::trigger();
    clapUpdate();

    check(clapDetected(), "Loud sound registers a clap");

    clapClearFlag();

    check(!clapDetected(), "Clearing flag removes detected clap");

    mockAnalogReadValue = 2048;
    fakeMillis = 1200;

    FspTimer::trigger();
    clapUpdate();

    check(!clapDetected(), "Quiet sound does not register a clap");

    clapSetThreshold(200);

    fakeMillis = 1300;
    mockAnalogReadValue = 2350;

    FspTimer::trigger();
    clapUpdate();

    check(clapDetected(), "Clap detected after threshold adjustment");
    clapClearFlag();

    FspTimer::trigger();
    clapUpdate();

    check(!clapDetected(), "Repeated clap inside refractory period ignored");

    fakeMillis = 1450;

    FspTimer::trigger();
    clapUpdate();

    check(!clapDetected(), "Clap at exactly 150 ms is ignored");

    fakeMillis = 1451;

    FspTimer::trigger();
    clapUpdate();

    check(clapDetected(), "Clap after 150 ms is accepted");
    clapClearFlag();

    uint16_t peak = clapGetPeakLevel();

    check(peak > 0, "Peak microphone level recorded");

    check(
        clapGetPeakLevel() == 0,
        "Peak level resets after being read"
    );

    clapDisable();

    mockAnalogReadValue = 3000;
    fakeMillis = 1700;

    FspTimer::trigger();
    clapUpdate();

    check(!clapDetected(), "Detection disabled successfully");

    clapEnable();

    mockAnalogReadValue = 3000;
    fakeMillis = 1800;

    FspTimer::trigger();
    clapUpdate();

    check(clapDetected(), "Detection works after re-enabling");

    std::cout << "\n==============================\n";
    std::cout << "Tests passed: " << passed << "\n";
    std::cout << "==============================\n";

    return 0;
}
