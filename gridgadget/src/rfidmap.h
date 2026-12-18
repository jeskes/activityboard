#pragma once
#include <ArduinoJson.h>
#include <modules/coreclient.h>

struct GridDef {
  char rfid[RFID_BUFFER_SIZE];
  uint8_t folder = 0;
  uint8_t rows = 0;
  uint8_t cols = 0;

  bool isValid() {
    return folder && folder && rows && cols;
  }
};

class RfidMap {
 public:
  RfidMap(ActivityCoreClient& core);
  void setup();

  GridDef getGridDef(RfidId rfid);

 private:
  JsonDocument document;
  ActivityCoreClient& core;
};
