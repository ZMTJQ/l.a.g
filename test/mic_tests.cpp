// clap_detector tests (interactive: follow the prompts in the serial monitor)
#include <Arduino.h>
#include "clap_detector.h"
#include "test_utils.h"

static const int EXPECTED_CLAPS = 5;
static const unsigned long CLAP_WINDOW_MS = 10000;
static const unsigned long QUIET_WINDOW_MS = 5000;

// Count claps detected over the next `ms` milliseconds
static int countClaps(unsigned long ms)
{
  int count = 0;
  unsigned long start = millis();

  while (millis() - start < ms) {
    clapUpdate();
    while (clapDetected()) {
      clapClearFlag();
      count++;
      Serial.print("  clap ");
      Serial.println(count);
    }
  }
  return count;
}

void runMicTests()
{
  testSection("clap_detector");

  bool ok = clapInit(300);
  checkTrue("microphone initializes", ok);
  if (!ok) return;

  clapEnable();

  Serial.println("Stay quiet for 5 seconds...");
  clapGetPeakLevel();  // reset the peak tracker
  int quietClaps = countClaps(QUIET_WINDOW_MS);
  Serial.print("  peak level while quiet: ");
  Serial.println(clapGetPeakLevel());
  check("no claps detected in silence", quietClaps, 0);

  Serial.print("Clap ");
  Serial.print(EXPECTED_CLAPS);
  Serial.println(" times in the next 10 seconds...");
  clapGetPeakLevel();
  int claps = countClaps(CLAP_WINDOW_MS);
  Serial.print("  peak level while clapping: ");
  Serial.println(clapGetPeakLevel());
  check("each clap detected once", claps, EXPECTED_CLAPS);

  clapDisable();
}
