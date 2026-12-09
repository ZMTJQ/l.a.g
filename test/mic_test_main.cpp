#ifdef MIC_TEST

#include <Arduino.h>
#include "clap_detector.h"

unsigned long lastReport = 0;
unsigned long detectedCount = 0;

void setup() {
    Serial.begin(115200);

    while (!Serial && millis() < 5000) {
        // Wait briefly for Serial Monitor
    }

    Serial.println();
    Serial.println("=== LAG MICROPHONE TEST ===");

    if (clapInit(300)) {
        clapEnable();
        Serial.println("Microphone initialized successfully.");
        Serial.println("Make some noise or clap to test.");
    } else {
        Serial.println("ERROR: Microphone initialization failed.");
    }
}

void loop() {
    clapUpdate();

    if (clapDetected()) {
        clapClearFlag();
        detectedCount++;

        Serial.print("Clap detected! Total: ");
        Serial.println(detectedCount);
    }

    if (millis() - lastReport >= 5000) {
        lastReport = millis();

        Serial.print("Peak microphone level: ");
        Serial.println(clapGetPeakLevel());
    }
}

#endif // MIC_TEST