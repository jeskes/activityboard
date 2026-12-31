#pragma once

#include <SD.h>

#include <functional>

struct AudioAnalysis {
  float pitchHz;       // 0.0f = kein tonaler Ton erkannt
  int16_t peakVolume;  // Maximale Lautstärke im Block (0..32767)
};

class MicrophoneController {
 public:
  using AnalysisCallback = std::function<void(const AudioAnalysis&)>;

  MicrophoneController(SDFS& sd);

  void setup();
  void loop();

  bool startRecording(const char* path);
  bool listen(AnalysisCallback callback);
  void stop();

  bool isActive() const;
  bool isRecording() const;
  bool isListening() const;

 private:
  enum class Mode {
    IDLE,
    RECORDING,
    LISTENING
  };

  SDFS& sd;
  File recFile;
  Mode mode;
  uint32_t dataBytesWritten;
  uint32_t startTimeMs;

  AnalysisCallback analysisCallback;
  static constexpr int ANALYZE_BUFFER_SIZE = 512;
  int16_t analyzeBuffer[ANALYZE_BUFFER_SIZE];
  int analyzeIndex;
  bool downsampleToggle;
  uint32_t lastReportMs;

  // Zustandsvariablen für den DC-Blocker (Hochpassfilter)
  int32_t dcFilterX1;
  int32_t dcFilterY1;

  bool initI2S();
  void deinitI2S();
  float detectPitch(const int16_t* samples, int count, uint32_t effectiveSampleRate, int16_t& outPeak);

  void writeWavHeader(uint32_t totalAudioLen);
  void setHardwareMode(bool on);
  void signalBusy(bool busy);
};
