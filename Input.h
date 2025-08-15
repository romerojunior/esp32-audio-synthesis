#pragma once
#include <Arduino.h>
#include "SynthConfig.h"

void initButtons();
void readButtons(bool& pressedThird, bool& pressedFifth, bool& pressedThirdMin);
