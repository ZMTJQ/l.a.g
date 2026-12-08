#include <Arduino.h>
#include "track_link.h"

// Message format:
// one line per message: "G <enter> <exit> <initials>\n"  (G = greeting)
// "G 11 12 ZQ\n", or "G 0 0 -\n" when nobody is selected
static const unsigned long LINK_BAUD = 9600;
static const unsigned long LINK_TIMEOUT_MS = 50;  // max wait for the rest of a message
static const char *NO_INITIALS = "-";

void initTrackLink()
{
    Serial1.begin(LINK_BAUD);
    Serial1.setTimeout(LINK_TIMEOUT_MS);
}

#ifdef LAG_PRIMARY

bool getNewGreeting(int &enterTrack, int &exitTrack, String &initials)
{
    if (!Serial1.available()) return false;  // nothing arrived

    // Waits for the rest of the line
    String line = Serial1.readStringUntil('\n');

    int enter, exit;
    char newInitials[16];  // %15s below leaves room for the '\0'
    if (sscanf(line.c_str(), "G %d %d %15s", &enter, &exit, newInitials) != 3) return false;  // malformed
    if (enter < 0 || enter > 255 || exit < 0 || exit > 255) return false;  // out of range

    enterTrack = enter;
    exitTrack = exit;
    initials = (strcmp(newInitials, NO_INITIALS) == 0) ? "" : newInitials;
    return true;
}

#else

bool sendGreeting(int enterTrack, int exitTrack, const String &initials)
{
    if (enterTrack < 0 || enterTrack > 255 ||
        exitTrack < 0 || exitTrack > 255) {
        return false;
    }

    String sent = (initials.length() > 0) ? initials : NO_INITIALS;
    Serial1.println(String("G ") + enterTrack + " " + exitTrack + " " + sent);
    return true;
}

#endif
