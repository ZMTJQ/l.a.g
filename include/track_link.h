#pragma once

// sends the enter/exit track numbers from the secondary arduino to the primary over UART

void initTrackLink();

// Secondary: send the two track numbers
bool sendTracks(int enterTrack, int exitTrack);

// Primary: call every loop.
// Returns true (once) when a message arrives,
// and writes the numbers into enter/exitTrack.
// Pauses up to 50 ms while the rest of a message arrives.
bool getNewTracks(int &enterTrack, int &exitTrack);
