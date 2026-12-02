#pragma once

#include <base/base.h>

/* client-id of this gadget */
inline constexpr ClientId MUSICGADGET_ID = 13;

/* core status irq */
inline constexpr uint8_t CORE_STATUS_IRQ = 2;

/* category switch */
inline constexpr uint8_t CATEGORY_SWITCH_IRQ = 3;
inline constexpr uint8_t CATEGORY_SWITCH_ID = GADGET_EXPANSION_ID1;

/* led controller pins at category switch expansion */
inline constexpr uint8_t LED_BUSY_INDICATOR = 4;
inline constexpr uint8_t LED_SELECTION_INDICATOR = 5;
inline constexpr uint8_t LED_AUTOPLAY_INDICATOR = 6;
inline constexpr uint8_t LED_FAST_AUTOPLAY_INDICATOR = 7;

/* button pins */
inline constexpr uint8_t START_BUTTON = 5;
inline constexpr uint8_t REPEAT_BUTTON = 6;
inline constexpr uint8_t NEXT_BUTTON = 7;
inline constexpr uint8_t STOP_BUTTON = 8;

/* rc522 module pins */
inline constexpr uint8_t RC522_RST = 9;
inline constexpr uint8_t RC522_SS = 10;
inline constexpr uint8_t RC522_MOSI = 11;
inline constexpr uint8_t RC522_MISO = 12;
inline constexpr uint8_t RC522_SCK = 13;

/* reset timeout after not playing anymore */
inline constexpr unsigned long NOTPLAYING_RESET_TIMEOUT = 15000;

/* music categories */
using MusicCategory = uint8_t;
inline constexpr MusicCategory CATEGORY_UNDEF = 0xFF;

inline constexpr uint8_t CATEGORY_COUNT = 4;
inline constexpr uint8_t CATEGORY_FOLDERS[CATEGORY_COUNT] = {30, 31, 32, 33};

/* input extension */
namespace MusicgadgetInput {
inline constexpr Input START_AUTOPLAY = StdInput::CUSTOM + 0;
inline constexpr Input START_FAST_AUTOPLAY = StdInput::CUSTOM + 1;
}  // namespace MusicgadgetInput

/* playing mode */

enum class PlayingMode {
  INITIAL,
  SELECTION,
  SEQUENTIAL,
  AUTOPLAY,
  FAST_AUTOPLAY,
  RFIDPLAY,
};

/* automatically proceed when in selection mode */
inline constexpr unsigned long SELECTION_TIMEOUT = 5000;
