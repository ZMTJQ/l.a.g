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

void test_initialization()
{
    TEST_ASSERT_EQUAL(LOW, pins[7]);
}

void test_send_request()
{
    TEST_ASSERT_TRUE(sendLightToggle());
    TEST_ASSERT_EQUAL(HIGH, pins[7]);
}

void test_duplicate_request()
{
    TEST_ASSERT_TRUE(sendLightToggle());
    TEST_ASSERT_FALSE(sendLightToggle());
}

void test_acknowledgement()
{
    sendLightToggle();

    pins[8] = HIGH;
    updateBoardComm();

    TEST_ASSERT_TRUE(isToggleAcknowledged());
    TEST_ASSERT_EQUAL(LOW, pins[7]);

    // Secondary clears ACK.
    pins[8] = LOW;
    updateBoardComm();

    // Primary should be ready again.
    TEST_ASSERT_TRUE(sendLightToggle());
}

void test_timeout()
{
    sendLightToggle();

    fakeTime = 4999;
    updateBoardComm();

    TEST_ASSERT_FALSE(hasToggleTimedOut());

    fakeTime = 5000;
    updateBoardComm();

    TEST_ASSERT_TRUE(hasToggleTimedOut());
    TEST_ASSERT_EQUAL(LOW, pins[7]);
    TEST_ASSERT_FALSE(sendLightToggle());
}

int main()
{
    UNITY_BEGIN();

    RUN_TEST(test_initialization);
    RUN_TEST(test_send_request);
    RUN_TEST(test_duplicate_request);
    RUN_TEST(test_acknowledgement);
    RUN_TEST(test_timeout);

    return UNITY_END();
}

#endif // COMM_TEST