#pragma once

#include <SD.h>

#include "AudioFileSourceSD.h"
#include "AudioGenerator.h"
#include "audiooutputduplex.h"

class AudioPlayer {
 public:
  AudioPlayer(SDFS& sd);

  void setup();
  void loop();

  bool play(const char* path);
  void pause();
  void resume();
  void stop();
  void setVolume(int volume);

 private:
  SDFS& sd;
  AudioOutputDuplex* out;
  AudioFileSourceSD* file;
  AudioGenerator* generator;

  bool paused;
  float currentGain;

  void cleanup();
  void signalBusy();
};
