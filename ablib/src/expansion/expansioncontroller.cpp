#if defined(AB_EXPANSIONCONTROLLER)

#include "expansioncontroller.h"

#include <base/base.h>

static volatile bool interrupted = false;

static void IRAM_ATTR isr() {
  interrupted = true;
}

static uint8_t irqPin = 0xFF;

size_t ExpansionController::countInstances = 0;
ExpansionController* ExpansionController::instances[] = {nullptr};
ExpansionHandler* ExpansionController::handler = nullptr;

ExpansionController::ExpansionController(uint8_t address)
    : pcf8574(address, &Wire),
      buttonPins{0},
      pressStartTime{0},
      longPressTriggered{false} {
  instances[countInstances++] = this;
}

void ExpansionController::setup(ExpansionHandler* handler, uint8_t irq) {
  if (irq != 0xFF) {
    pinMode(irq, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(irq), isr, FALLING);
  }
  irqPin = irq;

  ExpansionController::handler = handler;

  for (size_t idx = 0; idx < countInstances; idx++) {
    instances[idx]->internalSetup();
  }
}

void ExpansionController::loop() {
  bool wasInterrupted = interrupted;
  if (wasInterrupted) {
    interrupted = false;
  }

  if (wasInterrupted || (irqPin != 0xFF && digitalRead(irqPin) == LOW)) {
    for (size_t idx = 0; idx < countInstances; idx++) {
      instances[idx]->internalLoop(true);
    }
  }
  else {
    for (size_t idx = 0; idx < countInstances; idx++) {
      instances[idx]->internalLoop(false);
    }
  }
}

void ExpansionController::internalSetup() {
  pcf8574.begin(0xFF);
  lastButtonState = 0xFF;

  uint8_t state = pcf8574.read8(); /* initial read clears interrupt */
  LOG("expansion controller initialized: address=0x%02X, connected=%d, state=0x%02X", pcf8574.getAddress(), pcf8574.isConnected(), state);
}

void ExpansionController::internalLoop(bool read) {
  unsigned long now = millis();
  uint8_t buttonState = lastButtonState;

  if (read && buttonPins != 0) {
    buttonState = pcf8574.read8();
    // LOG("button state: address=0x%02X, 0x%02X", pcf8574.getAddress(), buttonState);
  }

  for (uint8_t pin = 0; pin < 8; pin++) {
    if (!(buttonPins & (1 << pin))) {
      continue; /* skip non-button pins */
    }

    bool isPressed = !(buttonState & (1 << pin));
    bool wasPressed = !(lastButtonState & (1 << pin));

    if (isPressed && !wasPressed) {
      if (now - pressStartTime[pin] > DEBOUNCE_DELAY) {
        pressStartTime[pin] = now;
        longPressTriggered[pin] = false;
      }
    }
    else if (isPressed && wasPressed) {
      if (handler && !longPressTriggered[pin]) {
        if (now - pressStartTime[pin] >= LONGPRESS_DELAY) {
          longPressTriggered[pin] = true;
          handler->onExpansionButtonLongPressed(pcf8574.getAddress(), pin);
        }
      }
    }
    else if (!isPressed && wasPressed) {
      if (!longPressTriggered[pin] && handler) {
        if (now - pressStartTime[pin] >= DEBOUNCE_DELAY) {
          handler->onExpansionButtonPress(pcf8574.getAddress(), pin);
        }
      }
    }
  }

  lastButtonState = buttonState;
}

uint8_t ExpansionController::getAddress() {
  return pcf8574.getAddress();
}

void ExpansionController::showLed(uint8_t pin, bool on) {
  if (buttonPins & (1 << pin)) {
    LOG("cannot switch led on button pin");
    return;
  }
  // inverted : HIGH = off, LOW = on)
  LOG("show LED: pin=%d, on=%d", on)
  pcf8574.write(pin, on ? LOW : HIGH);
}

void ExpansionController::toggleLed(uint8_t pin) {
  if (buttonPins & (1 << pin)) {
    LOG("cannot switch led on button pin");
    return;
  }
  pcf8574.toggle(pin);
}

void ExpansionController::initButtonPin(uint8_t pin) {
  buttonPins |= (1 << pin);
  pcf8574.write(pin, HIGH);
  clearInterrupt();
}

void ExpansionController::registerButton(uint8_t pin) {
  initButtonPin(pin);
}

void ExpansionController::clearInterrupt() {
  pcf8574.read8(); /* clears interrupt */
}

#endif