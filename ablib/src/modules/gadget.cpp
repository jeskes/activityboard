#include "gadget.h"

void GadgetBase::setup(uint8_t led, uint8_t sda, uint8_t scl) {
  if (led) {
    pinMode(led, OUTPUT);
    activityControls.blink(led, GADGET_INDICATE_STARTUP_CYCLES, GADGET_INDICATE_STARTUP_BLINKRATE);
    activityControls.blink(led, 1, GADGET_INDICATE_STARTUP_CYCLES * GADGET_INDICATE_STARTUP_BLINKRATE);
  }
  else if (led != 0xFF) {
    delay(GADGET_STARTUP_DELAY);
  }
  activityBoard.setupMaster(sda, scl);
  LOG("gadget setup done.");
}

void GadgetBase::loop() {
  scheduler.execute();
}
