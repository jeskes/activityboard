#include "ledstick.h"

#include "base/base.h"
#include "const.h"

uint32_t LedStick::offColor = Adafruit_NeoPixel::Color(0, 0, 0);
uint32_t LedStick::errorColor = Adafruit_NeoPixel::Color(255, 0, 0);

uint32_t LedStick::colors[] = {
    Adafruit_NeoPixel::Color(0, 0, 255),      // category-0: blue
    Adafruit_NeoPixel::Color(0, 255, 220),    // category-1: cyan
    Adafruit_NeoPixel::Color(255, 210, 0),    // category-2: yellow
    Adafruit_NeoPixel::Color(255, 90, 90),    // category-3: peach
    Adafruit_NeoPixel::Color(180, 180, 180),  // selection-mode: white
    Adafruit_NeoPixel::Color(200, 50, 255),   // autoplay-mode: light-purple
    Adafruit_NeoPixel::Color(130, 0, 255),    // fast-autoplay-mode: dark-purple
    Adafruit_NeoPixel::Color(0, 255, 0)       // playing: Grün
};

LedStick::LedStick()
    : stick(LEDSTICK_LED_COUNT, LEDSTICK_DI, NEO_GRB + NEO_KHZ800),
      lastPlaying(false),
      lastMode(PlayingMode::INITIAL),
      lastCategory(CATEGORY_UNDEF) {
}

void LedStick::setup() {
  LOG("initialize ledstick");
  if (!stick.begin()) {
    LOG("cannot begin ledstick");
  }
  stick.setBrightness(LEDSTICK_BRIGHTNESS);
}

void LedStick::inidicateStatus(bool success) {
  for (uint8_t i = 0; i < LEDSTICK_LED_COUNT; i++) {
    stick.clear();
    stick.setPixelColor(i, success ? colors[i] : errorColor);
    stick.show();
    delay(60);
  }
  stick.clear();
  stick.show();
}

void LedStick::update(bool playing, PlayingMode mode, MusicCategory category) {
  bool updated = false;

  if (playing != lastPlaying) {
    LOG("indicate playing: %d", playing);
    setPixel(LEDSTICK_PLAYING_INDEX, playing);
    lastPlaying = playing;
    updated |= true;
  }

  if (mode != lastMode) {
    LOG("indicate playing mode: %d", mode);
    setPixel(LEDSTICK_SELECTION_MODE_INDEX, mode == PlayingMode::SELECTION);
    setPixel(LEDSTICK_AUTOPLAY_MODE_INDEX, mode == PlayingMode::AUTOPLAY);
    setPixel(LEDSTICK_FAST_AUTOPLAY_MODE_INDEX, mode == PlayingMode::FAST_AUTOPLAY);
    lastMode = mode;
    updated |= true;
  }

  if (category != lastCategory) {
    LOG("indicate category: %d", category);
    for (uint8_t idx = 0; idx < CATEGORY_COUNT; idx++) {
      setPixel(LEDSTICK_CATEGORY_INDEX + idx, category == idx);
    }
    lastCategory = category;
    updated |= true;
  }

  if (updated) {
    stick.show();
  }
}

void LedStick::setPixel(uint8_t index, bool on) {
  stick.setPixelColor(index, on ? colors[index] : offColor);
}