#include "users.h"

// list of users (for now, just Zach)
static const User users[] = {
    {"Zach",
     "ZQ",
     "34002811-8809-3111-1111-111111111111",
     1,
     1},
};

// number of registered users
// could just hardcode this too, but this makes it dynamic as
// we add more users later
static const int USER_COUNT = sizeof(users) / sizeof(users[0]);

// find a user associated with a BLE signal
const User *findUser(
    const String &uuid,
    uint16_t major,
    uint16_t minor)
{
    for (int i = 0; i < USER_COUNT; i++)
    {
        // UUIDs can be hexadecimal with both uppercase and lowercase
        bool uuidMatches =
            uuid.equalsIgnoreCase(users[i].uuid);

        bool majorMatches =
            major == users[i].major;

        bool minorMatches =
            minor == users[i].minor;

        if (uuidMatches && majorMatches && minorMatches)
        {
            return &users[i];
        }
    }

    // return null if no corresponding user found
    return nullptr;
}