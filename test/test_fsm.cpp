
#include <iostream>
#include <string>

#include "Arduino.h"
#include "state_machine.h"
#include "audio_player.h"
#include "board_comm.h"
#include "led.h"



static int audioPlayCount = 0;
static int lastAudioTrack = -1;
static int ledClearCount = 0;
static int ledDisplayCount = 0;
static std::string displayedInitials;
static int toggleCount = 0;

void audioInit() {}

void audioPlay(int track) {
    audioPlayCount++;
    lastAudioTrack = track;
}

void audioStop() {}
void audioSetVolume(int) {}
int audioGetVolume() { return 0; }

void initLED() {}

void displayInitials(const char* initials) {
    ledDisplayCount++;
    displayedInitials = initials ? initials : "";
}

void clearLED() {
    ledClearCount++;
}

void initBoardComm() {}
void updateBoardComm() {}

bool sendLightToggle() {
    toggleCount++;
    return true;
}

bool isToggleAcknowledged() { return false; }
bool hasToggleTimedOut() { return false; }
bool hasToggleRequest() { return false; }
void acknowledgeToggle() {}


static int passed = 0;
static int failed = 0;

const char* REGISTERED_UUID = "34002811-8809-3111-1111-111111111111";

void check(const char* id, const char* description, bool condition) {
    if (condition) {
        passed++;
        std::cout << "PASS [" << id << "] " << description << "\n";
    } else {
        failed++;
        std::cout << "FAIL [" << id << "] " << description << "\n";
    }
}

FSMInput noInput() {
    FSMInput input{};
    input.bleDetected = false;
    input.clap = false;
    input.enterTrack = 0;
    input.exitTrack = 0;
    input.initials = nullptr;
    return input;
}

FSMInput beacon(const char* uuid, int rssi) {
    FSMInput input = noInput();
    input.bleDetected = true;
    input.ble.uuid = String(uuid);
    input.ble.major = 1;
    input.ble.minor = 1;
    input.ble.rssi = rssi;
    return input;
}

void resetOutputs() {
    audioPlayCount = 0;
    lastAudioTrack = -1;
    ledClearCount = 0;
    ledDisplayCount = 0;
    displayedInitials.clear();
    toggleCount = 0;
}

void resetFSM() {
    initFSM();
    resetOutputs();
}

// Enter MONITOR using the current implementation. entry duration = 2000 ms.
void enterMonitor(unsigned long start = 100) {
    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), start);
    updateFSM(noInput(), start + 2000);
    updateFSM(noInput(), start + 2001);
}


// START -> SCAN
void testInitialization() {
    resetFSM();

    check("START-01",
          "Initialization enters SCAN",
          updateFSM(noInput(), 0) == SCAN);
}

// SCAN: 1 -> 1, 1 -> 2
void testScan() {
    resetFSM();

    check("1-1",
          "No BLE observation keeps FSM in SCAN",
          updateFSM(noInput(), 100) == SCAN);

    check("1-1-WEAK",
          "Weak registered beacon is ignored",
          updateFSM(beacon(REGISTERED_UUID, -38), 200) == SCAN);

    check("1-1-UNKNOWN",
          "Unregistered beacon is ignored",
          updateFSM(beacon("unknown", -20), 300) == SCAN);

    check("1-2",
          "Strong registered beacon selects candidate",
          updateFSM(beacon(REGISTERED_UUID, -30), 400) == VERIFY);
}


// VERIFY: 2 -> 2(a), 2 -> 2(b), 2 -> 2(c), 2 -> 2(d)
void testVerify() {
    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), 100);

    check("2-2(a)",
          "Same candidate adds another RSSI sample",
          updateFSM(beacon(REGISTERED_UUID, -32), 200) == VERIFY);

    updateFSM(beacon(REGISTERED_UUID, -31), 300);
    updateFSM(beacon(REGISTERED_UUID, -29), 400);

    check("2-2(b)",
          "Full RSSI buffer continues updating",
          updateFSM(beacon(REGISTERED_UUID, -30), 500) == VERIFY);

    check("2-2(c)",
          "Different beacon does not replace candidate",
          updateFSM(beacon("different-beacon", -20), 600) == VERIFY);

    check("2-2(d)",
          "VERIFY waits when no BLE observation arrives",
          updateFSM(noInput(), 700) == VERIFY);
}


