#pragma once

#include <expansion/expansioncontroller.h>
#include <modules/coreclient.h>
#include <modules/gadget.h>
#include <nfc/nfccontroller.h>

#include "rfidmap.h"
#include "inputcontroller.h"

class GridGadget : public GadgetBase, public CoreStatusHandler {
 public:
  GridGadget();

  void setup();
  void loop();

  void handleCoreStatus(CoreStatus status) override;

 private:
  ActivityCoreClient core;
  RfidMap rfidMap;
  NfcController nfc;

  char currentRfid[RFID_BUFFER_SIZE];
  void setCurrentRfid(const char* rfid);

  ExpansionController colIndicators;
  ExpansionController rowIndicators;
  InputController inputController;

  void handleInput(Input input);
  void changeCol(bool next);
  void changeRow(bool next);

  int selectedCol;
  int selectedRow;

  void clearCol();
  void clearRow();
  void clearBoth();

  bool isColSelected();
  bool isRowSelected();
  bool areBothSelected();

  void executeAction();
  void startChallenge();
};
