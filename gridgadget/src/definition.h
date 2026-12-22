#pragma once
#include <ArduinoJson.h>
#include <modules/coreclient.h>

#include <map>

class GridDef {
 public:
  char rfid[RFID_BUFFER_SIZE];
  uint8_t folder = 0;
  uint8_t rows = 0;
  uint8_t cols = 0;

  const char* getTrackPath(uint8_t row, uint8_t col) const;
  const char* getStartupTrack() const;
  const char* getChallengeStartTrack() const;
  const char* getChallengeSuccessTrack() const;
  const char* getChallengeFailTrack() const;

 private:
  JsonObject json;

  friend class Definition;
};

class Definition {
 public:
  Definition(ActivityCoreClient& core);
  void setup();

  const GridDef* getGridDef(RfidId rfid);

 private:
  JsonDocument json;
  ActivityCoreClient& core;

  std::map<String, GridDef> gridDefs;
};
