#include "rfidmap.h"

RfidMap::RfidMap(ActivityCoreClient& core)
    : core(core) {
}

void RfidMap::setup() {
  DataStream stream = core.readData("grids.json");
  DeserializationError error = deserializeJson(document, stream);
  if (error) {
    LOG("cannot load grids.json: error=%s", error.c_str());
    return;
  }
  stream.close();

  LOG("grid definitions loaded");
  Serial.println();
  serializeJsonPretty(document, Serial);
  Serial.println();
}

GridDef RfidMap::getGridDef(const char* rfid) {
  GridDef def;
  JsonObject entry = document[rfid].as<JsonObject>();
  if (!entry.isNull()) {
    strcpy(def.rfid, rfid);
    def.folder = entry["folder"].as<uint8_t>();
    def.cols = entry["cols"].as<uint8_t>();
    def.rows = entry["rows"].as<uint8_t>();
  }
  if (!def.isValid()) {
    LOG("grid-def is not valid: rfid=%s", rfid);
  }
  else {
    LOG("grid-def: rfid=%s, folder=%d, cols=%d, rows=%d", rfid, def.folder, def.cols, def.rows);
  }
  return def;
}
