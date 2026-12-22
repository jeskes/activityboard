#include "inputcontroller.h"

#include "const.h"

InputController::InputController(ExpansionController& colExpansion)
    : colExpansion(colExpansion),
      pendingInput(StdInput::NONE),
      lastJoystickMove(0) {
}

void InputController::setup() {
  numpad.setup();
  ExpansionController::setup(this, BUTTONS_IRQ);
  colExpansion.registerButton(ENTER_BUTTON_PIN);
  colExpansion.registerButton(CHALLENGE_BUTTON_PIN);
}

Input InputController::get() {
  updateJoystick();

  if (pendingInput != StdInput::NONE) {
    Input in = pendingInput;
    pendingInput = StdInput::NONE;
    return in;
  }

  char ch = numpad.getChar();
  switch (ch) {
    case 'A':
      return GridGadgetInput::ENTER_SELECTION;
    case 'B':
      return GridGadgetInput::START_CHALLENGE;
    case 'C':
      return GridGadgetInput::PREV_ROW;
    case 'D':
      return GridGadgetInput::NEXT_ROW;
    case '*':
      return GridGadgetInput::PREV_COL;
    case '#':
      return GridGadgetInput::NEXT_COL;
    default:
      break;
  }

  int num = ch - (int)'0';
  if( num >= 1 && num <= 9) {
	return num;
  }

  return StdInput::NONE;
}

void InputController::onExpansionButtonPress(uint8_t address, uint8_t pin) {
  LOG("button pressed: %d", pin);
  if (address == colExpansion.getAddress()) {
    switch (pin) {
      case ENTER_BUTTON_PIN:
        pendingInput = GridGadgetInput::ENTER_SELECTION;
        break;
      case CHALLENGE_BUTTON_PIN:
        pendingInput = GridGadgetInput::START_CHALLENGE;
        break;
      default:
        break;
    }
  }
}

void InputController::onExpansionButtonLongPressed(uint8_t address, uint8_t pin) {
  LOG("button long press: %d", pin);
  if (address == colExpansion.getAddress()) {
    switch (pin) {
      case ENTER_BUTTON_PIN:
        pendingInput = GridGadgetInput::ENTER_SELECTION;
        break;
      case CHALLENGE_BUTTON_PIN:
        pendingInput = GridGadgetInput::END_CHALLENGE;
        break;
      default:
        break;
    }
  }
}

void InputController::updateJoystick() {
  int rawX = analogRead(JOYSTICK_X);
  int rawY = analogRead(JOYSTICK_Y);

  int8_t dirX = 0;
  int8_t dirY = 0;

  if (rawX < 800) {
    dirX = -1;  // links
  }
  else if (rawX > 3200) {
    dirX = 1;  // rechts
  }

  if (rawY < 800) {
    dirY = -1;  // oben
  }
  else if (rawY > 3200) {
    dirY = 1;  // unten
  }

  if (dirX == 0 && dirY == 0) {
    lastJoystickMove = 0;
    return;
  }

  unsigned long now = millis();
  if (lastJoystickMove == 0 || (now - lastJoystickMove >= 500)) {
    lastJoystickMove = now;
    /* optionally 'push' both inputs and use a peningInput buffer... */
    if (dirX != 0) {
      pendingInput = dirX > 0 ? GridGadgetInput::NEXT_COL : GridGadgetInput::PREV_COL;
    }
    else if (dirY != 0) {
      pendingInput = dirY > 0 ? GridGadgetInput::NEXT_ROW : GridGadgetInput::PREV_ROW;
      ;
    }
  }
}
