#include "inputcontroller.h"

#include "const.h"

InputController::InputController(ExpansionController& colExpansion)
    : button(StdInput::NONE),
      colExpansion(colExpansion) {
}

void InputController::setup() {
  numpad.setup();
  ExpansionController::setup(this, BUTTONS_IRQ);
  colExpansion.registerButton(ENTER_BUTTON_PIN);
  colExpansion.registerButton(CHALLENGE_BUTTON_PIN);
}

Input InputController::get() {
  if (button != StdInput::NONE) {
    Input in = button;
	button = StdInput::NONE;
    return in;
  }

  char ch = numpad.getChar();
  switch (ch) {
    case 'A':
      return GridGadgetInput::ENTER_SELECTION;
    case 'D':
      return GridGadgetInput::START_CHALLENGE;
    default:
      break;
  }

  int num = ch - (int)'0';
  switch (num) {
    case 2:
      return GridGadgetInput::PREV_ROW;
    case 4:
      return GridGadgetInput::PREV_COL;
    case 6:
      return GridGadgetInput::NEXT_COL;
    case 8:
      return GridGadgetInput::NEXT_ROW;
    default:
      break;
  }

  return StdInput::NONE;
}

void InputController::onExpansionButtonPress(uint8_t address, uint8_t pin) {
  LOG("button pressed: %d", pin);
  if (address == colExpansion.getAddress()) {
    switch (pin) {
      case ENTER_BUTTON_PIN:
        button = GridGadgetInput::ENTER_SELECTION;
        break;
      case CHALLENGE_BUTTON_PIN:
        button = GridGadgetInput::START_CHALLENGE;
        break;
      default:
        break;
    }
  }
}

void InputController::onExpansionButtonLongPressed(uint8_t address, uint8_t pin) {
  onExpansionButtonPress(address, pin);
}
