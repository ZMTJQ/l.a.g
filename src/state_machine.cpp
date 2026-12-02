#include "state_machine.h"
#include "users.h"
#include "audio_player.h"
#include "led.h"

// ---------------------------------------------------------------------------
// State variables (spec section 4). Private to this file.
// ---------------------------------------------------------------------------

// Stands in for "None" on timestamps
static const unsigned long NO_TIME = 0xFFFFFFFF;

// A BLE beacon being tracked (candidate or active user)
struct Beacon
{
    bool valid;      // false means "None"
    String uuid;     // uuid + major + minor together form the bleID
    int major;
    int minor;
    float avgRSSI;
};

static State curState;
static Beacon candidate;
static Beacon activeUser;
static const User *activeUserProfile;  // non-null iff userRecognized

// rssiBuf: the RSSI_BUF_SIZE most recent readings (circular buffer)
static int rssiBuf[RSSI_BUF_SIZE];
static int rssiCount;  // len(rssiBuf)
static int rssiHead;   // index of the next slot to write

static unsigned long entryStartTime;
static unsigned long exitStartTime;
static unsigned long lastTime;
static bool userRecognized;

// ---------------------------------------------------------------------------
// FSM
// ---------------------------------------------------------------------------

void initFSM()
{
    // Start -> 1
    curState = SCAN;
    candidate.valid = false;
    activeUser.valid = false;
    activeUserProfile = nullptr;
    rssiCount = 0;
    rssiHead = 0;
    entryStartTime = NO_TIME;
    exitStartTime = NO_TIME;
    lastTime = NO_TIME;
    userRecognized = false;
}

State updateFSM(const FSMInput &input, unsigned long clock)
{
    switch (curState)
    {
    case SCAN:
        // 1 -> 2: bleDetected && bleRSSI >= ENTRY_THRESHOLD
        //   candidate.id = bleID, rssiBuf.append(bleRSSI), lastTime = clock
        // TODO

        // 1 -> 1: otherwise, keep scanning
        break;

    case VERIFY:
        // 2 -> 1 (c): clock - lastTime >= BLE_TIMEOUT
        //   candidate = None, rssiBuf = [], entryStartTime = None, lastTime = None
        // TODO

        // 2 -> 2 (a): bleDetected && bleID == candidate.id
        //   rssiBuf.append(bleRSSI), candidate.avgRSSI = average, lastTime = clock
        //   (readings from other beacons are ignored)
        // TODO

        // The rest only run on ticks with no new BLE reading (!bleDetected)
        // and once the buffer is full (rssiCount == RSSI_BUF_SIZE):
        //
        // 2 -> 1 (a): avg < ENTRY_THRESHOLD && entryStartTime == None
        //   candidate = None, rssiBuf = [], entryStartTime = None, lastTime = None
        // 2 -> 1 (b): avg < ENTRY_THRESHOLD && clock - entryStartTime >= ENTRY_DURATION
        //   candidate = None, rssiBuf = [], entryStartTime = None, lastTime = None
        // 2 -> 2 (b): avg >= ENTRY_THRESHOLD && entryStartTime == None
        //   entryStartTime = clock
        // 2 -> 2 (c): avg >= ENTRY_THRESHOLD && clock - entryStartTime < ENTRY_DURATION
        //   (keep waiting)
        // 2 -> 3:     avg >= ENTRY_THRESHOLD && clock - entryStartTime >= ENTRY_DURATION
        //   activeUser = candidate, candidate = None, rssiBuf = [],
        //   entryStartTime = None, userRecognized = lookup(activeUser.id)
        // TODO
        break;

    case GREET:
        // 3 -> 4 (a): userRecognized
        //   output: play personalized greeting, displayInitials(user initials)
        // 3 -> 4 (b): !userRecognized
        //   output: play unknown-user greeting, displayInitials("AH")
        // Both: exitStartTime = None, rssiBuf = [], lastTime = clock
        // TODO
        break;

    case MONITOR:
        // 4 -> 1 (b): clock - lastTime >= BLE_TIMEOUT
        //   output: play goodbye, clearLED()
        //   activeUser = None, userRecognized = false, rssiBuf = [], exitStartTime = None, lastTime = None
        // TODO

        // 4 -> 4 (a): bleDetected && bleID == activeUser.id
        //   rssiBuf.append(bleRSSI), activeUser.avgRSSI = average, lastTime = clock
        //   (other beacons are ignored: one active user at a time)
        // TODO

        // 4 -> 4 (b): clap
        //   output: send light toggle to secondary Arduino
        // TODO

        // Exit check on activeUser.avgRSSI:
        // 4 -> 4 (c): avg >= EXIT_THRESHOLD
        //   exitStartTime = None
        // 4 -> 4 (d): avg < EXIT_THRESHOLD && exitStartTime == None
        //   exitStartTime = clock
        // 4 -> 4 (e): avg < EXIT_THRESHOLD && clock - exitStartTime < EXIT_DURATION
        //   (keep monitoring)
        // 4 -> 1 (a): avg < EXIT_THRESHOLD && clock - exitStartTime >= EXIT_DURATION
        //   output: play goodbye, clearLED()
        //   activeUser = None, userRecognized = false, rssiBuf = [], exitStartTime = None, lastTime = None
        // TODO
        break;
    }

    return curState;
}
