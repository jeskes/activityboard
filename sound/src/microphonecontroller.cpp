#include "microphonecontroller.h"

#include <base/base.h>

#include "const.h"
#include "driver/i2s_std.h"

static constexpr uint32_t REC_SAMPLE_RATE = 16000;
static constexpr uint32_t MAX_REC_DURATION_MS = 60000;  // Sicherheits-Timeout nur für SD-Aufnahme
static constexpr int16_t NOISE_THRESHOLD = 1200;        // Schwellenwert gegen Grundrauschen
static constexpr uint32_t MIC_WARMUP_MS = 600;          // 600 ms Einschwingzeit für INMP441
static constexpr int FADE_IN_SAMPLES = 1600;            // 100 ms Fade-In bei 16 kHz

static i2s_chan_handle_t rx_handle = nullptr;

MicrophoneController::MicrophoneController(SDFS& sd)
    : sd(sd),
      mode(Mode::IDLE),
      dataBytesWritten(0),
      startTimeMs(0),
      analysisCallback(nullptr),
      analyzeIndex(0),
      downsampleToggle(false),
      lastReportMs(0),
      dcFilterX1(0),
      dcFilterY1(0) {
}

void MicrophoneController::setup() {
  setHardwareMode(false);
  LOG("microphone controller initialized");
}

bool MicrophoneController::isActive() const {
  return mode != Mode::IDLE;
}

bool MicrophoneController::isRecording() const {
  return mode == Mode::RECORDING;
}

bool MicrophoneController::isListening() const {
  return mode == Mode::LISTENING;
}

bool MicrophoneController::initI2S() {
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan_cfg.dma_desc_num = 16;
  chan_cfg.dma_frame_num = 1024;

  esp_err_t err = i2s_new_channel(&chan_cfg, nullptr, &rx_handle);
  if (err != ESP_OK) {
    LOG("i2s_new_channel failed: err=%d", err);
    return false;
  }

  i2s_std_config_t std_cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(REC_SAMPLE_RATE),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg =
          {
              .mclk = I2S_GPIO_UNUSED,
              .bclk = (gpio_num_t)MIC_SCK,
              .ws = (gpio_num_t)MIC_WS,
              .dout = I2S_GPIO_UNUSED,
              .din = (gpio_num_t)MIC_SD,
              .invert_flags =
                  {
                      .mclk_inv = false,
                      .bclk_inv = false,
                      .ws_inv = false,
                  },
          },
  };
  std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;

  err = i2s_channel_init_std_mode(rx_handle, &std_cfg);
  if (err != ESP_OK) {
    LOG("i2s_channel_init_std_mode failed: err=%d", err);
    i2s_del_channel(rx_handle);
    rx_handle = nullptr;
    return false;
  }

  i2s_channel_enable(rx_handle);
  return true;
}

void MicrophoneController::deinitI2S() {
  if (rx_handle) {
    i2s_channel_disable(rx_handle);
    i2s_del_channel(rx_handle);
    rx_handle = nullptr;
  }
}

bool MicrophoneController::startRecording(const char* path) {
  if (mode != Mode::IDLE) {
    LOG("microphone already active");
    return false;
  }

  if (!path || strlen(path) == 0) {
    LOG("invalid recording path");
    return false;
  }

  // 1. Zuerst Datei auf SD vorbereiten (noch bevor das Mikrofon aktiv ist)
  if (sd.exists(path)) {
    sd.remove(path);
  }

  recFile = sd.open(path, FILE_WRITE);
  if (!recFile) {
    LOG("failed to open file for recording: path=%s", path);
    return false;
  }

  uint8_t emptyHeader[44] = {0};
  recFile.write(emptyHeader, 44);
  dataBytesWritten = 0;

  // DC-Blocker zurücksetzen
  dcFilterX1 = 0;
  dcFilterY1 = 0;

  // 2. Hardware umschalten & I2S starten
  signalBusy(true);
  setHardwareMode(true);

  if (!initI2S()) {
    recFile.close();
    setHardwareMode(false);
    signalBusy(false);
    return false;
  }

  // 3. Einschwing-Phase des INMP441 abwarten & erste Müll-Samples verwerfen!
  int32_t dummyBuffer[512];
  size_t dummyBytes = 0;
  uint32_t warmupStart = millis();
  while (millis() - warmupStart < MIC_WARMUP_MS) {
    i2s_channel_read(rx_handle, dummyBuffer, sizeof(dummyBuffer), &dummyBytes, 20);
  }

  mode = Mode::RECORDING;
  startTimeMs = millis();
  LOG("recording started: path=%s", path);
  return true;
}

