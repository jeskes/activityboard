#pragma once

#include <AudioOutput.h>
#include "i2sbus.h"

class AudioOutputDuplex : public AudioOutput {
 public:
  AudioOutputDuplex() : stepRatio(1.0f), phase(0.0f) {
    lastSample[0] = 0;
    lastSample[1] = 0;
    SetGain(1.0f);
  }

  bool begin() override {
    phase = 0.0f;
    lastSample[0] = 0;
    lastSample[1] = 0;
    return I2SBus::begin();
  }

  bool stop() override {
    return true;
  }

  bool SetRate(int hz) override {
    this->hertz = hz;
    if (hz > 0) {
      stepRatio = (float)I2SBus::SAMPLE_RATE / (float)hz;
    } else {
      stepRatio = 1.0f;
    }
    phase = 0.0f;
    return true;
  }

  bool ConsumeSample(int16_t sample[2]) override {
    if (!I2SBus::tx()) return false;

    // 1:1 Durchreichen, wenn Datei bereits 16 kHz hat
    if (hertz == (int)I2SBus::SAMPLE_RATE) {
      return writeFrame(sample[LEFTCHANNEL], sample[RIGHTCHANNEL]);
    }

    // Echtzeit-Downsampling (z. B. 44.100 Hz -> 16.000 Hz)
    phase += stepRatio;
    if (phase >= 1.0f) {
      float frac = phase - 1.0f;
      if (frac > 1.0f) frac = 1.0f;
      int16_t outL = (int16_t)(lastSample[0] + (sample[LEFTCHANNEL] - lastSample[0]) * (1.0f - frac));
      int16_t outR = (int16_t)(lastSample[1] + (sample[RIGHTCHANNEL] - lastSample[1]) * (1.0f - frac));

      if (!writeFrame(outL, outR)) {
        phase -= stepRatio;
        return false;
      }
      phase -= 1.0f;
    }

    lastSample[0] = sample[LEFTCHANNEL];
    lastSample[1] = sample[RIGHTCHANNEL];
    return true;
  }

 private:
  float stepRatio;
  float phase;
  int16_t lastSample[2];

  bool writeFrame(int16_t left, int16_t right) {
    int32_t frame[2];
    frame[0] = ((int32_t)Amplify(left)) << 16;
    frame[1] = ((int32_t)Amplify(right)) << 16;

    size_t written = 0;
    esp_err_t err = i2s_channel_write(I2SBus::tx(), frame, sizeof(frame), &written, 0);
    return (err == ESP_OK && written == sizeof(frame));
  }
};
