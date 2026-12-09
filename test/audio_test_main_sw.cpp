
#include <iostream>

#include "mocks/Arduino.h"
#include "mocks/SoftwareSerial.h"
#include "mocks/MD_YX5300.h"
#include "audio_player.h"

unsigned long fakeMillis = 1000;
unsigned long totalDelayMs = 0;
bool resetRequested = false;

int passed = 0;
int failed = 0;

void check(bool condition, const char* name) {
    if (condition) {
        std::cout << "[PASS] " << name << "\n";
        passed++;
    } else {
        std::cout << "[FAIL] " << name << "\n";
        failed++;
    }
}

int main() {

    std::cout << "\n=== AUDIO UNIT TESTS ===\n\n";

    audioInit();

    check(
        SoftwareSerial::beginCalled,
        "SoftwareSerial initialized"
    );

    check(
        SoftwareSerial::baudRate == MD_YX5300::SERIAL_BPS,
        "Correct serial baud rate used"
    );

    check(
        MD_YX5300::beginCalled,
        "MP3 module initialized"
    );

    check(
        !MD_YX5300::synchronous,
        "Asynchronous mode configured"
    );

    check(
        audioGetVolume() == 30,
        "Default volume is 30"
    );

    audioSetVolume(15);

    check(
        audioGetVolume() == 15,
        "Volume set to 15"
    );

    check(
        MD_YX5300::currentVolume == 15,
        "Volume command sent to MP3 module"
    );

    audioSetVolume(0);

    check(
        audioGetVolume() == 0,
        "Minimum volume accepted"
    );

    audioSetVolume(30);

    check(
        audioGetVolume() == 30,
        "Maximum volume accepted"
    );

    audioSetVolume(50);

    check(
        audioGetVolume() == 30,
        "Volume above 30 clamps to 30"
    );

    audioSetVolume(-5);

    check(
        audioGetVolume() == 0,
        "Negative volume clamps to 0"
    );

    audioPlay(1);

    check(
        MD_YX5300::lastPlayedTrack == 1,
        "Track 1 playback requested"
    );

    audioPlay(15);

    check(
        MD_YX5300::lastPlayedTrack == 15,
        "Track 15 playback requested"
    );

    audioPlay(255);

    check(
        MD_YX5300::lastPlayedTrack == 255,
        "Track 255 playback requested"
    );

    int previousCount = MD_YX5300::playCount;

    audioPlay(0);

    check(
        MD_YX5300::playCount == previousCount,
        "Track 0 ignored"
    );

    audioPlay(-1);

    check(
        MD_YX5300::playCount == previousCount,
        "Negative track ignored"
    );

    audioPlay(256);

    check(
        MD_YX5300::playCount == previousCount,
        "Track above 255 ignored"
    );

    int previousStops = MD_YX5300::stopCount;

    audioStop();

    check(
        MD_YX5300::stopCount == previousStops + 1,
        "Stop command sent to MP3 module"
    );


    std::cout << "\n==============================\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    std::cout << "==============================\n";

    return failed == 0 ? 0 : 1;
}
