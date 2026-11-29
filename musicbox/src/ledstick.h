#pragma once

#include <Adafruit_NeoPixel.h>

#include "const.h"

class LedStick {
 public:
  LedStick();

  void setup();
  void inidicateStatus(bool ok);
  void update(bool playing, PlayingMode mode, MusicCategory category);

 private:
  Adafruit_NeoPixel stick;

  bool lastPlaying;
  PlayingMode lastMode;
  MusicCategory lastCategory;

  void setPixel(uint8_t index, bool on);

  static uint32_t offColor;
  static uint32_t errorColor;
  static uint32_t colors[LEDSTICK_LED_COUNT];
};
