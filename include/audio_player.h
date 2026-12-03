#pragma once

// Track numbers on the SD card.
enum AudioTrack
{
    STARK_LEFT = 1,
    EAGLE_LEFT = 2,
    STARK_ARRIVED = 3,
    EAGLE_ARRIVED = 4,
    AY = 5,
    IRON = 6
};

void audioInit();

// Playback where all return immediately.
void audioPlay(AudioTrack track); // interrupts whatever is playing
void audioStop();

// Volume, 0 (silent) to 30 (max).
void audioSetVolume(int volume);
int audioGetVolume();
