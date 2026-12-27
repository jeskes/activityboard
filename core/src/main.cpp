#include <TaskScheduler.h>
#include <WiFi.h>

#include "const.h"
#include "coreservice.h"

CoreService coreService;
static bool startup = true;

void setup() {
  WiFi.mode(WIFI_OFF);
  btStop();

  coreService.setup();
}

void loop() {
  if (startup) {
    coreService.display.startVideo("/10/videos/noddy.mjpeg", 0, 0, 20, false, [] {
      delay(500);
      coreService.display.drawImage(STARTUP_IMAGE);
    });
    startup = false;
  }
  coreService.loop();
}
