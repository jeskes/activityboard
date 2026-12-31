#pragma once

#include <uart/uartcontroller.h>

namespace SoundCom {
inline constexpr StreamCommand INFO = "INFO";
inline constexpr StreamCommand ERROR = "ERROR";
inline constexpr StreamCommand PLAY = "PLAY";
inline constexpr StreamCommand PLAYING = "PLAYING";
inline constexpr StreamCommand PAUSE = "PAUSE";
inline constexpr StreamCommand RESUME = "RESUME";
inline constexpr StreamCommand STOP = "STOP";
inline constexpr StreamCommand VOLUME = "VOLUME";
inline constexpr StreamCommand START_RECORDING  = "START_RECORDING";
inline constexpr StreamCommand STOP_RECORDING  = "STOP_RECORDING";
inline constexpr StreamCommand START_LISTENING  = "START_LISTENING";
inline constexpr StreamCommand STOP_LISTENING  = "STOP_LISTENING";
inline constexpr StreamCommand PITCH_LISTENING  = "PITCH_LISTENING";
inline constexpr StreamCommand START_MAINTENANCE = "START_MAINTENANCE";
inline constexpr StreamCommand STOP_MAINTENANCE = "STOP_MAINTENANCE";
};  // namespace SoundCom
