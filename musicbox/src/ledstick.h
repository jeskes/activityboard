#pragma once

#include <Adafruit_NeoPixel.h>

#include "const.h"

class LedStick {
 public:
  LedStick();

  void setup();
  void inidicateStatus(bool ok);
  void update(bool playing, bool paused, PlayingMode mode, MusicCategory category);

 private:
  Adafruit_NeoPixel stick;

  bool currentPaused;
  bool currentPlaying;
  PlayingMode currentMode;
  MusicCategory currentCategory;

  bool updatePlayingIndicator(bool playing, bool paused);
  bool updateModeIndicator(PlayingMode mode);
  int8_t getModeIndicator(PlayingMode mode);
  bool updateCategoryIndicator(MusicCategory category);

  bool pauseBlinkingState;
  unsigned long pauseBlinkingTimeout;

  bool modeBlinkingState;
  unsigned long modeBlinkingTimeout;

  void setPixel(uint8_t index, bool on);

  static uint32_t offColor;
  static uint32_t errorColor;
  static uint32_t colors[LEDSTICK_LED_COUNT];
};
