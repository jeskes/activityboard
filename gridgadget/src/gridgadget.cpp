#include "gridgadget.h"

using GridLightsDef = uint8_t[];

GridLightsDef lights2Rows = {1, 3};
GridLightsDef lights3Rows = {0, 2, 4};
GridLightsDef lights5Rows = {0, 1, 2, 3, 4};
GridLightsDef* lightsRows[] = {nullptr, nullptr, &lights2Rows, &lights3Rows, nullptr, &lights5Rows};

GridLightsDef lights2Cols = {1, 4};
GridLightsDef lights3Cols = {0, 2, 4};
GridLightsDef lights6Cols = {0, 1, 2, 3, 4, 5};
GridLightsDef* lightsCols[] = {nullptr, nullptr, &lights2Cols, &lights3Cols, nullptr, nullptr, &lights6Cols};

GridGadget::GridGadget()
    : core(GRIDGADGET_ID),
      rfidMap(core),
      nfc(RC522_SS, RC522_RST),
      colIndicators(COL_INDICATORS_ID),
      rowIndicators(ROW_INDICATORS_ID),
      inputController(colIndicators),
      state(State::EXPLORE),
      selectedRow(-1),
      selectedCol(-1),
      numberInputIsRow(true),
      challengeStarted(0),
      challengeBlinkOn(false),
      challengeBlinked(0),
      challengedRow(-1),
      challengedCol(-1) {
}

void GridGadget::setup() {
  GadgetBase::setup(0xFF, I2C_SDA, I2C_SCL);

  SPI.begin(RC522_SCK, RC522_MISO, RC522_MOSI, RC522_SS);

  bool success = true;
  success &= nfc.setup();

  core.setup(CORE_STATUS_IRQ);

  core.init(STARTUP_IMAGE);
  core.playTrack(STARTUP_TRACK);
  core.setStatusHandler(this);

  rfidMap.setup();

  ExpansionController::setup();
  inputController.setup();

  randomSeed(esp_random());

  LOG("Grid Gadget started: success=%d", success);
}

void GridGadget::loop() {
  GadgetBase::loop();
  core.loop();
  ExpansionController::loop();

  RfidId rfid = nfc.loop();
  if (rfid && strcmp(gridDef.rfid, rfid) != 0) {
    initGrid(rfid);
  }

  if (gridDef.isValid()) {
    Input input = inputController.get();
    if (input != StdInput::NONE) {
      handleInput(input);
    }
    if (state != State::EXPLORE) {
      if (millis() > challengeStarted + CHALLENGE_TIMEOUT) {
        enterState(State::EXPLORE);
      }
      else {
        indicateChallenge();
      }
    }
  }
}

void GridGadget::initGrid(RfidId rfid) {
  gridDef = rfidMap.getGridDef(rfid);
  playGridStartupTrack();
  enterState(State::EXPLORE);
}

void GridGadget::handleInput(Input input) {
  LOG("handle input: input=%d", input);
  switch (input) {
    case GridGadgetInput::PREV_COL:
      changeCol(false);
      break;
    case GridGadgetInput::NEXT_COL:
      changeCol(true);
      break;
    case GridGadgetInput::PREV_ROW:
      changeRow(false);
      break;
    case GridGadgetInput::NEXT_ROW:
      changeRow(true);
      break;
    case GridGadgetInput::ENTER_SELECTION:
      if (areBothSelected() && gridDef.isValid()) {
        executeAction();
      }
      break;
    case GridGadgetInput::START_CHALLENGE:
      startChallenge();
      break;
    default:
      break;
  }

  if (input >= 1 && input <= 9) {
    if (numberInputIsRow) {
      selectedRow = constrain(input - 1, 0, gridDef.rows);
    }
    else {
      selectedCol = constrain(input - 1, 0, gridDef.cols);
    }
    numberInputIsRow = !numberInputIsRow;
    indicateSelection();
  }
}

void GridGadget::changeCol(bool next) {
  if (selectedCol < 0) {
    selectedCol = 0;
  }
  else {
    selectedCol = constrain(selectedCol + (next ? 1 : -1), 0, gridDef.cols - 1);
  }
  LOG("selected col: %d", selectedCol);
  indicateSelection();
}

void GridGadget::changeRow(bool next) {
  if (selectedRow < 0) {
    selectedRow = 0;
  }
  else {
    selectedRow = constrain(selectedRow + (next ? 1 : -1), 0, gridDef.rows - 1);
  }
  LOG("selected row: %d", selectedRow);
  indicateSelection();
}

