#pragma once

#include <modules/coreclient.h>

struct RfidEntry {
  char rfid[RFID_BUFFER_SIZE] = {0};
  char folder[3] = {0};
};

class RfidMap {
 public:
  RfidMap(ActivityCoreClient& core);
  void setup();

  const char* getFolder(const char* rfid);

 private:
  ActivityCoreClient& core;
  RfidEntry entries[5];

  void addEntry(const char* rfid, const char* folder);
};
