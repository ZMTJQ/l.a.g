
#include <iostream>
#include "Arduino.h"
#include "users.h"

unsigned long fakeMillis = 0;
unsigned long totalDelayMs = 0;
bool resetRequested = false;

int passed = 0;
int failed = 0;

const char* REGISTERED_UUID =
    "34002811-8809-3111-1111-111111111111";

void check(bool condition, const char* description) {
    if (condition) {
        passed++;
        std::cout << "[PASS] " << description << "\n";
    } else {
        failed++;
        std::cout << "[FAIL] " << description << "\n";
    }
}

int main() {

    std::cout << "\n=== USER LOOKUP TESTS ===\n\n";

    // 1. Exact match
    const User* user = findUser(
        String(REGISTERED_UUID), 1, 1
    );

    check(user != nullptr, "Registered user is found");

    check(
        user != nullptr && std::string(user->name) == "Zach",
        "Correct user name returned"
    );

    check(
        user != nullptr && std::string(user->initials) == "ZQ",
        "Correct initials returned"
    );



    user = findUser(String("unknown-uuid"), 1, 1);

    check(user == nullptr, "Unknown UUID rejected");

    user = findUser(String(REGISTERED_UUID), 2, 1);

    check(user == nullptr, "Incorrect major rejected");

    user = findUser(String(REGISTERED_UUID), 1, 2);

    check(user == nullptr, "Incorrect minor rejected");

    user = findUser(String(REGISTERED_UUID), 2, 2);

    check(user == nullptr, "Incorrect major and minor rejected");

    user = findUser(String(""), 1, 1);

    check(user == nullptr, "Empty UUID rejected");

    std::cout << "\n==============================\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    std::cout << "==============================\n";

    return failed == 0 ? 0 : 1;
}
