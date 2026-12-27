#pragma once

#include <storage/storage.h>

#include <functional>

#include "base/base.h"
#include "clientcontext.h"
#include "displayconfig.h"
#include "ledring.h"
#include "rotaryexpansion.h"

class Display {
 public:
  Display(Storage& storage, LedRing& ledRing, RotaryExpansion& rotary);

  void setup();
  void loop();

  void clear();
  void drawText(const char* text);
  void drawText(uint16_t backgroundColor, uint16_t textColor, const char* text);
  void drawMenu(MenuDef def, uint8_t selectedIndex);
  void drawImage(ImageDef def, int16_t x = 0, int16_t y = 0);
  void drawImage(const char* path, int16_t x = 0, int16_t y = 0, uint16_t width = DEFAULT_IMAGE_WIDTH, uint16_t height = DEFAULT_IMAGE_HEIGHT);
  void setBrightness(int brightness); /* 0 .. 255 */
  void toggleOff();

  bool startVideo(const char* path, int16_t x = 0, int16_t y = 0, uint8_t targetFps = 20, bool loopVideo = false, std::function<void()> onFinished = nullptr);
  void stopVideo(bool triggerCallback = false);
  bool isPlayingVideo() const {
    return videoPlaying;
  }

 private:
  LGFX tft;
  Storage& storage;
  LedRing& ledRing;
  RotaryAdapter brightnessAdapter;

  bool off;
  int brightness;

  uint16_t* buffer;

  File videoFile;
  uint8_t* videoJpgBuffer = nullptr;
  bool videoPlaying = false;
  bool videoLoop = false;
  int16_t videoX = 0;
  int16_t videoY = 0;
  uint32_t videoFrameDelayMs = 50;
  uint32_t videoLastFrameTime = 0;
  std::function<void()> videoOnFinished = nullptr;

  /* map folder to array of file paths */
  std::map<String, std::vector<String>> folders;
  void initFolder(const char* path);
  const char* mapImagePath(const char* path) const;
  const char* normalizeImagePath(const char* path);
};
