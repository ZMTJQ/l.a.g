#ifndef USERS_H
#define USERS_H

#include <Arduino.h>

struct User
{
    // what L.A.G uses to greet
    const char *name;
    const char *initials;
    // what L.A.G receives from BLE beacons
    const char *uuid;
    uint16_t major;
    uint16_t minor;
};

// find a registered user associated with BLE signal
const User *findUser(
    const String &uuid,
    uint16_t major,
    uint16_t minor);

#endif