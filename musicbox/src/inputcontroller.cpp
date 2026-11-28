#include "inputcontroller.h"

#include "const.h"

void InputController::setup() {
  startButton.setup(START_BUTTON);
  repeatButton.setup(REPEAT_BUTTON);
  nextButton.setup(NEXT_BUTTON);
  stopButton.setup(STOP_BUTTON);
  numpad.setup();
}

Input InputController::get() {
  startButton.update();
  if (startButton.pressed()) {
    return StdInput::START;
  }
  if (startButton.longPress()) {
    return MusicgadgetInput::START_AUTOPLAY;
  }
  if (startButton.doubleClick()) {
    return MusicgadgetInput::START_FAST_AUTOPLAY;
  }

  repeatButton.update();
  if (repeatButton.pressed()) {
    return StdInput::REPEAT;
  }

  nextButton.update();
  if (nextButton.pressed()) {
    return StdInput::NEXT;
  }

  stopButton.update();
  if (stopButton.pressed()) {
    return StdInput::STOP;
  }

  char ch = numpad.getChar();
  switch (ch) {
    case 'A':
      return StdInput::START;
    case 'B':
      return StdInput::REPEAT;
    case 'C':
      return StdInput::NEXT;
    case 'D':
      return StdInput::STOP;
    default:
      break;
  }

  int num = ch - (int)'0';
  if (num > 0 && num <= 9) {
    return (Input)num;
  }
  if (num == 0) {
    return 10;
  }

  return StdInput::NONE;
}
