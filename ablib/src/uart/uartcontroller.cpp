#if defined(AB_UARTCONTROLLER)
#include "uartcontroller.h"

#include "../base/base.h"

StreamController::StreamController(Stream& stream)
    : stream(stream) {
}

void StreamController::setHandler(StreamCommandHandler* handler) {
  this->handler = handler;
}

void StreamController::loop() {
  while (stream.available()) {
    char c = (char)stream.read();
    lastReadTime = millis();

    if (c == '\n' || c == '\r') {
      if (bufferIndex > 0) {
        dispatchCommand();
      }
    }
    else if (bufferIndex < STREAM_COMMAND_BUFFER_SIZE - 1) {
      buffer[bufferIndex++] = c;
    }
  }

  if (bufferIndex > 0 && (millis() - lastReadTime >= 15)) {
    dispatchCommand();
  }
}

void StreamController::dispatchCommand() {
  buffer[bufferIndex] = '\0';
  bufferIndex = 0;

  if (!handler || strlen(buffer) == 0) {
    return;
  }

  char* separator = strchr(buffer, ':');
  if (separator != nullptr) {
    *separator = '\0';
    const char* cmd = buffer;
    const char* params = separator + 1;
    while (*params == ' ') {
      params++;
    }
    handler->handleStreamCommand(cmd, params);
  }
  else {
    handler->handleStreamCommand(buffer, "");
  }
}

UartController::UartController(HardwareSerial& serial)
    : StreamController(serial) {
}

void UartController::setup(int8_t rx, int8_t tx) {
  getSerial().begin(115200, SERIAL_8N1, rx, tx);
  LOG("uart controller initialized; rx=%d, tx=%d", rx, tx);
}

void UartController::send(StreamCommand cmd, const char* params) {
  char buffer[STREAM_COMMAND_BUFFER_SIZE];
  const char* args = params ? params : "";
  snprintf(buffer, STREAM_COMMAND_BUFFER_SIZE, "%s:%s", cmd, args);
  getSerial().println(buffer);
}
#endif