#include <Arduino.h>
#include <MD_YX5300.h>
#include "audio_player.h"

static const int MAX_VOLUME = 30;

static MD_YX5300 mp3(Serial1);
static int volume = MAX_VOLUME;

void audioInit()
{
  Serial1.begin(MD_YX5300::SERIAL_BPS);
  mp3.begin();                 // waits for the module to boot
  mp3.setSynchronous(false);   // don't wait for a reply after each command
  audioSetVolume(volume);
}

void audioPlay(AudioTrack track)
{
  mp3.playTrack(track);
}

void audioStop()
{
  mp3.playStop();
}

void audioSetVolume(int v)
{
  volume = constrain(v, 0, MAX_VOLUME);
  mp3.volume(volume);
}

int audioGetVolume()
{
  return volume;
}
