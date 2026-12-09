#ifdef COMM_TEST

#include <unity.h>
#include <Arduino.h>
#include "../../src/board_comm.cpp"

unsigned long fakeMillis = 0;
unsigned long totalDelayMs = 0;
bool resetRequested = false;

void setUp()
{
    fakeTime = 0;
    pins[7] = LOW;
    pins[8] = LOW;

    initBoardComm();
    updateBoardComm();
}

void tearDown()
{
}

void test_no_request()
{
    TEST_ASSERT_FALSE(hasToggleRequest());
}

void test_receive_request()
{
    pins[7] = HIGH;
    updateBoardComm();

    TEST_ASSERT_TRUE(hasToggleRequest());

    // Same request should not be processed twice.
    updateBoardComm();
    TEST_ASSERT_FALSE(hasToggleRequest());
}

void test_acknowledge_request()
{
    pins[7] = HIGH;
    updateBoardComm();

    TEST_ASSERT_TRUE(hasToggleRequest());

    acknowledgeToggle();

    TEST_ASSERT_EQUAL(HIGH, pins[8]);

    // Primary clears REQUEST.
    pins[7] = LOW;
    updateBoardComm();

    TEST_ASSERT_EQUAL(LOW, pins[8]);
}

int main()
{
    UNITY_BEGIN();

    RUN_TEST(test_no_request);
    RUN_TEST(test_receive_request);
    RUN_TEST(test_acknowledge_request);

    return UNITY_END();
}

#endif // COMM_TEST