// VERIFY FAILURE: 2 -> 1(a), 2 -> 1(b)
void testVerifyFailure() {

    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), 100);
    check("2-1(a)",
          "Candidate timeout returns to SCAN",
          updateFSM(noInput(), 5100) == SCAN);

    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), 100);

    updateFSM(beacon(REGISTERED_UUID, -80), 200);
    updateFSM(beacon(REGISTERED_UUID, -80), 300);
    updateFSM(beacon(REGISTERED_UUID, -80), 400);
    updateFSM(beacon(REGISTERED_UUID, -80), 500);

    check("2-1(b)",
          "Candidate with insufficient average returns to SCAN",
          updateFSM(noInput(), 2100) == SCAN);
}

// VERIFY SUCCESS: 2 -> 3


void testVerifySuccess() {
    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), 100);

    check("2-3",
          "Candidate passing verification enters GREET",
          updateFSM(noInput(), 2100) == GREET);
}


void testEntryTimingBoundary() {
    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), 100);

    check("ENTRY-1999",
          "FSM remains in VERIFY at 1999 ms",
          updateFSM(noInput(), 2099) == VERIFY);

    check("ENTRY-2000",
          "FSM enters GREET at 2000 ms",
          updateFSM(noInput(), 2100) == GREET);
}


// GREET: 3 -> 4(a)
void testGreet() {
    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), 100);
    updateFSM(noInput(), 2100);

    FSMInput input = noInput();
    input.enterTrack = 11;
    input.initials = "ZQ";

    check("3-4(a)",
          "Recognized user transitions to MONITOR",
          updateFSM(input, 2101) == MONITOR);

    check("3-4(a)-AUDIO",
          "Selected greeting track is played",
          audioPlayCount == 1 && lastAudioTrack == 11);

    check("3-4(a)-LED",
          "Selected initials are displayed",
          ledDisplayCount == 1 &&
          displayedInitials == "ZQ");
}


// MONITOR: 4 -> 4(a), 4 -> 4(b), 4 -> 4(c)
void testMonitor() {
    enterMonitor();

    check("4-4(a)",
          "Active beacon updates monitoring state",
          updateFSM(beacon(REGISTERED_UUID, -30), 2200) == MONITOR);

    enterMonitor();

    FSMInput input = noInput();
    input.clap = true;

    check("4-4(b)",
          "Clap sends toggle request and stays in MONITOR",
          updateFSM(input, 2200) == MONITOR &&
          toggleCount == 1);

    resetFSM();

    input = noInput();
    input.clap = true;
    updateFSM(input, 100);

    check("NT-SCAN-CLAP",
          "Clap in SCAN does not request toggle",
          toggleCount == 0);

    resetFSM();
    updateFSM(beacon(REGISTERED_UUID, -30), 100);

    input = noInput();
    input.clap = true;
    updateFSM(input, 200);

    check("NT-VERIFY-CLAP",
          "Clap in VERIFY does not request toggle",
          toggleCount == 0);

    enterMonitor();

    check("4-4(c)",
          "MONITOR continues before exit window completes",
          updateFSM(noInput(), 4100) == MONITOR);
}


void testExitTimingBoundary() {
    enterMonitor(100);

    for (int i = 0; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -80), 2200 + i * 100);
    }

    check("EXIT-1999",
          "MONITOR remains active at 1999 ms of exit window",
          updateFSM(noInput(), 4100) == MONITOR);

    int previousAudioCount = audioPlayCount;
    FSMInput input = noInput();
    input.exitTrack = 12;

    check("EXIT-2000",
          "Low RSSI completes exit at 2000 ms",
          updateFSM(input, 4101) == SCAN);

    check("EXIT-AUDIO",
          "RSSI exit plays selected farewell track",
          audioPlayCount == previousAudioCount + 1 &&
          lastAudioTrack == 12);

    check("EXIT-LED",
          "RSSI exit clears LED matrix",
          ledClearCount > 0);
}

