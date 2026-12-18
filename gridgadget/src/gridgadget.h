#pragma once

#include <expansion/expansioncontroller.h>
#include <modules/coreclient.h>
#include <modules/gadget.h>
#include <nfc/nfccontroller.h>

#include "rfidmap.h"
#include "inputcontroller.h"
#include "const.h"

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

  PlayingState state;
  void enterState(PlayingState state);
  
  GridDef gridDef;
  int selectedRow;
  int selectedCol;

  unsigned long challengeStarted;
  bool challengeBlinkOn;
  unsigned long challengeBlinked;
  int challengedRow;
  int challengedCol;


  void initGrid( const char* rfid);
  void handleInput(Input input);
  void changeCol(bool next);
  void changeRow(bool next);

  void indicateSelection();
  void indicateChallenge();

  bool isColSelected();
  bool isRowSelected();
  bool areBothSelected();

  void executeAction();
  void startChallenge();

  void playGridStartupTrack();
  void playChallengeStartTrack();
  void playChallengeFailTrack();
  void playChallengeSuccessTrack();
  void playGridCellTrack(uint8_t row, uint8_t col);
};
