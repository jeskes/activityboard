#include "gridgadget.h"

#include "const.h"

GridGadget::GridGadget()
    : core(GRIDGADGET_ID),
      rfidMap(core),
      nfc(RC522_SS, RC522_RST),
      currentRfid{0},
      colIndicators(COL_INDICATORS_ID),
      rowIndicators(ROW_INDICATORS_ID),
      inputController(colIndicators),
      selectedCol(-1),
      selectedRow(-1) {
}

void GridGadget::setup() {
  GadgetBase::setup(0xFF, I2C_SDA, I2C_SCL);

  SPI.begin(RC522_SCK, RC522_MISO, RC522_MOSI, RC522_SS);

  bool success = true;
  success &= nfc.setup();

  // SPI.begin(RC522_SCK, RC522_MISO, RC522_MOSI, RC522_SS);

  core.setup(CORE_STATUS_IRQ);

  core.init(STARTUP_IMAGE);
  core.playTrack(STARTUP_TRACK);
  core.setStatusHandler(this);

  rfidMap.setup();
  setCurrentRfid("rfidid");

  ExpansionController::setup();
  inputController.setup();

  LOG("Grid Gadget started: success=%d", success);
}

void GridGadget::loop() {
  GadgetBase::loop();
  core.loop();
  ExpansionController::loop();

  RfidId rfid = nfc.loop();
  if (rfid) {
    LOG("rfid...: %s", rfid);
  }

  Input input = inputController.get();
  if (input != StdInput::NONE) {
    handleInput(input);
  }
}

void GridGadget::setCurrentRfid(const char* rfid) {
  strcpy(currentRfid, rfid);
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
      if (areBothSelected()) {
        executeAction();
      }
      break;
    case GridGadgetInput::START_CHALLENGE:
      startChallenge();
      break;
    default:
      break;
  }
}

void GridGadget::changeCol(bool next) {
  clearCol();
  if (selectedCol < 0) {
    selectedCol = 0;
  }
  else {
    selectedCol = (selectedCol + (next ? 1 : -1) + GRID_COLS) % GRID_COLS;
  }
  LOG("selected col: %d", selectedCol);
  colIndicators.showLed(selectedCol, true);
}

void GridGadget::changeRow(bool next) {
  clearRow();
  if (selectedRow < 0) {
    selectedRow = 0;
  }
  else {
    selectedRow = (selectedRow + (next ? 1 : -1) + GRID_ROWS) % GRID_ROWS;
  }
  LOG("selected row: %d", selectedRow);
  rowIndicators.showLed(selectedRow, true);
}

void GridGadget::clearCol() {
  for (size_t idx = 0; idx < GRID_COLS; idx++) {
    colIndicators.showLed(idx, false);
  }
}

void GridGadget::clearRow() {
  for (size_t idx = 0; idx < GRID_ROWS; idx++) {
    rowIndicators.showLed(idx, false);
  }
}

void GridGadget::clearBoth() {
  clearCol();
  clearRow();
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
  const char* folder = rfidMap.getFolder(currentRfid);
  if (folder) {
    char path[PATH_BUFFER_SIZE];
    sprintf(path, "/%s/%01d%01d", folder, selectedRow, selectedCol);
    core.playTrack(path);
  }
}

void GridGadget::startChallenge() {
  LOG("start challenge");
}

void GridGadget::handleCoreStatus(CoreStatus coreStatus) {
  if (coreStatus.webState.active) {
    if (coreStatus.webState.input) {
      // handleInput(coreStatus.webState.input);
    }
  }
}
