#include <Arduino.h>
#include "audio_player.h"
#include "led.h"

// Placeholder until the state machine exists: plays each track once.
void setup()
{
  Serial.begin(115200);
  audioInit();
  initLED();
  displayInitials("Hi");
  // Dummy code to test the audio
  delay(3000);
  audioPlay(STARK_ARRIVED);
  delay(3000);
  audioPlay(STARK_LEFT);
  clearLED();
}

void loop() {}
