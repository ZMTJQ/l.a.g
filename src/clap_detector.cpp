
#include "clap_detector.h"
#include <FspTimer.h>

static const int MIC_PIN = A0;
static const float SAMPLE_RATE = 2000.0f;
static const unsigned long REFRACTORY_MS = 150;


static FspTimer sampleTimer;

static volatile long baseAcc = 0;
static volatile int peakLevel = 0;

static volatile int clapThreshold = 300;
static volatile unsigned long lastClapMs = 0;

static volatile uint8_t pendingClaps = 0;


static uint8_t readyClaps = 0;
static volatile bool detectionEnabled = false;



static void sampleISR(timer_callback_args_t *args) {

    int x = analogRead(MIC_PIN);

    int baseline = baseAcc >> 6;
    baseAcc += x - baseline;

    
    int level = abs(x - baseline);  // Absolute deviation from baseline

    if (level > peakLevel) {
        peakLevel = level;
    }
    if (!detectionEnabled) {
        return;
    }

    unsigned long now = millis();

    if (level > clapThreshold &&
        now - lastClapMs > REFRACTORY_MS) {
        if (pendingClaps < 255) {
            pendingClaps++;
        }

        lastClapMs = now;
    }
}



bool clapInit(uint16_t threshold) {

    pinMode(MIC_PIN, INPUT);

    analogReadResolution(12);

    clapThreshold = threshold;
    long sum = 0;

    for (int i = 0; i < 64; i++) {
        sum += analogRead(MIC_PIN);
        delayMicroseconds(500);
    }

    baseAcc = (sum / 64) << 6;

    uint8_t timerType;

    int8_t channel =
        FspTimer::get_available_timer(timerType);

    if (channel < 0) {
        return false;
    }

    sampleTimer.begin(
        TIMER_MODE_PERIODIC,
        timerType,
        channel,
        SAMPLE_RATE,
        0.0f,
        sampleISR
    );

    sampleTimer.setup_overflow_irq();
    sampleTimer.open();
    sampleTimer.start();

    detectionEnabled = false;

    return true;
}


void clapEnable() {

    unsigned long now = millis();

    noInterrupts();

    detectionEnabled = true;

    pendingClaps = 0;
    lastClapMs = now - REFRACTORY_MS - 1;

    interrupts();

    readyClaps = 0;
}


void clapDisable() {

    noInterrupts();

    detectionEnabled = false;
    pendingClaps = 0;

    interrupts();

    readyClaps = 0;
}


void clapUpdate() {

    // Safely transfer events from ISR to main loop
    noInterrupts();

    uint8_t newClaps = pendingClaps;
    pendingClaps = 0;

    interrupts();

    // Preserve events until the main loop processes them
    if (newClaps > 255 - readyClaps) {
        readyClaps = 255;
    } else {
        readyClaps += newClaps;
    }
}


bool clapDetected() {
    return readyClaps > 0;
}


void clapClearFlag() {

    if (readyClaps > 0) {
        readyClaps--;
    }
}


void clapSetThreshold(uint16_t threshold) {

    noInterrupts();

    clapThreshold = threshold;

    interrupts();
}


uint16_t clapGetPeakLevel() {

    noInterrupts();

    int peak = peakLevel;
    peakLevel = 0;

    interrupts();

    return (uint16_t)peak;
}
