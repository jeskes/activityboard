#include "ledcontroller.h"

#include "base/base.h"
#include "const.h"

PCF8574* LedController::pcf8574 = nullptr;

LedController::LedController(PCF8574& pcf8574)
    : currentPlaying(false),
      currentMode(PlayingMode::INITIAL),
      pausedBlinkingState(false),
      pausedBlinkingTimeout(0),
      selectionBlinkingState(false),
      selectionBlinkingTimeout(0) {
  LedController::pcf8574 = &pcf8574;
}

void LedController::setup() {
}

void LedController::indicateStatus(bool success) {
  LOG("indicate status: status=%d", success);
  if (success) {
    activityControls.blink(LED_BUSY_INDICATOR, GADGET_INDICATE_STARTUP_CYCLES, GADGET_INDICATE_STARTUP_BLINKRATE, LedController::showLed);
    activityControls.blink(LED_BUSY_INDICATOR, 1, GADGET_INDICATE_STARTUP_CYCLES * GADGET_INDICATE_STARTUP_BLINKRATE, LedController::showLed);
  }
  else {
    activityControls.blink(LED_BUSY_INDICATOR, GADGET_INDICATE_ERROR_CYCLES, GADGET_INDICATE_ERROR_BLINKRATE, LedController::showLed);
  }
}

void LedController::update(bool playing, bool paused, PlayingMode mode, MusicCategory category) {
  updatePlayingIndicator(playing, paused);
  if (!paused) {
    updateModeIndicator(mode, playing);
  }
}

bool LedController::updatePlayingIndicator(bool playing, bool paused) {
  if (paused) {
    if (!pausedBlinkingTimeout || millis() > pausedBlinkingTimeout) {
      showLed(LED_BUSY_INDICATOR, pausedBlinkingState);
      pausedBlinkingState = !pausedBlinkingState;
      pausedBlinkingTimeout = millis() + LED_BLINKING_TIMEOUT;
      return true;
    }
    return false;
  }

  if (playing == currentPlaying) {
    if (pausedBlinkingTimeout) {
      pausedBlinkingState = false;
      pausedBlinkingTimeout = 0;
    }
    else {
      return false;
    }
  }
  LOG("update playing: playing=%d, paused=%d", playing, paused);
  currentPlaying = playing;
  showLed(LED_BUSY_INDICATOR, currentPlaying);
  return true;
}

bool LedController::updateModeIndicator(PlayingMode mode, bool playing) {
  if (mode == PlayingMode::SELECTION && !playing) {
    if (!selectionBlinkingTimeout || millis() > selectionBlinkingTimeout) {
      showLed(LED_SELECTION_INDICATOR, selectionBlinkingState);
      selectionBlinkingState = !selectionBlinkingState;
      selectionBlinkingTimeout = millis() + LED_BLINKING_TIMEOUT;
      return true;
    }
    return false;
  }

  if (mode == currentMode) {
    if (selectionBlinkingTimeout) {
      selectionBlinkingTimeout = 0;
      selectionBlinkingState = false;
    }
    else {
      return false;
    }
  }
  LOG("update mode: %d", mode);
  currentMode = mode;
  showLed(LED_SELECTION_INDICATOR, mode == PlayingMode::SELECTION || mode == PlayingMode::SEQUENTIAL);
  showLed(LED_AUTOPLAY_INDICATOR, mode == PlayingMode::AUTOPLAY);
  showLed(LED_FAST_AUTOPLAY_INDICATOR, mode == PlayingMode::FAST_AUTOPLAY);
  return true;
}

void LedController::showLed(uint8_t pin, uint8_t mode) {
  // inverted : HIGH = off, LOW = on)
  // LOG("show led: pin=%d, mode=%d", pin, mode);
  pcf8574->write(pin, mode ? LOW : HIGH);
}