// Audio player test firmware: checks audioSetVolume/audioGetVolume.
//   pio run -e audio_test -t upload && pio device monitor
//
// Only compiled in the audio_test env. The mic_test env builds every file
// in test/, so this guard keeps it from seeing a second setup()/loop().
#ifdef AUDIO_TEST

#include <Arduino.h>
#include "audio_player.h"

static int passed = 0;
static int failed = 0;

// Compare a value against what we expected and print the result
static void check(const char *name, int actual, int expected)
{
    if (actual == expected) {
        passed++;
        Serial.print("PASS  ");
        Serial.println(name);
    } else {
        failed++;
        Serial.print("FAIL  ");
        Serial.print(name);
        Serial.print(": expected ");
        Serial.print(expected);
        Serial.print(", got ");
        Serial.println(actual);
    }
}

void setup()
{
    Serial.begin(115200);

    while (!Serial && millis() < 5000) {
        // Wait briefly for Serial Monitor
    }

    Serial.println();
    Serial.println("=== LAG AUDIO TEST ===");

    audioInit();

    audioSetVolume(15);
    check("volume in range", audioGetVolume(), 15);

    audioSetVolume(0);
    check("volume at minimum", audioGetVolume(), 0);

    audioSetVolume(30);
    check("volume at maximum", audioGetVolume(), 30);

    audioSetVolume(50);
    check("volume clamps high", audioGetVolume(), 30);

    audioSetVolume(-5);
    check("volume clamps low", audioGetVolume(), 0);

    Serial.print(passed);
    Serial.print(" passed, ");
    Serial.print(failed);
    Serial.println(" failed");
}

void loop() {}

#endif // AUDIO_TEST
