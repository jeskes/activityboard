#include "rfidmap.h"

#include <ini/iniparser.h>

RfidMap::RfidMap(ActivityCoreClient& core)
    : core(core) {
}

void RfidMap::setup() {
  DataStream stream = core.readData("config.ini");
  char buffer[PRINT_BUFFER_SIZE];
  IniParser parser(buffer, sizeof(buffer));
  parser.parseStream(this, stream, [](void* context, const char* section, const char* key, const char* value) { ((RfidMap*)context)->addEntry(key, value); });

  stream.close();
}

void RfidMap::addEntry(const char* rfid, const char* folder) {
  for (size_t idx = 0; idx < sizeof(entries) / sizeof(RfidEntry); idx++) {
    if (!*entries[idx].rfid) {
      strcpy(entries[idx].rfid, rfid);
      strcpy(entries[idx].folder, folder);
      break;
    }
  }
}

const char* RfidMap::getFolder(const char* rfid) {
  for (size_t idx = 0; idx < sizeof(entries) / sizeof(RfidEntry); idx++) {
    if (strcmp(entries[idx].rfid, rfid) == 0) {
      return entries[idx].folder;
    }
  }
  return nullptr;
}
