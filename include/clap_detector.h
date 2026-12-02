#ifndef CLAP_DETECTOR_H
#define CLAP_DETECTOR_H

#include <Arduino.h>

bool clapInit(uint16_t threshold = 300);

void clapEnable();
void clapDisable();

void clapUpdate();

bool clapDetected();

void clapClearFlag();


void clapSetThreshold(uint16_t threshold);

uint16_t clapGetPeakLevel();

#endif