#include "microphonecontroller.h"

#include <base/base.h>

#include "const.h"
#include "driver/i2s_std.h"
#include "i2sbus.h"

static constexpr uint32_t REC_SAMPLE_RATE = 16000;
static constexpr uint32_t MAX_REC_DURATION_MS = 60000;  // Sicherheits-Timeout nur für SD-Aufnahme
static constexpr int16_t NOISE_THRESHOLD = 1200;        // Schwellenwert gegen Grundrauschen
static constexpr uint32_t MIC_WARMUP_MS = 600;          // 600 ms Einschwingzeit für INMP441
static constexpr int FADE_IN_SAMPLES = 1600;            // 100 ms Fade-In bei 16 kHz
static constexpr int MIN_LISTENING_PITCH = 40;          // min. pitch during listening
static constexpr int MAX_LISTENING_PITCH = 2200;        // max. pitch during listening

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

bool MicrophoneController::startRecording(const char* path) {
  if (mode != Mode::IDLE) {
    LOG("microphone already active");
    return false;
  }

  if (!path || strlen(path) == 0) {
    LOG("invalid recording path");
    return false;
  }

  // prepare sd card file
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

  // Einschwing-Phase des INMP441 abwarten & erste Müll-Samples verwerfen!
  int32_t dummyBuffer[512];
  size_t dummyBytes = 0;
  uint32_t warmupStart = millis();
  while (millis() - warmupStart < MIC_WARMUP_MS) {
    i2s_channel_read(I2SBus::rx(), dummyBuffer, sizeof(dummyBuffer), &dummyBytes, 20);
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

  if (prevMode == Mode::RECORDING && recFile) {
    writeWavHeader(dataBytesWritten);
    recFile.close();
    LOG("recording stopped: bytes=%u", dataBytesWritten);
  }
  else {
    LOG("listening stopped");
  }
}

void MicrophoneController::loop() {
  if (mode == Mode::IDLE || !I2SBus::rx()) {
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

  esp_err_t err = i2s_channel_read(I2SBus::rx(), rawSamples, sizeof(rawSamples), &bytesRead, 100);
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
  int minLag = effectiveSampleRate / MAX_LISTENING_PITCH;
  int maxLag = effectiveSampleRate / MIN_LISTENING_PITCH;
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
