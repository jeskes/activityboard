#pragma once
#include <TaskSchedulerDeclarations.h>

#include "../base/base.h"

class GadgetBase {
 public:
  Scheduler scheduler;
  virtual void setup(uint8_t led, uint8_t sda = WIRE_SDA, uint8_t scl = WIRE_SCL);
  virtual void loop();
};
