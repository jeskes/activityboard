#pragma once

#include <base/base.h>

/* client-id of this gadget */
inline constexpr ClientId GRIDGADGET_ID = 14;

inline constexpr uint8_t COL_INDICATORS_ID = GADGET_EXPANSION_ID;
inline constexpr uint8_t ENTER_BUTTON_PIN = 6;
inline constexpr uint8_t CHALLENGE_BUTTON_PIN = 7;

inline constexpr uint8_t ROW_INDICATORS_ID = GADGET_EXPANSION_ID0;
inline constexpr uint8_t CHALLENGE_LED_PIN = 7;

/* irq pins */
inline constexpr uint8_t BUTTONS_IRQ = 20;
inline constexpr uint8_t CORE_STATUS_IRQ = 21;

/* noise pin for random */
inline constexpr uint8_t NOISE_PIN = 2;

/* image identifiers */
inline constexpr ImagePath STARTUP_IMAGE = "images/startup.jpg";

/* sound identifiers */
inline constexpr TrackPath STARTUP_TRACK = "startup.mp3";

/* grid */
inline constexpr size_t GRID_COLS = 6;
inline constexpr size_t GRID_ROWS = 5;

/* I2C */
inline constexpr uint8_t I2C_SDA = 3;
inline constexpr uint8_t I2C_SCL = 4;
inline constexpr uint8_t I2C_IRQ = 1;

/* rc522 module pins */
inline constexpr uint8_t RC522_MOSI = 5;
inline constexpr uint8_t RC522_MISO = 6;
inline constexpr uint8_t RC522_SCK = 7;
inline constexpr uint8_t RC522_SS = 8;
inline constexpr uint8_t RC522_RST = 10;

/* joystick pins */
inline constexpr uint8_t JOYSTICK_X = 0;
inline constexpr uint8_t JOYSTICK_Y = 2;

/* input extension */
namespace GridGadgetInput {
inline constexpr Input ENTER_SELECTION = StdInput::CUSTOM + 0;
inline constexpr Input START_CHALLENGE = StdInput::CUSTOM + 1;
inline constexpr Input PREV_COL = StdInput::CUSTOM + 2;
inline constexpr Input NEXT_COL = StdInput::CUSTOM + 3;
inline constexpr Input PREV_ROW = StdInput::CUSTOM + 4;
inline constexpr Input NEXT_ROW = StdInput::CUSTOM + 5;
}  // namespace GridGadgetInput

/* statemachine */
enum class PlayingState {
  INITIAL,
  CHALLENGE_STARTING,
  CHALLENGE_STARTED,
};

/* automatically close challenge after 1 min */
inline constexpr unsigned long CHALLENGE_TIMEOUT = 60000;
