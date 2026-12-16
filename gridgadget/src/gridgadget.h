#pragma once

#include <expansion/expansioncontroller.h>
#include <modules/coreclient.h>
#include <modules/gadget.h>
#include <nfc/nfccontroller.h>

#include "rfidmap.h"

class GridGadget : public GadgetBase, public CoreStatusHandler, public ExpansionHandler {
 public:
  GridGadget();

  void setup();
  void loop();

  void handleCoreStatus(CoreStatus status) override;
  void onExpansionButtonPress(uint8_t address, uint8_t pin) override;
  void onExpansionButtonLongPressed(uint8_t address, uint8_t pin) override;

 private:
  ActivityCoreClient core;
  RfidMap rfidMap;
  NfcController nfc;

  char currentRfid[RFID_BUFFER_SIZE];
  void setCurrentRfid(const char* rfid);

  ExpansionController colButtons;
  ExpansionController rowButtons;
  ExpansionController colIndicators;
  ExpansionController rowIndicators;

  int selectedCol;
  int selectedRow;

  void colButtonPress(uint8_t idx);
  void rowButtonPress(uint8_t idx);

  void clearCol();
  void clearRow();
  void clearBoth();

  bool colSelected();
  bool rowSelected();
  bool bothSelected();

  void executeAction();
};
