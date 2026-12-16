#pragma once

#include <base/base.h>

/* client-id of this gadget */
inline constexpr ClientId GRIDGADGET_ID = 14;

inline constexpr uint8_t COL_BUTTONS_ID = GADGET_EXPANSION_ID;
inline constexpr uint8_t ROW_BUTTONS_ID = GADGET_EXPANSION_ID0;
inline constexpr uint8_t COL_INDICATORS_ID = GADGET_EXPANSION_ID1;
inline constexpr uint8_t ROW_INDICATORS_ID = GADGET_EXPANSION_ID2;

/* irq pins */
inline constexpr uint8_t CORE_STATUS_IRQ = 2;
inline constexpr uint8_t BUTTON_EXPANSIONS_IRQ = 3;

/* image identifiers */
inline constexpr ImagePath STARTUP_IMAGE = "images/startup.jpg";

/* sound identifiers */
inline constexpr TrackPath STARTUP_TRACK = "startup.mp3";

/* grid */
inline constexpr size_t GRID_COLS = 6;
inline constexpr size_t GRID_ROWS = 5;

/* rc522 module pins */
inline constexpr uint8_t RC522_RST = 9;
inline constexpr uint8_t RC522_SS = 10;
inline constexpr uint8_t RC522_MOSI = 11;
inline constexpr uint8_t RC522_MISO = 12;
inline constexpr uint8_t RC522_SCK = 13;
