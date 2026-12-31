#include "soundservice.h"

#include <SD.h>
#include <SPI.h>
#include <base/base.h>

#include "const.h"
#include "soundcom.h"

static MaintenanceController::Configuration maintenanceConfiguration = {.hostname = "sound", .wifiBandwidth = WIFI_BW_HT20, .wifiPower = WIFI_POWER_11dBm};

SoundService::SoundService()
    : audioPlayer(SD),
      microphoneController(SD),
      trackManager(SD),
      uartController(Serial1),
      consoleController(Serial),
      maintenanceController(maintenanceConfiguration) {
}

void SoundService::setup() {
  pinMode(MIC_CTRL, OUTPUT);
  digitalWrite(MIC_CTRL, LOW);

  pinMode(AUDIO_CTRL, OUTPUT);
  digitalWrite(AUDIO_CTRL, LOW);

  WiFi.mode(WIFI_OFF);
  WiFi.setSleep(false);
  btStop();

  Serial.begin(SERIAL_BAUD);
  Serial.setTxTimeoutMs(0);
  LOG("starting");

  audioPlayer.setup();
  microphoneController.setup();
  uartController.setup(UART_RX, UART_TX);
  uartController.setHandler(this);
  consoleController.setHandler(this);

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, SPI, 20000000)) {
    uartController.send(SoundCom::ERROR, "sd initialization failed");
    LOG("sd card initialization failed");
  }
  else {
    uartController.send(SoundCom::INFO, "sd module ready");
  }

  delay(100);
  trackManager.setup();

  audioPlayer.play(STARTUP_TRACK);

  LOG("sound service initialized");
}

void SoundService::loop() {
  if (maintenanceController.isRunning()) {
    maintenanceController.loop();
  }
  else if (microphoneController.isActive()) {
    microphoneController.loop();
  }
  else {
    audioPlayer.loop();
  }
  if (!maintenanceController.isBusy()) {
    uartController.loop();
    consoleController.loop();
  }
}

void SoundService::handleStreamCommand(StreamCommand cmd, const char* params) {
  LOG("command: cmd=%s, params=%s", cmd, params);
  if (!strcmp(cmd, SoundCom::PLAY)) {
    microphoneController.stop();
    const char* path = trackManager.mapTrackPath(params);
    if (audioPlayer.play(path)) {
      uartController.send(SoundCom::PLAYING, path);
    }
    else {
      uartController.send(SoundCom::ERROR, "cannot play track");
    }
  }
  else if (!strcmp(cmd, SoundCom::STOP)) {
    audioPlayer.stop();
    uartController.send(SoundCom::INFO, "stopped");
  }
  else if (!strcmp(cmd, SoundCom::PAUSE)) {
    audioPlayer.pause();
    uartController.send(SoundCom::INFO, "paused");
  }
  else if (!strcmp(cmd, SoundCom::RESUME)) {
    audioPlayer.resume();
    uartController.send(SoundCom::INFO, "resumed");
  }
  else if (!strcmp(cmd, SoundCom::VOLUME)) {
    audioPlayer.setVolume(atoi(params));
    uartController.send(SoundCom::INFO, "volume set");
  }
  else if (!strcmp(cmd, SoundCom::START_MAINTENANCE)) {
    maintenanceController.start();
    uartController.send(SoundCom::INFO, "maintenance started");
  }
  else if (!strcmp(cmd, SoundCom::STOP_MAINTENANCE)) {
    maintenanceController.stop();
    trackManager.setup();
    uartController.send(SoundCom::INFO, "stopped maintenance");
  }
  else if (!strcmp(cmd, SoundCom::START_RECORDING)) {
    audioPlayer.stop();
    const char* path = (params && strlen(params) > 0) ? params : "/rec.wav";
    if (microphoneController.startRecording(path)) {
      uartController.send(SoundCom::INFO, "recording started");
    }
    else {
      uartController.send(SoundCom::ERROR, "cannot start recording");
    }
  }
  else if (!strcmp(cmd, SoundCom::STOP_RECORDING)) {
    if (microphoneController.isRecording()) {
      microphoneController.stop();
      trackManager.setup();
      uartController.send(SoundCom::INFO, "recording stopped");
    }
    else {
      uartController.send(SoundCom::INFO, "not recording");
    }
  }
  else if (!strcmp(cmd, SoundCom::START_LISTENING)) {
    audioPlayer.stop();
    microphoneController.stop();
    bool ok = microphoneController.listen([this](const AudioAnalysis& data) {
      char buf[32];
      snprintf(buf, sizeof(buf), "%.1f", data.pitchHz);
      uartController.send(SoundCom::PITCH_LISTENING, buf);
      LOG("Pitch: %.1f Hz (vol=%d)", data.pitchHz, data.peakVolume);
    });
    uartController.send(ok ? SoundCom::INFO : SoundCom::ERROR, ok ? "listening started" : "cannot start listening");
  }
  else if (!strcmp(cmd, SoundCom::STOP_LISTENING)) {
    if (microphoneController.isListening()) {
      microphoneController.stop();
      trackManager.setup();
      uartController.send(SoundCom::INFO, "listening stopped");
    }
    else {
      uartController.send(SoundCom::INFO, "not listening");
    }
  }
}
