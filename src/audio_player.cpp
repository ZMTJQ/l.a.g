#include <Arduino.h>
#include <MD_YX5300.h>
#include <SoftwareSerial.h>
#include "audio_player.h"

static const int MAX_VOLUME = 30;

static const int MP3_RX_PIN = 2;
static const int MP3_TX_PIN = 3; 

static SoftwareSerial mp3Serial(MP3_RX_PIN, MP3_TX_PIN);
static MD_YX5300 mp3(mp3Serial);
static int volume = MAX_VOLUME;

void audioInit()
{
  mp3Serial.begin(MD_YX5300::SERIAL_BPS);
  mp3.begin();                 // waits for the module to boot
  mp3.setSynchronous(false);   // don't wait for a reply after each command
  audioSetVolume(volume);
}

void audioPlay(int track)
{
  if (track < 1 || track > 255) return;  // 0 = nobody selected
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
