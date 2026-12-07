#pragma once
#include <Arduino.h>

// sends the enter/exit track numbers from the secondary arduino to the primary over UART

void initTrackLink();

// Secondary: send the initials and the two track numbers
bool sendGreeting(int enterTrack, int exitTrack, const String &initials);

// Primary: call every loop.
// Returns true (once) when a message arrives,
// and writes the numbers into enter/exitTrack.
// Pauses up to 50 ms while the rest of a message arrives.
bool getNewGreeting(int &enterTrack, int &exitTrack, String &initials);
