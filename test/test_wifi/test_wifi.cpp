#include <unity.h>
#include <Arduino.h>
#include <cstring>
#include "../../src/wifi_controller.cpp"

unsigned long fakeMillis = 0;
unsigned long totalDelayMs = 0;
bool resetRequested = false;

// Wrap fixture JSON as a device response; encryption itself is not under test.
static std::vector<uint8_t> reply(const char* json)
{
    uint32_t size = strlen(json);
    std::vector<uint8_t> bytes = {
        uint8_t(size >> 24), uint8_t(size >> 16), uint8_t(size >> 8), uint8_t(size)
    };
    uint8_t key = 171;
    for (size_t i = 0; i < size; ++i) {
        key ^= uint8_t(json[i]);
        bytes.push_back(key);
    }
    return bytes;
}

void setUp() { fakeTime = 0; lastAttempt = 0; WiFi = FakeWiFi{}; client = WiFiClient{}; }
void tearDown() {}

void test_reconnect_waits_ten_seconds()
{
    WiFi.statusValue = 0;
    TEST_ASSERT_FALSE(initWiFi());
    TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    fakeTime = 9999;
    updateWiFi();
    TEST_ASSERT_EQUAL(1, WiFi.beginCalls);
    fakeTime = 10000;
    updateWiFi();
    TEST_ASSERT_EQUAL(2, WiFi.beginCalls);
    updateWiFi();
    TEST_ASSERT_EQUAL(2, WiFi.beginCalls);
}

void test_connected_wifi_does_not_retry()
{
    TEST_ASSERT_TRUE(initWiFi());
    fakeTime = 10000;
    updateWiFi();
    TEST_ASSERT_EQUAL(0, WiFi.beginCalls);
    WiFi.address = IPAddress(0, 0, 0, 0);
    TEST_ASSERT_FALSE(isWiFiConnected());
}

void test_reads_on_and_off_with_delayed_bytes()
{
    client.byteDelay = 2;
    client.responses.push_back(reply(R"({"system":{"get_sysinfo":{"relay_state":1,"err_code":0}}})"));
    client.responses.push_back(reply(R"({"system":{"get_sysinfo":{"relay_state":0,"err_code":0}}})"));
    bool on = false;
    TEST_ASSERT_TRUE(getLightState(on));
    TEST_ASSERT_TRUE(on);
    TEST_ASSERT_TRUE(getLightState(on));
    TEST_ASSERT_FALSE(on);
    TEST_ASSERT_EQUAL(2, client.stopCalls);
}

void test_bad_responses_preserve_output()
{
    const char* cases[] = {
        "not json", "{}",
        R"({"system":{"get_sysinfo":{"relay_state":1}}})",
        R"({"system":{"get_sysinfo":{"err_code":0}}})",
        R"({"system":{"get_sysinfo":{"relay_state":2,"err_code":0}}})",
        R"({"system":{"get_sysinfo":{"relay_state":0,"err_code":-1}}})"
    };
    for (const char* json : cases) {
        client.responses.push_back(reply(json));
        bool on = true;
        TEST_ASSERT_FALSE(getLightState(on));
        TEST_ASSERT_TRUE(on);
    }
    TEST_ASSERT_EQUAL(6, client.stopCalls);
}

void test_invalid_response_lengths()
{
    for (auto header : {std::vector<uint8_t>{0, 0, 0, 0},
                        std::vector<uint8_t>{0, 0, 16, 1}}) {
        client.responses.push_back(header);
        bool on = false;
        TEST_ASSERT_FALSE(getLightState(on));
    }
    TEST_ASSERT_EQUAL(0, fakeTime);
    TEST_ASSERT_EQUAL(2, client.stopCalls);
}

void test_timeout_closes_connection()
{
    bool on = false;
    TEST_ASSERT_FALSE(getLightState(on));
    TEST_ASSERT_EQUAL(RESPONSE_TIMEOUT, fakeTime);
    TEST_ASSERT_EQUAL(1, client.stopCalls);
}

void test_truncated_response_disconnects()
{
    auto bytes = reply("{}");
    bytes.pop_back();
    client.responses.push_back(bytes);
    client.disconnectWhenEmpty = true;
    bool on = false;
    TEST_ASSERT_FALSE(getLightState(on));
    TEST_ASSERT_EQUAL(0, fakeTime);
    TEST_ASSERT_EQUAL(1, client.stopCalls);
}

void test_set_state_checks_device_result()
{
    for (bool on : {false, true}) {
        client.responses.push_back(reply(R"({"system":{"set_relay_state":{"err_code":0}}})"));
        TEST_ASSERT_TRUE(setLightState(on));
        auto command = client.writes.back();
        decrypt(command.data(), command.size());
        std::string json(command.begin(), command.end());
        TEST_ASSERT_NOT_EQUAL(std::string::npos, json.find(on ? "\"state\":1" : "\"state\":0"));
    }
    client.responses.push_back(reply(R"({"system":{"set_relay_state":{"err_code":-1}}})"));
    TEST_ASSERT_FALSE(setLightState(true));
    client.responses.push_back(reply("{}"));
    TEST_ASSERT_FALSE(setLightState(true));
}

void test_toggle_sends_opposite_state()
{
    for (int state : {0, 1}) {
        std::string json = "{\"system\":{\"get_sysinfo\":{\"err_code\":0,\"relay_state\":" + std::to_string(state) + "}}}";
        client.responses.push_back(reply(json.c_str()));
        client.responses.push_back(reply(R"({"system":{"set_relay_state":{"err_code":0}}})"));
        TEST_ASSERT_TRUE(toggleLight());
        auto command = client.writes.back();
        decrypt(command.data(), command.size());
        std::string sent(command.begin(), command.end());
        TEST_ASSERT_NOT_EQUAL(std::string::npos, sent.find(state ? "\"state\":0" : "\"state\":1"));
    }
}

void test_failed_read_prevents_toggle_write()
{
    client.responses.push_back(reply("{}"));
    TEST_ASSERT_FALSE(toggleLight());
    TEST_ASSERT_EQUAL(1, client.connectCalls);
    TEST_ASSERT_EQUAL(2, client.writes.size()); // Only the read request's header and body.
}

void test_connection_failures()
{
    WiFi.statusValue = 0;
    TEST_ASSERT_FALSE(toggleLight());
    TEST_ASSERT_EQUAL(0, client.connectCalls);
    WiFi.statusValue = WL_CONNECTED;
    client.connectResult = false;
    TEST_ASSERT_FALSE(toggleLight());
    TEST_ASSERT_EQUAL(1, client.connectCalls);
    TEST_ASSERT_TRUE(client.writes.empty());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_reconnect_waits_ten_seconds);
    RUN_TEST(test_connected_wifi_does_not_retry);
    RUN_TEST(test_reads_on_and_off_with_delayed_bytes);
    RUN_TEST(test_bad_responses_preserve_output);
    RUN_TEST(test_invalid_response_lengths);
    RUN_TEST(test_timeout_closes_connection);
    RUN_TEST(test_truncated_response_disconnects);
    RUN_TEST(test_set_state_checks_device_result);
    RUN_TEST(test_toggle_sends_opposite_state);
    RUN_TEST(test_failed_read_prevents_toggle_write);
    RUN_TEST(test_connection_failures);
    return UNITY_END();
}
