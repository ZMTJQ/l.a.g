#ifndef TEST_UTILS_H
#define TEST_UTILS_H

// Shared helpers for the test firmware (implemented in test_main.cpp).

// Print a header for a group of tests
void testSection(const char *name);

// PASS if actual == expected, otherwise FAIL with both values printed
void check(const char *name, int actual, int expected);

// PASS if condition is true
void checkTrue(const char *name, bool condition);

#endif