void GridGadget::indicateSelection() {
  for (size_t idx = 0; idx < GRID_COLS; idx++) {
    colIndicators.showLed(idx, false);
  }
  for (size_t idx = 0; idx < GRID_ROWS; idx++) {
    rowIndicators.showLed(idx, false);
  }
  if (gridDef.isValid()) {
    if (selectedCol >= 0) {
      GridLightsDef* lightsDef = lightsCols[gridDef.cols];
      if (lightsDef) {
        uint8_t on = (*lightsDef)[selectedCol];
        LOG("switch led on: pin=%d", on);
        colIndicators.showLed(on, true);
      }
    }
    if (selectedRow >= 0) {
      GridLightsDef* lightsDef = lightsRows[gridDef.rows];
      if (lightsDef) {
        uint8_t on = (*lightsDef)[selectedRow];
        LOG("switch led on: pin=%d", on);
        rowIndicators.showLed(on, true);
      }
    }
  }
}

void GridGadget::indicateChallenge() {
  if (state == State::EXPLORE) {
    rowIndicators.showLed(CHALLENGE_LED_PIN, false);
  }
  else {
    if (millis() > challengeBlinked + LED_BLINKING_TIMEOUT) {
      challengeBlinked = millis();
      challengeBlinkOn = !challengeBlinkOn;
      rowIndicators.showLed(CHALLENGE_LED_PIN, challengeBlinkOn);
    }
  }
}

bool GridGadget::isColSelected() {
  return selectedCol >= 0;
}

bool GridGadget::isRowSelected() {
  return selectedRow >= 0;
}

bool GridGadget::areBothSelected() {
  return isColSelected() && isRowSelected();
}

void GridGadget::executeAction() {
  LOG("execute action");
  if (state == State::EXPLORE) {
    playGridCellTrack(selectedRow, selectedCol);
  }
  else {
    if (selectedRow == challengedRow && selectedCol == challengedCol) {
      playChallengeSuccessTrack();
      enterState(State::EXPLORE);
    }
    else {
      playChallengeFailTrack();
      challengeStarted = millis();
    }
  }
}

void GridGadget::startChallenge() {
  LOG("start challenge");
  enterState(State::CHALLENGE_STARTING);
}

void GridGadget::enterState(State state) {
  this->state = state;
  switch (state) {
    case State::EXPLORE:
      selectedCol = -1;
      selectedRow = -1;
      break;
    case State::CHALLENGE_STARTING:
      selectedRow = -1;
      selectedCol = -1;
      challengeStarted = millis();
      challengeBlinked = 0;
      challengeBlinkOn = false;
      challengedRow = random(0, gridDef.rows);
      challengedCol = random(0, gridDef.cols);
      playChallengeStartTrack();
      break;
    case State::CHALLENGE_STARTED:
      challengeStarted = millis();
      playGridCellTrack(challengedRow, challengedCol);
      break;
  }
  indicateSelection();
  indicateChallenge();
  numberInputIsRow = true;
}

void GridGadget::playGridStartupTrack() {
  char path[PATH_BUFFER_SIZE];
  sprintf(path, "/%d/startup", gridDef.folder);
  core.playTrack(path, SoundControl(SoundControl::DISPLAY_INFO));
}

void GridGadget::playChallengeStartTrack() {
  char path[PATH_BUFFER_SIZE];
  sprintf(path, "/%d/challenge-start", gridDef.folder);
  core.playTrack(path);
}

void GridGadget::playChallengeFailTrack() {
  char path[PATH_BUFFER_SIZE];
  sprintf(path, "/%d/challenge-fail", gridDef.folder);
  core.playTrack(path);
}

void GridGadget::playChallengeSuccessTrack() {
  char path[PATH_BUFFER_SIZE];
  sprintf(path, "/%d/challenge-success", gridDef.folder);
  core.playTrack(path);
}

void GridGadget::playGridCellTrack(uint8_t row, uint8_t col) {
  char path[PATH_BUFFER_SIZE];
  sprintf(path, "/%d/%01d%01d", gridDef.folder, row, col);
  core.playTrack(path, SoundControl(SoundControl::DISPLAY_INFO));
}

void GridGadget::handleCoreStatus(CoreStatus coreStatus) {
  // LOG("on core status: sound=%d, interrupted=%d", coreStatus.playerState, (int)coreStatus.control.has(CoreControl::INTERRUPTED));
  if (coreStatus.webState.active) {
    if (coreStatus.webState.input) {
      // handleInput(coreStatus.webState.input);
    }
  }
  switch (state) {
    case State::CHALLENGE_STARTING:
      if (coreStatus.playerState == PlayerState::IDLE) {
        enterState(State::CHALLENGE_STARTED);
      }
      break;
    default:
      break;
  }
}
