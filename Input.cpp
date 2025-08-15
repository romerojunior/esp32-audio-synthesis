#include "Input.h"

void initButtons() {
  pinMode(BTN_THIRD, INPUT_PULLUP);
  pinMode(BTN_FIFTH, INPUT_PULLUP);
  pinMode(BTN_THIRD_MIN, INPUT_PULLUP);
}

void readButtons(bool& pressedThird, bool& pressedFifth, bool& pressedThirdMin) {
  // Active LOW due to pull-ups
  pressedThird = (digitalRead(BTN_THIRD) == LOW);
  pressedFifth = (digitalRead(BTN_FIFTH) == LOW);
  pressedThirdMin = (digitalRead(BTN_THIRD_MIN) == LOW);
}
