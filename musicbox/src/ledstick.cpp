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
      currentPlaying(false),
      currentMode(PlayingMode::INITIAL),
      currentCategory(CATEGORY_UNDEF),
      pauseBlinkingState(false),
      pauseBlinkingTimeout(0),
      modeBlinkingState(false),
      modeBlinkingTimeout(0) {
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
  for (uint8_t i = 0; i < LEDSTICK_LED_COUNT; i++) {
    stick.clear();
    stick.setPixelColor(LEDSTICK_LED_COUNT - i - 1, success ? colors[i] : errorColor);
    stick.show();
    delay(60);
  }
  stick.clear();
  stick.show();
}

void LedStick::update(bool playing, bool paused, PlayingMode mode, MusicCategory category) {
  bool updated = false;
  updated |= updatePlayingIndicator(playing, paused);
  updated |= updateModeIndicator(mode);
  updated |= updateCategoryIndicator(category);
  if (updated) {
    stick.show();
  }
}

bool LedStick::updatePlayingIndicator(bool playing, bool paused) {
  if (playing == currentPlaying && paused == currentPaused) {
    if (!pauseBlinkingTimeout || millis() < pauseBlinkingTimeout) {
      return false;
    }
    pauseBlinkingTimeout = millis() + LED_BLINKING_TIMEOUT;
    pauseBlinkingState = !pauseBlinkingState;
    setPixel(LEDSTICK_PLAYING_INDEX, pauseBlinkingState);
    return true;
  }
  LOG("update playing: playing=%d, paused=%d", playing, paused);
  currentPaused = paused;
  currentPlaying = playing;
  setPixel(LEDSTICK_PLAYING_INDEX, currentPlaying);

  pauseBlinkingState = paused;
  pauseBlinkingTimeout = pauseBlinkingState ? millis() + LED_BLINKING_TIMEOUT : 0;

  return true;
}

bool LedStick::updateModeIndicator(PlayingMode mode) {
  if (mode == currentMode) {
    if (!modeBlinkingTimeout || millis() < modeBlinkingTimeout) {
      return false;
    }
    modeBlinkingTimeout = millis() + LED_BLINKING_TIMEOUT;
    modeBlinkingState = !modeBlinkingState;
    setPixel(getModeIndicator(mode), modeBlinkingState);
    return true;
  }

  LOG("update mode: %d", mode);
  currentMode = mode;
  setPixel(LEDSTICK_SELECTION_MODE_INDEX, mode == PlayingMode::SELECTION);
  setPixel(LEDSTICK_AUTOPLAY_MODE_INDEX, mode == PlayingMode::AUTOPLAY);
  setPixel(LEDSTICK_FAST_AUTOPLAY_MODE_INDEX, mode == PlayingMode::FAST_AUTOPLAY);

  modeBlinkingState = getModeIndicator(mode) != -1;
  modeBlinkingTimeout = modeBlinkingState ? millis() + LED_BLINKING_TIMEOUT : 0;

  return true;
}

int8_t LedStick::getModeIndicator(PlayingMode mode) {
  switch (mode) {
    case PlayingMode::SELECTION:
      return LEDSTICK_SELECTION_MODE_INDEX;
    case PlayingMode::AUTOPLAY:
      return LEDSTICK_AUTOPLAY_MODE_INDEX;
    case PlayingMode::FAST_AUTOPLAY:
      return LEDSTICK_FAST_AUTOPLAY_MODE_INDEX;
    default:
      break;
  }
  return -1;
}

bool LedStick::updateCategoryIndicator(MusicCategory category) {
  if (category == currentCategory) {
    return false;
  }
  LOG("update category: %d", category);
  currentCategory = category;
  for (uint8_t idx = 0; idx < CATEGORY_COUNT; idx++) {
    setPixel(LEDSTICK_CATEGORY_INDEX + idx, category == idx);
  }
  return true;
}

void LedStick::setPixel(uint8_t index, bool on) {
  stick.setPixelColor(index, on ? colors[index] : offColor);
}