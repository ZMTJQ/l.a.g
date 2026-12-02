#include "led.h"
#include "ArduinoGraphics.h"
#include "Arduino_LED_Matrix.h"

// static makes LED matrix a private hardware object
// we like this bc it "modularizes" logic such that
// main doesn't actually handle the matrix, it just
// calls the functions below (which are pretty simple)
static ArduinoLEDMatrix matrix;

void initLED()
{
    matrix.begin();
    matrix.clear();
}

void displayInitials(const char *initials)
{

    matrix.clear();

    matrix.beginDraw();
    matrix.stroke(0xFFFFFFFF);
    matrix.textFont(Font_5x7);

    matrix.beginText(0, 1, 0xFFFFFF);
    matrix.print(initials);
    matrix.endText();

    matrix.endDraw();
}

void clearLED()
{
    matrix.clear();
}