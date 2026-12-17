#pragma once
#if defined(AB_EXPANSIONCONTROLLER)

#include <PCF8574.h>

class ExpansionHandler {
 public:
  virtual void onExpansionButtonPress(uint8_t address, uint8_t pin) = 0;
  virtual void onExpansionButtonLongPressed(uint8_t address, uint8_t pin) = 0;
};

class ExpansionController {
 public:
  ExpansionController(uint8_t deviceAddress);

  void showLed(uint8_t pin, bool on);
  void toggleLed(uint8_t pin);
  void registerButton(uint8_t pin);
  uint8_t getAddress();

  static void setup(ExpansionHandler* handler = nullptr, uint8_t irq = 0xFF);
  static void loop();

 private:
  PCF8574 pcf8574;

  uint8_t buttonPins;
  void initButtonPin(uint8_t pin);

  uint8_t lastButtonState;
  unsigned long pressStartTime[8];
  bool longPressTriggered[8];

  void clearInterrupt();

  void internalSetup();
  void internalLoop(bool read);

  static size_t countInstances;
  static ExpansionController* instances[6];
  static ExpansionHandler* handler;
};

#endif
