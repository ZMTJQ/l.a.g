
#include <iostream>
#include <cstdlib>
#include <string>

#include "Arduino.h"
#include "track_link.h"

unsigned long fakeMillis = 0;
unsigned long totalDelayMs = 0;
bool resetRequested = false;

int passed = 0;
int failed = 0;

#define CHECK(condition, name) do { \
    if (condition) { \
        std::cout << "[PASS] " << name << "\n"; \
        passed++; \
    } else { \
        std::cout << "[FAIL] " << name << "\n"; \
        failed++; \
    } \
} while (0)

void printResults() {
    std::cout << "\n--------------------------\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    std::cout << "--------------------------\n";
}

#ifdef LAG_PRIMARY

void testNoIncomingMessage() {
    Serial1.reset();

    int enter = -1;
    int exit = -1;
    String initials = "XX";

    CHECK(!getNewGreeting(enter, exit, initials),
          "No incoming message returns false");
}

void testValidMessage() {
    Serial1.reset();
    Serial1.injectInput("G 11 12 ZQ\n");

    int enter = -1;
    int exit = -1;
    String initials;

    CHECK(getNewGreeting(enter, exit, initials),
          "Valid message is received");

    CHECK(enter == 11, "Enter track is parsed");
    CHECK(exit == 12, "Exit track is parsed");
    CHECK(initials == "ZQ", "Initials are parsed");
}

void testEmptyInitials() {
    Serial1.reset();
    Serial1.injectInput("G 5 6 -\n");

    int enter = -1;
    int exit = -1;
    String initials = "XX";

    bool received = getNewGreeting(enter, exit, initials);

    CHECK(received, "Message with empty-initials marker is received");
    CHECK(initials == "", "Dash marker becomes empty initials");
}

void testMalformedMessages() {
    Serial1.reset();
    Serial1.injectInput("INVALID\n");

    int enter = -1;
    int exit = -1;
    String initials;

    CHECK(!getNewGreeting(enter, exit, initials),
          "Malformed message is rejected");
}

void testIncompleteMessages() {
    Serial1.reset();
    Serial1.injectInput("G 11\n");

    int enter = -1;
    int exit = -1;
    String initials;

    CHECK(!getNewGreeting(enter, exit, initials),
          "Incomplete message is rejected");
}

void testOutOfRangeTracks() {
    int enter = -1;
    int exit = -1;
    String initials;

    Serial1.reset();
    Serial1.injectInput("G -1 12 ZQ\n");

    CHECK(!getNewGreeting(enter, exit, initials),
          "Negative enter track is rejected");

    Serial1.reset();
    Serial1.injectInput("G 11 256 ZQ\n");

    CHECK(!getNewGreeting(enter, exit, initials),
          "Exit track above 255 is rejected");
}

void testSerialInitialization() {
    Serial1.reset();

    initTrackLink();

    CHECK(Serial1.baudRate == 9600,
          "UART baud rate is set to 9600");

    CHECK(Serial1.timeoutMs == 50,
          "UART timeout is set to 50 ms");
}

int main() {
    std::cout << "\nPRIMARY TRACK LINK TESTS\n\n";

    testSerialInitialization();
    testNoIncomingMessage();
    testValidMessage();
    testEmptyInitials();
    testMalformedMessages();
    testIncompleteMessages();
    testOutOfRangeTracks();

    printResults();
    return failed == 0 ? 0 : 1;
}

#else

void testSerialInitialization() {
    Serial1.reset();

    initTrackLink();

    CHECK(Serial1.baudRate == 9600,
          "UART baud rate is set to 9600");

    CHECK(Serial1.timeoutMs == 50,
          "UART timeout is set to 50 ms");
}

void testValidGreeting() {
    Serial1.reset();

    bool result = sendGreeting(11, 12, "ZQ");

    CHECK(result, "Valid greeting is accepted");
    CHECK(Serial1.output == "G 11 12 ZQ\n",
          "Greeting message has correct format");
}

void testEmptyInitials() {
    Serial1.reset();

    bool result = sendGreeting(5, 6, "");

    CHECK(result, "Greeting with empty initials is accepted");
    CHECK(Serial1.output == "G 5 6 -\n",
          "Empty initials are transmitted as dash");
}

void testInvalidTracks() {
    Serial1.reset();

    CHECK(!sendGreeting(-1, 12, "ZQ"),
          "Negative enter track is rejected");

    CHECK(Serial1.output.empty(),
          "Invalid enter track sends no message");

    CHECK(!sendGreeting(11, 256, "ZQ"),
          "Exit track above 255 is rejected");

    CHECK(Serial1.output.empty(),
          "Invalid exit track sends no message");
}

int main() {
    std::cout << "\nSECONDARY TRACK LINK TESTS\n\n";

    testSerialInitialization();
    testValidGreeting();
    testEmptyInitials();
    testInvalidTracks();

    printResults();
    return failed == 0 ? 0 : 1;
}

#endif