bool MicrophoneController::listen(AnalysisCallback callback) {
  if (mode != Mode::IDLE) {
    LOG("microphone already active");
    return false;
  }

  analysisCallback = callback;
  analyzeIndex = 0;
  downsampleToggle = false;
  lastReportMs = 0;
  dcFilterX1 = 0;
  dcFilterY1 = 0;

  signalBusy(true);
  setHardwareMode(true);
  delay(100);

  if (!initI2S()) {
    setHardwareMode(false);
    signalBusy(false);
    return false;
  }

  mode = Mode::LISTENING;
  startTimeMs = millis();
  LOG("listening started");
  return true;
}

void MicrophoneController::stop() {
  if (mode == Mode::IDLE) {
    return;
  }

  Mode prevMode = mode;
  mode = Mode::IDLE;
  analysisCallback = nullptr;

  deinitI2S();

  if (prevMode == Mode::RECORDING && recFile) {
    writeWavHeader(dataBytesWritten);
    recFile.close();
    LOG("recording stopped: bytes=%u", dataBytesWritten);
  }
  else {
    LOG("listening stopped");
  }

  setHardwareMode(false);
  signalBusy(false);
}

void MicrophoneController::loop() {
  if (mode == Mode::IDLE || !rx_handle) {
    return;
  }

  if (mode == Mode::RECORDING && (millis() - startTimeMs >= MAX_REC_DURATION_MS)) {
    LOG("max recording duration reached - stopping automatically");
    stop();
    return;
  }

  int32_t rawSamples[1024];
  int16_t pcm16Samples[512];
  size_t bytesRead = 0;

  esp_err_t err = i2s_channel_read(rx_handle, rawSamples, sizeof(rawSamples), &bytesRead, 100);
  if (err == ESP_OK && bytesRead > 0) {
    int samplesRead = bytesRead / 4;
    int monoSamplesCount = 0;

    for (int i = 0; i < samplesRead; i += 2) {
      int32_t val = (rawSamples[i] << 1) >> 15;
      if (val > 32767)
        val = 32767;
      if (val < -32768)
        val = -32768;
      pcm16Samples[monoSamplesCount++] = (int16_t)val;
    }

    if (mode == Mode::RECORDING) {
      uint32_t totalSamplesBefore = dataBytesWritten / 2;

      for (int i = 0; i < monoSamplesCount; i++) {
        // DC-Blocker (Hochpassfilter): entfernt Gleichspannungs-Offset des INMP441
        int32_t x = pcm16Samples[i];
        int32_t y = x - dcFilterX1 + ((dcFilterY1 * 32600) >> 15);
        dcFilterX1 = x;
        dcFilterY1 = y;

        if (y > 32767)
          y = 32767;
        if (y < -32768)
          y = -32768;

        // Sanftes 30 ms Fade-In (480 Samples) ganz am Anfang der Aufnahme
        uint32_t currentSampleIndex = totalSamplesBefore + i;
        if (currentSampleIndex < FADE_IN_SAMPLES) {
          y = (y * (int32_t)currentSampleIndex) / FADE_IN_SAMPLES;
        }

        pcm16Samples[i] = (int16_t)y;
      }

      size_t written = recFile.write((uint8_t*)pcm16Samples, monoSamplesCount * 2);
      dataBytesWritten += written;
    }
    else if (mode == Mode::LISTENING) {
      for (int i = 0; i < monoSamplesCount; i++) {
        // Jedes 2. Mono-Sample für Analyse nutzen -> effektive Rate = REC_SAMPLE_RATE / 2
        downsampleToggle = !downsampleToggle;
        if (!downsampleToggle) {
          continue;
        }

        analyzeBuffer[analyzeIndex++] = pcm16Samples[i];
        if (analyzeIndex >= ANALYZE_BUFFER_SIZE) {
          analyzeIndex = 0;
          int16_t peak = 0;
          float pitch = detectPitch(analyzeBuffer, ANALYZE_BUFFER_SIZE, REC_SAMPLE_RATE / 2, peak);

          if (analysisCallback && pitch > 0.0f && (millis() - lastReportMs >= 100)) {
            lastReportMs = millis();
            analysisCallback({pitch, peak});
          }
        }
      }
    }
  }
}

