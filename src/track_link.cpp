#include <Arduino.h>
#include "track_link.h"

// Message format:
// one line per message: "T <enter> <exit>\n", 
// "T 9 10\n"
static const unsigned long LINK_BAUD = 9600;
static const unsigned long LINK_TIMEOUT_MS = 50;  // max wait for the rest of a message

void initTrackLink()
{
    Serial1.begin(LINK_BAUD);
    Serial1.setTimeout(LINK_TIMEOUT_MS);
}

#ifdef LAG_PRIMARY

bool getNewTracks(int &enterTrack, int &exitTrack)
{
    if (!Serial1.available()) return false;  // nothing arrived

    // Waits for the rest of the line
    String line = Serial1.readStringUntil('\n');

    int enter, exit;
    if (sscanf(line.c_str(), "T %d %d", &enter, &exit) != 2) return false;  // malformed
    if (enter < 0 || enter > 255 || exit < 0 || exit > 255) return false;  // out of range

    enterTrack = enter;
    exitTrack = exit;
    return true;
}

#else

bool sendTracks(int enterTrack, int exitTrack)
{
    if (enterTrack < 0 || enterTrack > 255 ||
        exitTrack < 0 || exitTrack > 255) {
        return false;
    }

    Serial1.println(String("T ") + enterTrack + " " + exitTrack);
}

#endif
