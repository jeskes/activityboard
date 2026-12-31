#include "microphonecontroller.h"

#include <base/base.h>

#include "const.h"
#include "driver/i2s_std.h"

static constexpr uint32_t REC_SAMPLE_RATE = 16000;
static constexpr uint32_t MAX_REC_DURATION_MS = 60000;  // Sicherheits-Timeout: 60s
static constexpr uint8_t GAIN_SHIFT = 14;               // Lautstärke-Anpassung INMP441

static i2s_chan_handle_t rx_handle = nullptr;

MicrophoneController::MicrophoneController(SDFS& sd)
    : sd(sd),
      recording(false),
      dataBytesWritten(0),
      startTimeMs(0) {
}

void MicrophoneController::setup() {
  setHardwareMode(false);
  LOG("recording controller initialized");
}

bool MicrophoneController::isRecording() const {
  return recording;
}

bool MicrophoneController::startRecording(const char* path) {
  if (recording) {
    LOG("already recording");
    return false;
  }

  if (!path || strlen(path) == 0) {
    LOG("invalid recording path");
    return false;
  }

  // 1. Hardware umschalten & BUSY setzen
  signalBusy(true);
  setHardwareMode(true);
  delay(100);

  // 2. Datei auf SD vorbereiten
  if (sd.exists(path)) {
    sd.remove(path);
  }

  recFile = sd.open(path, FILE_WRITE);
  if (!recFile) {
    LOG("failed to open file for recording: path=%s", path);
    setHardwareMode(false);
    signalBusy(false);
    return false;
  }

  uint8_t emptyHeader[44] = {0};
  recFile.write(emptyHeader, 44);
  dataBytesWritten = 0;

  // 3. Neuen I2S RX-Kanal erstellen
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  esp_err_t err = i2s_new_channel(&chan_cfg, nullptr, &rx_handle);
  if (err != ESP_OK) {
    LOG("i2s_new_channel failed: err=%d", err);
    recFile.close();
    setHardwareMode(false);
    signalBusy(false);
    return false;
  }

  // 4. Standard-I2S-Modus für das INMP441 konfigurieren
  i2s_std_config_t std_cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(REC_SAMPLE_RATE),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
      .gpio_cfg =
          {
              .mclk = I2S_GPIO_UNUSED,
              .bclk = (gpio_num_t)AUDIO_BCLK,
              .ws = (gpio_num_t)AUDIO_LRC,
              .dout = I2S_GPIO_UNUSED,
              .din = (gpio_num_t)AUDIO_DIN,
              .invert_flags =
                  {
                      .mclk_inv = false,
                      .bclk_inv = false,
                      .ws_inv = false,
                  },
          },
  };
  // Da L/R am INMP441 auf GND liegt, explizit den linken Slot wählen
  std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

  err = i2s_channel_init_std_mode(rx_handle, &std_cfg);
  if (err != ESP_OK) {
    LOG("i2s_channel_init_std_mode failed: err=%d", err);
    i2s_del_channel(rx_handle);
    rx_handle = nullptr;
    recFile.close();
    setHardwareMode(false);
    signalBusy(false);
    return false;
  }

  i2s_channel_enable(rx_handle);

  recording = true;
  startTimeMs = millis();
  LOG("recording started: path=%s", path);
  return true;
}

void MicrophoneController::loop() {
  if (!recording || !rx_handle) {
    return;
  }

  if (millis() - startTimeMs >= MAX_REC_DURATION_MS) {
    LOG("max recording duration reached - stopping automatically");
    stopRecording();
    return;
  }

  int32_t rawSamples[256];
  int16_t pcm16Samples[256];
  size_t bytesRead = 0;

  esp_err_t err = i2s_channel_read(rx_handle, rawSamples, sizeof(rawSamples), &bytesRead, 10);
  if (err == ESP_OK && bytesRead > 0) {
    int samplesRead = bytesRead / 4;

    for (int i = 0; i < samplesRead; i++) {
      int32_t val = rawSamples[i] >> GAIN_SHIFT;
      if (val > 32767)
        val = 32767;
      if (val < -32768)
        val = -32768;
      pcm16Samples[i] = (int16_t)val;
    }

    size_t written = recFile.write((uint8_t*)pcm16Samples, samplesRead * 2);
    dataBytesWritten += written;
  }
}

void MicrophoneController::stopRecording() {
  if (!recording) {
    return;
  }

  recording = false;

  // 1. Neuen I2S-Kanal sauber deaktivieren und löschen
  if (rx_handle) {
    i2s_channel_disable(rx_handle);
    i2s_del_channel(rx_handle);
    rx_handle = nullptr;
  }

  // 2. WAV-Header vervollständigen & Datei schließen
  if (recFile) {
    writeWavHeader(dataBytesWritten);
    recFile.close();
  }

  // 3. Hardware zurück auf Wiedergabe & BUSY freigeben
  setHardwareMode(false);
  signalBusy(false);

  LOG("recording stopped: bytes=%u", dataBytesWritten);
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

void MicrophoneController::setHardwareMode(bool recordMode) {
  if (recordMode) {
    digitalWrite(AUDIO_CTRL, LOW);  // Verstärker AUS
    digitalWrite(MIC_CTRL, HIGH);   // Mikrofon AN
  }
  else {
    digitalWrite(MIC_CTRL, LOW);     // Mikrofon AUS
    digitalWrite(AUDIO_CTRL, HIGH);  // Verstärker AN
  }
}

void MicrophoneController::signalBusy(bool busy) {
  digitalWrite(AUDIO_BUSY, busy ? LOW : HIGH);
}