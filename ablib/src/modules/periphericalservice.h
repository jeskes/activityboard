#pragma once

#include "requestqueue.h"

class BaseStatus;

class PeriphericalService : public BaseRequestHandler {
 public:
  PeriphericalService();

  virtual void setup(ModuleId module, uint8_t sda = WIRE_SDA, uint8_t scl = WIRE_SCL);
  virtual void loop();

  virtual void processRequest(BaseRequest* request) = 0;

  static bool writeStatus(BaseStatus* status, uint8_t length);
};
