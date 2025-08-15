#pragma once
#include <Arduino.h>

void uiInit();
void uiRender(float freqRoot, int midiNote, const char* noteName, int octave,
              bool pressedThird, bool pressedFifth, bool pressedThirdMin);
