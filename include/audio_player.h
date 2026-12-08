#pragma once

// Track numbers on the SD card
enum AudioTrack {
    // unused tracks anymore
    // EAGLE_ARRIVED  = 1,
    // EAGLE_LEFT     = 2,
    // STARK_ARRIVED  = 3,
    // STARK_LEFT     = 4,
    // CHIPTONE       = 5,

    // live tracks
    IRONMAN        = 6,
    WELCOME_MILDA  = 7,
    GOODBYE_MILDA  = 8,
    WELCOME_RIO    = 9,
    GOODBYE_RIO    = 10,
    WELCOME_ZACH   = 11,
    GOODBYE_ZACH   = 12,
    WELCOME_JOEL   = 13,
    GOODBYE_JOEL   = 14,
    WELCOME_ADITI  = 15,
    GOODBYE_ADITI  = 16,
    WELCOME_STARK  = 17
};

void audioInit();

void audioPlay(int track);
void audioStop();

void audioSetVolume(int volume);
int audioGetVolume();
