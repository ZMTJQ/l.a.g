#pragma once

class SoftwareSerial {
public:
    int rxPin;
    int txPin;

    inline static bool beginCalled = false;
    inline static unsigned long baudRate = 0;

    SoftwareSerial(int rx, int tx)
        : rxPin(rx), txPin(tx) {}

    void begin(unsigned long baud) {
        beginCalled = true;
        baudRate = baud;
    }
};