#pragma once

#include <Arduino.h>

#include "const.h"
#include "driver/gpio.h"
#include "driver/i2s_std.h"

class I2SBus {
 public:
  static constexpr uint32_t SAMPLE_RATE = 16000;

  static bool begin() {
    if (initialized)
      return true;

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 12;
    chan_cfg.dma_frame_num = 512;
    chan_cfg.auto_clear = true;  // Sendet Stille, wenn kein Track läuft

    if (i2s_new_channel(&chan_cfg, &txHandle, &rxHandle) != ESP_OK) {
      return false;
    }

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg =
            {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = (gpio_num_t)AUDIO_BCLK,  // GPIO 1
                .ws = (gpio_num_t)AUDIO_LRC,     // GPIO 3
                .dout = (gpio_num_t)AUDIO_DIN,   // GPIO 0
                .din = (gpio_num_t)MIC_SD,       // GPIO 2
                .invert_flags = {false, false, false},
            },
    };
    std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_BOTH;

    if (i2s_channel_init_std_mode(txHandle, &std_cfg) != ESP_OK)
      return false;
    if (i2s_channel_init_std_mode(rxHandle, &std_cfg) != ESP_OK)
      return false;

    i2s_channel_enable(txHandle);
    i2s_channel_enable(rxHandle);

    initialized = true;
    return true;
  }

  static i2s_chan_handle_t tx() {
    return txHandle;
  }
  static i2s_chan_handle_t rx() {
    return rxHandle;
  }

 private:
  static inline bool initialized = false;
  static inline i2s_chan_handle_t txHandle = nullptr;
  static inline i2s_chan_handle_t rxHandle = nullptr;
};
