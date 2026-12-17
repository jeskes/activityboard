#include "base.h"

#ifdef ARDUINO_ARCH_ESP32
/*
#include "hal/i2c_ll.h"
#include "soc/i2c_struct.h"
*/
#endif

ActivityBoard activityBoard;

/* ========================================================================= */
/*                                                                    master */
/* ========================================================================= */

void ActivityBoard::setupMaster(uint8_t sda, uint8_t scl) {
  activityLogger.setup();
  LOG("initialize wire as gadget (master).");
#if defined(ARDUINO_ARCH_ESP32)
  clearI2CBus(sda, scl);
  if (!Wire.begin(sda, scl, WIRE_SPEED)) {
    LOG("failed to initialize wire.");
  }
  else {
    LOG("Wire initialized for gadget (master).");
  }
#else
  clearI2CBus(sda, scl);
  Wire.begin();
  // Wire.setTimeout(50);
  LOG("Wire initialized for gadget (master).");
#endif
  Wire.setClock(WIRE_SPEED);
}

/* ========================================================================= */
/*                                                                     slave */
/* ========================================================================= */

void ActivityBoard::setupSlave(uint8_t module, uint8_t sda, uint8_t scl) {
  activityLogger.setup();
  LOG("initialize wire as peripherical service (module=%d).", module);
#if defined(ARDUINO_ARCH_ESP32)
  int trials = 40;
  bool success = false;
  LOG("initialize wire using sda=%d, scl=%d", sda, scl);
  while (trials && !(success = Wire.begin(module, sda, scl, WIRE_SPEED))) {
    delay(50);
    trials--;
  }
  if (success) {
    Wire.setTimeout(50);
    LOG("wire initialized for peripherical slave %d.", module);
  }
  else {
    LOG("wire initialization failed.");
  }
#else
  Wire.begin(module);
  Wire.setTimeout(50);
  LOG("wire initialized for peripherical slave %d.", module);
#endif
}

void ActivityBoard::clearI2CBus(uint8_t sda, uint8_t scl) {
  LOG("clear I2C bus at (%d,%d).", sda, scl);
  pinMode(sda, INPUT_PULLUP);
  pinMode(scl, OUTPUT);

  for (int i = 0; i < 9; i++) {
    digitalWrite(scl, LOW);
    delayMicroseconds(5);
    digitalWrite(scl, HIGH);
    delayMicroseconds(5);
    if (digitalRead(sda) == HIGH) {
      break;
    }
  }

  pinMode(sda, OUTPUT);
  digitalWrite(sda, LOW);  // SDA auf LOW
  delayMicroseconds(5);
  digitalWrite(scl, HIGH);  // SCL auf HIGH
  delayMicroseconds(5);
  digitalWrite(sda, HIGH);  // SDA von LOW auf HIGH ziehen (= I2C STOP)
  delayMicroseconds(5);
  pinMode(sda, INPUT_PULLUP);  // Wieder als Input freigeben

  LOG("cleared I2C bus at (%d,%d) with levels SDA=%d, SCL=%d", sda, scl, digitalRead(sda), digitalRead(scl));
}
