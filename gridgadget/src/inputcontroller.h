#pragma once
#include <base/base.h>
#include <expansion/expansioncontroller.h>
#include <numpad/numpad.h>

class InputController : public ExpansionHandler {
 public:
  InputController(ExpansionController& colExpansion);

  void setup();

  Input get();

  void onExpansionButtonPress(uint8_t address, uint8_t pin) override;
  void onExpansionButtonLongPressed(uint8_t address, uint8_t pin) override;

 private:
  Input button;
  ActivityNumpadClient numpad;
  ExpansionController& colExpansion;
};