#pragma once

#include <stdint.h>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1

inline int pins[20] = {};
inline unsigned long fakeTime = 0;

inline void pinMode(int pin, int mode)
{
    // No physical hardware to configure.
}

inline void digitalWrite(int pin, int value)
{
    pins[pin] = value;
}

inline int digitalRead(int pin)
{
    return pins[pin];
}

inline unsigned long millis()
{
    return fakeTime;
}