float MicrophoneController::detectPitch(const int16_t* samples, int count, uint32_t effectiveSampleRate, int16_t& outPeak) {
  // 1. Mittelwert (DC-Offset des INMP441) berechnen
  int64_t sum = 0;
  for (int i = 0; i < count; i++) {
    sum += samples[i];
  }
  int32_t dcOffset = (int32_t)(sum / count);

  // 2. DC-Offset abziehen & echte Wechselspannungs-Amplitude (Peak) messen
  static int16_t centered[ANALYZE_BUFFER_SIZE];
  int32_t maxVal = 0;
  int64_t zeroLagEnergy = 0;

  for (int i = 0; i < count; i++) {
    int32_t val = (int32_t)samples[i] - dcOffset;
    if (val > 32767)
      val = 32767;
    if (val < -32768)
      val = -32768;
    centered[i] = (int16_t)val;

    int32_t absVal = abs(val);
    if (absVal > maxVal) {
      maxVal = absVal;
    }
    zeroLagEnergy += (int64_t)val * val;
  }
  outPeak = (int16_t)maxVal;

  // Noise Gate: Jetzt reagiert es NUR auf echte Geräusche, nicht auf den DC-Offset!
  if (maxVal < NOISE_THRESHOLD || zeroLagEnergy == 0) {
    return 0.0f;
  }

  // 3. Autokorrelation erst NACH dem ersten Nulldurchgang auswerten
  int minLag = effectiveSampleRate / 2200;
  int maxLag = effectiveSampleRate / 85;
  if (maxLag >= count / 2) {
    maxLag = (count / 2) - 1;
  }

  bool pastZeroCrossing = false;
  int bestLag = -1;
  int64_t bestCorrelation = 0;

  for (int lag = 1; lag <= maxLag; lag++) {
    int64_t correlation = 0;
    int compareCount = count - lag;
    for (int i = 0; i < compareCount; i++) {
      correlation += (int32_t)centered[i] * centered[i + lag];
    }

    if (!pastZeroCrossing) {
      if (correlation <= 0) {
        pastZeroCrossing = true;
      }
      continue;
    }

    if (lag >= minLag && correlation > bestCorrelation) {
      bestCorrelation = correlation;
      bestLag = lag;
    }
  }

  // 4. Periodizitäts-Check: Nur als Ton werten, wenn Korrelation stark genug ist (mind. 45 % der Energie)
  if (bestLag > 0) {
    int64_t scaledEnergy = (zeroLagEnergy * (count - bestLag)) / count;
    if (bestCorrelation > (scaledEnergy * 45) / 100) {
      return (float)effectiveSampleRate / bestLag;
    }
  }

  return 0.0f;
}

void MicrophoneController::writeWavHeader(uint32_t totalAudioLen) {
  uint32_t sampleRate = REC_SAMPLE_RATE;
  uint16_t numChannels = 1;
  uint16_t bitsPerSample = 16;
  uint32_t byteRate = sampleRate * numChannels * (bitsPerSample / 8);
  uint16_t blockAlign = numChannels * (bitsPerSample / 8);
  uint32_t chunkSize = 36 + totalAudioLen;

  uint8_t header[44];
  memcpy(header, "RIFF", 4);
  memcpy(header + 4, &chunkSize, 4);
  memcpy(header + 8, "WAVE", 4);
  memcpy(header + 12, "fmt ", 4);
  uint32_t subchunk1Size = 16;
  uint16_t audioFormat = 1;  // PCM
  memcpy(header + 16, &subchunk1Size, 4);
  memcpy(header + 20, &audioFormat, 2);
  memcpy(header + 22, &numChannels, 2);
  memcpy(header + 24, &sampleRate, 4);
  memcpy(header + 28, &byteRate, 4);
  memcpy(header + 32, &blockAlign, 2);
  memcpy(header + 34, &bitsPerSample, 2);
  memcpy(header + 36, "data", 4);
  memcpy(header + 40, &totalAudioLen, 4);
  recFile.seek(0);
  recFile.write(header, 44);
}

void MicrophoneController::setHardwareMode(bool on) {
  if (on && digitalRead(AUDIO_CTRL) == HIGH) {
    digitalWrite(AUDIO_CTRL, LOW);
    delay(10);
  }
  digitalWrite(MIC_CTRL, on ? HIGH : LOW);
}

void MicrophoneController::signalBusy(bool busy) {
  digitalWrite(AUDIO_BUSY, busy ? LOW : HIGH);
}