// MONITOR EXIT: 4 -> 4(d), 4 -> 4(e), 4 -> 1(a), 4 -> 1(b)
void testExitEvaluation() {
    enterMonitor(100);

    check("4-4(d)",
          "No RSSI samples keeps FSM in MONITOR",
          updateFSM(noInput(), 4101) == MONITOR);

    enterMonitor(100);

    for (int i = 0; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -50), 2200 + i * 100);
    }

    check("4-4(e)",
          "RSSI equal to exit threshold does not trigger exit",
          updateFSM(noInput(), 4101) == MONITOR);

    enterMonitor(100);

    for (int i = 0; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -80), 2200 + i * 100);
    }

    FSMInput input = noInput();
    input.exitTrack = 12;

    check("4-1(a)",
          "Low RSSI at window evaluation returns to SCAN",
          updateFSM(input, 4101) == SCAN);

    check("4-1(a)-AUDIO",
          "RSSI exit plays selected farewell track",
          lastAudioTrack == 12);

    check("4-1(a)-LED",
          "RSSI exit clears LED",
          ledClearCount > 0);

    enterMonitor(100);

    input = noInput();
    input.exitTrack = 12;

    check("4-1(b)",
          "BLE timeout returns to SCAN",
          updateFSM(input, 7101) == SCAN);

    check("4-1(b)-AUDIO",
          "BLE timeout plays selected farewell track",
          lastAudioTrack == 12);

    check("4-1(b)-LED",
          "BLE timeout clears LED",
          ledClearCount > 0);
}



void testNonTransitions() {
    resetFSM();

    check("NT-01",
          "Beacon below entry threshold does not leave SCAN",
          updateFSM(beacon(REGISTERED_UUID, -38), 100) == SCAN);

    resetFSM();

    updateFSM(beacon(REGISTERED_UUID, -30), 100);

    check("NT-02",
          "Second beacon does not replace candidate",
          updateFSM(beacon("different-beacon", -20), 200) == VERIFY);

    enterMonitor();

    check("NT-03",
          "Second beacon does not replace active user",
          updateFSM(beacon("different-beacon", -20), 2200) == MONITOR);

    enterMonitor();

    for (int i = 0; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -50), 2200 + i * 100);
    }

    check("NT-04",
          "Average exactly at exit threshold does not cause exit",
          updateFSM(noInput(), 4101) == MONITOR);
}


void testRSSICircularBuffer() {
    resetFSM();


    updateFSM(beacon(REGISTERED_UUID, -30), 100);

    for (int i = 1; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -30), 100 + i * 100);
    }

    for (int i = 0; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -40), 600 + i * 100);
    }

    check("RSSI-ROLL-01",
          "Circular buffer overwrites old strong samples",
          updateFSM(noInput(), 2100) == SCAN);
}


void testMonitorRSSICircularBuffer() {
    enterMonitor(100);

    for (int i = 0; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -40), 2200 + i * 100);
    }

    for (int i = 0; i < 5; i++) {
        updateFSM(beacon(REGISTERED_UUID, -60), 2700 + i * 100);
    }

    FSMInput input = noInput();
    input.exitTrack = 12;

    check("RSSI-ROLL-02",
          "MONITOR rolling window replaces old RSSI samples",
          updateFSM(input, 4101) == SCAN);
}


int main() {
    std::cout << "\n====================================\n";
    std::cout << "L.A.G. STATE MACHINE TESTS\n";
    std::cout << "Current implementation constants:\n";
    std::cout << "ENTRY_THRESHOLD = -37 dBm\n";
    std::cout << "EXIT_THRESHOLD  = -50 dBm\n";
    std::cout << "ENTRY_DURATION  = 2000 ms\n";
    std::cout << "EXIT_DURATION   = 2000 ms\n";
    std::cout << "BLE_TIMEOUT     = 5000 ms\n";
    std::cout << "====================================\n\n";

    testInitialization();
    testScan();
    testVerify();
    testVerifyFailure();
    testVerifySuccess();
    testEntryTimingBoundary();
    testGreet();
    testMonitor();
    testExitTimingBoundary();
    testExitEvaluation();
    testNonTransitions();
    testRSSICircularBuffer();
    testMonitorRSSICircularBuffer();

    std::cout << "\n====================================\n";
    std::cout << "RESULTS: " << passed << " passed, "
              << failed << " failed\n";
    std::cout << "====================================\n";

    return failed == 0 ? 0 : 1;
}
