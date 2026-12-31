#pragma once
#include <maintenace/maintenancecontroller.h>
#include <uart/uartcontroller.h>

#include "audioplayer.h"
#include "maintenancecontroller.h"
#include "microphonecontroller.h"
#include "trackmanager.h"

class SoundService : public StreamCommandHandler {
 public:
  SoundService();

  void setup();
  void loop();

  void handleStreamCommand(StreamCommand cmd, const char* params) override;

  AudioPlayer audioPlayer;
  MicrophoneController microphoneController;
  TrackManager trackManager;
  UartController uartController;
  StreamController consoleController;
  MaintenanceController maintenanceController;
};
