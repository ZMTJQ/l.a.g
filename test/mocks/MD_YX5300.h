#pragma once

#include "SoftwareSerial.h"

class MD_YX5300 {
public:
    static constexpr unsigned long SERIAL_BPS = 9600;

    inline static bool beginCalled = false;
    inline static bool synchronous = true;

    inline static int currentVolume = -1;
    inline static int lastPlayedTrack = -1;

    inline static int playCount = 0;
    inline static int stopCount = 0;
    inline static int volumeCallCount = 0;

    MD_YX5300(SoftwareSerial&) {}

    void begin() {
        beginCalled = true;
    }

    void setSynchronous(bool enabled) {
        synchronous = enabled;
    }

    void volume(int v) {
        currentVolume = v;
        volumeCallCount++;
    }

    void playTrack(int track) {
        lastPlayedTrack = track;
        playCount++;
    }

    void playStop() {
        stopCount++;
    }
};