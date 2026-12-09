
#pragma once
#ifndef TEST_ARDUINO_H
#define TEST_ARDUINO_H

#include <string>
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <stdint.h>

class String {
private:
    std::string value;

public:
    String() = default;
    String(const char* s) : value(s ? s : "") {}
    String(const std::string& s) : value(s) {}
    String(int n) : value(std::to_string(n)) {}

    bool equalsIgnoreCase(const char* other) const {
        if (!other) return false;
        std::string rhs(other);
        if (value.size() != rhs.size()) return false;

        for (size_t i = 0; i < value.size(); i++) {
            if (std::tolower(static_cast<unsigned char>(value[i])) !=
                std::tolower(static_cast<unsigned char>(rhs[i]))) {
                return false;
            }
        }
        return true;
    }

    bool equalsIgnoreCase(const String& other) const {
        return equalsIgnoreCase(other.c_str());
    }

    const char* c_str() const { return value.c_str(); }
    size_t length() const { return value.length(); }

    bool operator==(const String& other) const {
        return value == other.value;
    }

    bool operator==(const char* other) const {
        return value == (other ? other : "");
    }
};

inline String operator+(const String& lhs, const String& rhs) {
    return String(std::string(lhs.c_str()) + rhs.c_str());
}

inline String operator+(const String& lhs, int rhs) {
    return String(std::string(lhs.c_str()) + std::to_string(rhs));
}

inline String operator+(const String& lhs, const char* rhs) {
    return String(std::string(lhs.c_str()) + (rhs ? rhs : ""));
}

struct FakeSerial {
    std::string output;

    template <typename T>
    void println(const T& value) {
        output += String(value).c_str();
        output += "\n";
    }

    template <typename T>
    void print(const T& value) {
        output += String(value).c_str();
    }

    size_t write(const char* data, size_t n) {
        output.append(data, n);
        return n;
    }

    void clearOutput() { output.clear(); }
};

struct FakeHardwareSerial : FakeSerial {
    unsigned long baudRate = 0;
    unsigned long timeoutMs = 0;
    std::string input;

    void begin(unsigned long baud) { baudRate = baud; }
    void setTimeout(unsigned long timeout) { timeoutMs = timeout; }
    int available() const { return static_cast<int>(input.size()); }

    String readStringUntil(char delimiter) {
        size_t pos = input.find(delimiter);

        if (pos == std::string::npos) {
            String result(input);
            input.clear();
            return result;
        }

        String result(input.substr(0, pos));
        input.erase(0, pos + 1);
        return result;
    }

    void injectInput(const std::string& data) { input += data; }

    void reset() {
        output.clear();
        input.clear();
        baudRate = 0;
        timeoutMs = 0;
    }
};

inline FakeSerial Serial;
inline FakeSerial Serial2;
inline FakeHardwareSerial Serial1;

extern unsigned long fakeMillis;
extern unsigned long totalDelayMs;
extern bool resetRequested;

inline unsigned long& fakeTime = fakeMillis;

inline unsigned long millis() {
    return fakeMillis;
}

inline void delay(unsigned long ms) {
    fakeMillis += ms;
    totalDelayMs += ms;
}

inline void NVIC_SystemReset() {
    resetRequested = true;
}

#ifndef A0
#define A0 0
#endif

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1

inline int pins[20] = {};
inline int mockPinValues[32] = {};
inline int mockPinModes[32] = {};

inline void pinMode(int pin, int mode) {
    if (pin >= 0 && pin < 32) {
        mockPinModes[pin] = mode;
    }
}

inline void digitalWrite(int pin, int value) {
    if (pin >= 0 && pin < 32) {
        pins[pin] = value;
        mockPinValues[pin] = value;
    }
}

inline int digitalRead(int pin) {
    if (pin >= 0 && pin < 32) return pins[pin];
    return LOW;
}

inline void resetMockPins() {
    for (int i = 0; i < 32; i++) {
        pins[i] = LOW;
        mockPinValues[i] = LOW;
        mockPinModes[i] = 0;
    }
}

inline int mockAnalogReadValue = 2048;
inline int analogReadCallCount = 0;
inline int mockAnalogReadResolution = 10;
inline unsigned long totalDelayMicroseconds = 0;

inline int analogRead(uint8_t) {
    analogReadCallCount++;
    return mockAnalogReadValue;
}

inline void analogReadResolution(int bits) {
    mockAnalogReadResolution = bits;
}

inline void delayMicroseconds(unsigned int us) {
    totalDelayMicroseconds += us;
}

inline void noInterrupts() {}
inline void interrupts() {}

template <typename T>
inline T constrain(T value, T low, T high) {
    return value < low ? low : (value > high ? high : value);
}

#endif
