#pragma once

// fetches the selected tracks from website.
// secondary arduino only

enum GreetingResult {
    GREETING_OK,     // enterTrack/exitTrack hold the current selection
    GREETING_NONE,   // nobody has picked a name yet
    GREETING_ERROR   // server error
};

#include <Arduino.h>

struct Greeting {
    GreetingResult result;
    int enterTrack;  // only if result = GREETING_OK
    int exitTrack;   // only if = GREETING_OK
    String initials; 
};

Greeting fetchGreeting();
