#pragma once

#include <PCF8574.h>

#include "const.h"

class LedController {
 public:
  LedController(PCF8574& pcf8574);

  void setup();
  void indicateStatus(bool success);
  void update(bool playing, bool paused, PlayingMode mode, MusicCategory category);

 private:

  bool currentPlaying;
  PlayingMode currentMode;

  bool updatePlayingIndicator(bool playing, bool paused);
  bool updateModeIndicator(PlayingMode mode, bool playing);

  bool pausedBlinkingState;
  unsigned long pausedBlinkingTimeout;

  bool selectionBlinkingState;
  unsigned long selectionBlinkingTimeout;

  static PCF8574* pcf8574;
  static void showLed(uint8_t pin, uint8_t mode);
};
