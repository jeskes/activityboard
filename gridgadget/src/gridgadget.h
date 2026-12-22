#pragma once

#include <expansion/expansioncontroller.h>
#include <modules/coreclient.h>
#include <modules/gadget.h>
#include <nfc/nfccontroller.h>

#include "const.h"
#include "definition.h"
#include "inputcontroller.h"

class GridGadget : public GadgetBase, public CoreStatusHandler {
 public:
  GridGadget();

  void setup();
  void loop();

  void handleCoreStatus(CoreStatus status) override;

  enum class State {
    EXPLORE,
    CHALLENGE_STARTING,
    CHALLENGE_STARTED,
  };

 private:
  ActivityCoreClient core;
  Definition definition;
  NfcController nfc;

  ExpansionController colIndicators;
  ExpansionController rowIndicators;
  InputController inputController;

  State state;
  void enterState(State state);

  const GridDef* gridDef;
  int selectedRow;
  int selectedCol;

  bool numberInputIsRow;
  unsigned long challengeStarted;
  bool challengeBlinkOn;
  unsigned long challengeBlinked;
  int challengedRow;
  int challengedCol;

  void initGrid(RfidId rfid);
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
  void pickChallengedCell();
  
  void playGridStartupTrack();
  void playChallengeStartTrack();
  void playChallengeFailTrack();
  void playChallengeSuccessTrack();
  void playGridCellTrack(uint8_t row, uint8_t col);
};
