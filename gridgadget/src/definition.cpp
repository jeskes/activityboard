#include "definition.h"

static char pathBuffer[PATH_BUFFER_SIZE];

Definition::Definition(ActivityCoreClient& core)
    : core(core) {
}

void Definition::setup() {
  DataStream stream = core.readData("grids.json");
  DeserializationError error = deserializeJson(json, stream);
  if (error) {
    LOG("cannot load grids.json: error=%s", error.c_str());
    return;
  }
  stream.close();

  LOG("grid definitions loaded");
#if defined(AB_DEBUG) || defined(DEBUG)
  Serial.println();
  serializeJsonPretty(json, Serial);
  Serial.println();
#endif

  for (JsonPair kv : json.as<JsonObject>()) {
    RfidId rfid = kv.key().c_str();
    GridDef& def = gridDefs[rfid];
    def.json = kv.value();
    strcpy(def.rfid, rfid);
    def.folder = def.json["folder"].as<uint8_t>();
    def.cols = def.json["cols"].as<uint8_t>();
    def.rows = def.json["rows"].as<uint8_t>();
  }
}

const GridDef* Definition::getGridDef(RfidId rfid) {
  for (const auto& entry : gridDefs) {
    if (!strcmp(entry.second.rfid, rfid)) {
      LOG("grid-def found: rfid=%s, folder=%d, cols=%d, rows=%d", rfid, entry.second.folder, entry.second.cols, entry.second.rows);
      return &entry.second;
    }
  }

  LOG("grid-def not found: rfid=%s", rfid);
  return nullptr;
}

const char* GridDef::getTrackPath(uint8_t row, uint8_t col) const {
  JsonArray mapping = json["mapping"].as<JsonArray>();
  if (mapping.isNull()) {
    sprintf(pathBuffer, "/%d/%01d%01d", folder, row, col);
  }
  else {
    sprintf(pathBuffer, "/%d/%s", folder, mapping[row].as<JsonArray>()[col].as<TrackPath>());
  }
  return pathBuffer;
}

const char* GridDef::getStartupTrack() const {
  sprintf(pathBuffer, "/%d/startup", folder);
  return pathBuffer;
}

const char* GridDef::getChallengeStartTrack() const {
  sprintf(pathBuffer, "/%d/challenge", folder);
  return pathBuffer;
}

const char* GridDef::getChallengeSuccessTrack() const {
  return "challenge-success";
}

const char* GridDef::getChallengeFailTrack() const {
  return "challenge-fail";
}
