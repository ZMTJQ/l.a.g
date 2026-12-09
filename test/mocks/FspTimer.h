
#pragma once

#include <cstdint>

#define TIMER_MODE_PERIODIC 0

struct timer_callback_args_t {};

using timer_callback_t = void (*)(timer_callback_args_t*);

class FspTimer {
public:
    inline static bool timerAvailable = true;
    inline static bool beginCalled = false;
    inline static bool setupCalled = false;
    inline static bool openCalled = false;
    inline static bool startCalled = false;

    inline static timer_callback_t callback = nullptr;

    static int8_t get_available_timer(uint8_t& timerType) {
        timerType = 0;
        return timerAvailable ? 0 : -1;
    }

    bool begin(
        int,
        uint8_t,
        int8_t,
        float,
        float,
        timer_callback_t cb
    ) {
        beginCalled = true;
        callback = cb;
        return true;
    }

    bool setup_overflow_irq() {
        setupCalled = true;
        return true;
    }

    bool open() {
        openCalled = true;
        return true;
    }

    bool start() {
        startCalled = true;
        return true;
    }

    static void trigger() {
        if (callback) {
            timer_callback_args_t args{};
            callback(&args);
        }
    }
};
