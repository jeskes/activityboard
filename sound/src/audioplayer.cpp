#include "audioplayer.h"

#include <AudioGeneratorMP3.h>
#include <AudioGeneratorWAV.h>
#include <base/base.h>

#include "const.h"

AudioPlayer::AudioPlayer(SDFS& sd)
    : sd(sd),
      out(nullptr),
      file(nullptr),
      generator(nullptr),
      currentGain(INITIAL_GAIN) {
}

void AudioPlayer::setup() {
  gpio_set_drive_capability((gpio_num_t)AUDIO_BCLK, GPIO_DRIVE_CAP_3);
  gpio_set_drive_capability((gpio_num_t)AUDIO_LRC, GPIO_DRIVE_CAP_3);

  pinMode(AUDIO_BUSY, OUTPUT);
  signalBusy();
  LOG("audio player initialized");
}

void AudioPlayer::loop() {
  if (generator && generator->isRunning()) {
    if (!paused) {
      if (!generator->loop()) {
        stop();
      }
    }
    else {
      int16_t silence[2] = {0, 0};
      while (out->ConsumeSample(silence)) {
      }
      delay(5);
    }
  }
}

bool AudioPlayer::play(const char* path) {
  stop();
  paused = false;
  if (!path || !sd.exists(path)) {
    signalBusy();
    LOG("cannot find track: path=%s", path ? path : "<null>");
    return false;
  }

  out = new AudioOutputDuplex();
  out->SetGain(currentGain);
  file = new AudioFileSourceSD(path);
  if (!strcmp(path + (strlen(path) - 4), ".wav")) {
    generator = new AudioGeneratorWAV();
  }
  else {
    generator = new AudioGeneratorMP3();
  }
  generator->begin(file, out);

  signalBusy();

  LOG("playing: %s", path);
  
  return true;
}

void AudioPlayer::pause() {
  LOG("pause");
  if (generator && generator->isRunning()) {
    out->SetGain(0);
    delay(10);
    paused = true;
    signalBusy();
  }
}

void AudioPlayer::resume() {
  LOG("resume");
  if (generator && generator->isRunning() && paused) {
    out->SetGain(currentGain);
    paused = false;
    signalBusy();
  }
}

void AudioPlayer::stop() {
  LOG("stopping");
  if (generator && generator->isRunning()) {
    LOG("mp3 running - stop it");
    generator->stop();
    LOG("stopped");
  }
  cleanup();
  signalBusy();
  paused = false;
  LOG("stopped");
}

void AudioPlayer::setVolume(int volume) {
  volume = min(max(volume, 0), 100);
  currentGain = volume / 100.0;
  if (out) {
    out->SetGain(currentGain);
  }
}

void AudioPlayer::cleanup() {
  LOG("cleanup");

  delete out;
  out = nullptr;

  delete generator;
  generator = nullptr;

  delete file;
  file = nullptr;
}

void AudioPlayer::signalBusy() {
  bool busy = generator && generator->isRunning() && !paused;
  digitalWrite(AUDIO_BUSY, busy ? LOW : HIGH);
}
