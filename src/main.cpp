#include <Arduino.h>
#include "audio_player.h"
#include "clap_detector.h"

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

  // Dummy code to test the audio
  delay(3000);
  audioPlay(STARK_ARRIVED);
  delay(3000);
  audioPlay(STARK_LEFT);

  clapEnable();

  Serial.println("Microphone clap detection enabled!");
}

void loop() {
  
  clapUpdate();

  if (clapDetected()) {
    Serial.println("Clap detected!");
    clapClearFlag();
  }
}
