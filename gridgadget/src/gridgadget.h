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

  ExpansionController colIndicators;
  ExpansionController rowIndicators;
  InputController inputController;

  GridDef gridDef;
  int selectedCol;
  int selectedRow;

  void initGrid( const char* rfid);
  void handleInput(Input input);
  void changeCol(bool next);
  void changeRow(bool next);

  void indicateSelection();

  bool isColSelected();
  bool isRowSelected();
  bool areBothSelected();

  void executeAction();
  void startChallenge();
};
