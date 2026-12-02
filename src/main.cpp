#include <Arduino.h>
#include "audio_player.h"
#include "clap_detector.h"
#include "led.h"

// Placeholder until the state machine exists: plays each track once.
void setup()
{
  Serial.begin(115200);
  audioInit();

  // mic initialization
  if (!clapInit(300)) {
    Serial.println("Microphone initialization failed!");
  } 
  else {
    Serial.println("Microphone initialized!");
  }

  initLED();
  displayInitials("Hi");

  clapEnable();

  Serial.println("Microphone clap detection enabled!");
  clearLED();
}

void loop() {
  
  clapUpdate();

  if (clapDetected()) {
    Serial.println("Clap detected!");
    audioPlay(STARK_ARRIVED);
    clapClearFlag();
  }
}
