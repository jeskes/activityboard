#include "gridgadget.h"

#include "const.h"

GridGadget::GridGadget()
    : core(GRIDGADGET_ID),
      rfidMap(core),
      nfc(RC522_RST),
      currentRfid{0},
      colButtons(COL_BUTTONS_ID),
      rowButtons(ROW_BUTTONS_ID),
      colIndicators(COL_INDICATORS_ID),
      rowIndicators(ROW_INDICATORS_ID),
      selectedCol(-1),
      selectedRow(-1) {
}

void GridGadget::setup() {
  GadgetBase::setup(0xFF);

  SPI.begin();

  bool success = true;
  success &= nfc.setup();

  core.setup(CORE_STATUS_IRQ);

  core.init(STARTUP_IMAGE);
  core.playTrack(STARTUP_TRACK);
  core.setStatusHandler(this);

  rfidMap.setup();
  setCurrentRfid("rfidid");

  ExpansionController::setup(this, BUTTON_EXPANSIONS_IRQ);

  for (size_t col = 0; col < GRID_COLS; col++) {
    colButtons.registerButton(col);
  }
  for (size_t row = 0; row < GRID_ROWS; row++) {
    rowButtons.registerButton(row);
  }

  LOG("Grid Gadget started: success=%d", success);
}

void GridGadget::loop() {
  GadgetBase::loop();
  core.loop();
  ExpansionController::loop();
}

void GridGadget::setCurrentRfid(const char* rfid) {
  strcpy(currentRfid, rfid);
}

void GridGadget::colButtonPress(uint8_t idx) {
  if (bothSelected()) {
    clearBoth();
  }
  selectedCol = idx;
  colIndicators.showLed(selectedCol, true);
  if (bothSelected()) {
    executeAction();
  }
}

void GridGadget::rowButtonPress(uint8_t idx) {
  if (bothSelected()) {
    clearBoth();
  }
  selectedRow = idx;
  rowIndicators.showLed(selectedRow, true);
  if (bothSelected()) {
    executeAction();
  }
}

void GridGadget::clearCol() {
  selectedCol = -1;
  for (size_t idx = 0; idx < GRID_COLS; idx++) {
    colIndicators.showLed(idx, false);
  }
}

void GridGadget::clearRow() {
  selectedRow = -1;
  for (size_t idx = 0; idx < GRID_ROWS; idx++) {
    rowIndicators.showLed(idx, false);
  }
}

void GridGadget::clearBoth() {
  clearCol();
  clearRow();
}

bool GridGadget::colSelected() {
  return selectedCol >= 0;
}

bool GridGadget::rowSelected() {
  return selectedRow >= 0;
}
bool GridGadget::bothSelected() {
  return colSelected() && rowSelected();
}

void GridGadget::executeAction() {
  const char* folder = rfidMap.getFolder(currentRfid);
  if (folder) {
    char path[PATH_BUFFER_SIZE];
    sprintf(path, "/%s/%01d%01d", folder, selectedRow, selectedCol);
    core.playTrack(path);
  }
}

void GridGadget::onExpansionButtonPress(uint8_t address, uint8_t pin) {
  if (address == COL_BUTTONS_ID) {
    colButtonPress(pin);
  }
  else if (address == ROW_BUTTONS_ID) {
    rowButtonPress(pin);
  }
}

void GridGadget::onExpansionButtonLongPressed(uint8_t address, uint8_t pin) {
  onExpansionButtonPress(address, pin);
}

void GridGadget::handleCoreStatus(CoreStatus coreStatus) {
  if (coreStatus.webState.active) {
    if (coreStatus.webState.input) {
      // handleInput(coreStatus.webState.input);
    }
  }
}
