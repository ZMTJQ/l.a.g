// Test firmware: runs every module's tests in one upload.
//   pio run -e tests -t upload && pio device monitor
//
// To add a module: write test/<module>_tests.cpp with a run<Module>Tests()
// function, declare it below, and call it in setup().
#include <Arduino.h>
#include "test_utils.h"

void runAudioTests();
void runMicTests();

static int passed = 0;
static int failed = 0;

void testSection(const char *name)
{
  Serial.println();
  Serial.print("--- ");
  Serial.print(name);
  Serial.println(" ---");
}

void check(const char *name, int actual, int expected)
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

void checkTrue(const char *name, bool condition)
{
  if (condition) {
    passed++;
    Serial.print("PASS  ");
  } else {
    failed++;
    Serial.print("FAIL  ");
  }
  Serial.println(name);
}

void setup()
{
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {
    // wait briefly for the serial monitor
  }

  Serial.println();
  Serial.println("=== L.A.G TESTS ===");

  // Automatic tests first, then the ones that need a person
  runAudioTests();
  runMicTests();

  Serial.println();
  Serial.print("=== ");
  Serial.print(passed);
  Serial.print(" passed, ");
  Serial.print(failed);
  Serial.println(" failed ===");
}

void loop() {}
