#ifndef LED_H
#define LED_H

#include <Arduino.h>

// init led matrix
void initLED();

// display user initials on matrix
void displayInitials(const char *initials);

// clear matrix
void clearLED();

#endif