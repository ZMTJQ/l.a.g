// audio_player tests (automatic)
#include <Arduino.h>
#include "audio_player.h"
#include "test_utils.h"

void runAudioTests()
{
  testSection("audio_player");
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
}
