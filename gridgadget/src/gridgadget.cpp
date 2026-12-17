#include "gridgadget.h"

#include "const.h"

using GridLightsOn = uint8_t[];
using GridLightsDef = GridLightsOn*[];

GridLightsOn lights2Cols0 = {1, 0xFF};
GridLightsOn lights2Cols1 = {4, 0xFF};
GridLightsDef lights2Cols = {&lights2Cols0, &lights2Cols1};

GridLightsOn lights3Cols0 = {0, 0xFF};
GridLightsOn lights3Cols1 = {2, 0xFF};
GridLightsOn lights3Cols2 = {4, 0xFF};
GridLightsDef lights3Cols = {&lights3Cols0, &lights3Cols1, &lights3Cols2};

GridLightsOn lights6Cols0 = {0, 0xFF};
GridLightsOn lights6Cols1 = {1, 0xFF};
GridLightsOn lights6Cols2 = {2, 0xFF};
GridLightsOn lights6Cols3 = {3, 0xFF};
GridLightsOn lights6Cols4 = {4, 0xFF};
GridLightsOn lights6Cols5 = {5, 0xFF};
GridLightsDef lights6Cols = {&lights6Cols0, &lights6Cols1, &lights6Cols2, &lights6Cols3, &lights6Cols4, &lights6Cols5};

GridLightsDef* lightsCols[] = {nullptr, nullptr, &lights2Cols, &lights3Cols, nullptr, nullptr, &lights6Cols};

GridLightsOn lights2Rows0 = {1, 0xFF};
GridLightsOn lights2Rows1 = {3, 0xFF};
GridLightsDef lights2Rows = {&lights2Rows0, &lights2Rows1};

GridLightsOn lights3Rows0 = {0, 0xFF};
GridLightsOn lights3Rows1 = {2, 0xFF};
GridLightsOn lights3Rows2 = {4, 0xFF};
GridLightsDef lights3Rows = {&lights3Rows0, &lights3Rows1, &lights3Rows2};

GridLightsOn lights5Rows0 = {0, 0xFF};
GridLightsOn lights5Rows1 = {1, 0xFF};
GridLightsOn lights5Rows2 = {2, 0xFF};
GridLightsOn lights5Rows3 = {3, 0xFF};
GridLightsOn lights5Rows4 = {4, 0xFF};
GridLightsDef lights5Rows = {&lights5Rows0, &lights5Rows1, &lights5Rows2, &lights5Rows3, &lights5Rows4};

GridLightsDef* lightsRows[] = {nullptr, nullptr, &lights2Rows, &lights3Rows, nullptr, &lights5Rows};

GridGadget::GridGadget()
    : core(GRIDGADGET_ID),
      rfidMap(core),
      nfc(RC522_SS, RC522_RST),
      colIndicators(COL_INDICATORS_ID),
      rowIndicators(ROW_INDICATORS_ID),
      inputController(colIndicators),
      selectedCol(-1),
      selectedRow(-1),
      lastJoyMove(0) {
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

  LOG("Grid Gadget started: success=%d", success);
}

void GridGadget::loop() {
  GadgetBase::loop();
  core.loop();
  ExpansionController::loop();

  RfidId rfid = nfc.loop();
  if (rfid) {
    initGrid(rfid);
  }

  if (gridDef.isValid()) {
    Input input = inputController.get();
    if (input != StdInput::NONE) {
      handleInput(input);
    }
  }
}

void GridGadget::initGrid(RfidId rfid) {
  if (strcmp(gridDef.rfid, rfid)) {
    gridDef = rfidMap.getGridDef(rfid);
    selectedCol = -1;
    selectedRow = -1;
    indicateSelection();
  }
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
}

void GridGadget::updateJoystick() {
  int rawX = analogRead(JOYSTICK_X);
  int rawY = analogRead(JOYSTICK_Y);

  int8_t dirX = 0;
  int8_t dirY = 0;

  if (rawX < 800) {
    dirX = -1;  // links
  }
  else if (rawX > 3200) {
    dirX = 1;  // rechts
  }

  if (rawY < 800) {
    dirY = -1;  // oben
  }
  else if (rawY > 3200) {
    dirY = 1;  // unten
  }

  if (dirX == 0 && dirY == 0) {
    lastJoyMove = 0;
    return;
  }

  unsigned long now = millis();
  if (lastJoyMove == 0 || (now - lastJoyMove >= 320)) {
    lastJoyMove = now;
    if (dirX != 0) {
      changeCol(dirX > 0);
    }
    if (dirY != 0) {
      changeRow(dirY > 0);
    }
  }
}

void GridGadget::changeCol(bool next) {
  if (selectedCol < 0) {
    selectedCol = 0;
  }
  else {
    selectedCol = (selectedCol + (next ? 1 : -1) + gridDef.cols) % gridDef.cols;
  }
  LOG("selected col: %d", selectedCol);
  indicateSelection();
}

void GridGadget::changeRow(bool next) {
  if (selectedRow < 0) {
    selectedRow = 0;
  }
  else {
    selectedRow = (selectedRow + (next ? 1 : -1) + gridDef.rows) % gridDef.rows;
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
        uint8_t* on = *(*lightsDef)[selectedCol];
        while (*on != 0xFF) {
          LOG("switch led on: pin=%d", *on);
          colIndicators.showLed(*on, true);
          on++;
        }
      }
    }
    if (selectedRow >= 0) {
      GridLightsDef* lightsDef = lightsRows[gridDef.rows];
      if (lightsDef) {
        uint8_t* on = *(*lightsDef)[selectedRow];
        while (*on != 0xFF) {
          LOG("switch led on: pin=%d", *on);
          rowIndicators.showLed(*on, true);
          on++;
        }
      }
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
  char path[PATH_BUFFER_SIZE];
  sprintf(path, "/%d/%01d%01d", gridDef.folder, selectedRow, selectedCol);
  core.playTrack(path);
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
