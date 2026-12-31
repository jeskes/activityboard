#pragma once

#include <SD.h>

class MicrophoneController {
 public:
  MicrophoneController(SDFS& sd);

  void setup();
  void loop();

  bool startRecording(const char* path);
  void stopRecording();
  bool isRecording() const;

 private:
  SDFS& sd;
  File recFile;
  bool recording;
  uint32_t dataBytesWritten;
  uint32_t startTimeMs;

  void writeWavHeader(uint32_t totalAudioLen);
  void setHardwareMode(bool recordMode);
  void signalBusy(bool busy);
};
