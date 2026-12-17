#ifdef AB_NFCCONTROLLER
#include "nfccontroller.h"

#include <base/base.h>

NfcController::NfcController(uint8_t rst)
    : mfrc522(rst),
      currentUID{0},
      currentUIDLength(0),
      uid{0} {
}

NfcController::NfcController(uint8_t ss, uint8_t rst)
    : mfrc522(ss, rst),
      currentUID{0},
      currentUIDLength(0),
      uid{0} {
}

bool NfcController::setup() {
  LOG("initialize mfrc522...");

  delay(200);
  mfrc522.PCD_Init();
  delay(200);

  byte v = mfrc522.PCD_ReadRegister(mfrc522.VersionReg);
  byte tx = mfrc522.PCD_ReadRegister(mfrc522.TxControlReg);

  bool success = (v != 0x00 && v != 0xFF && (tx & 0x03) == 0x03);
  LOG("mfrc522 check: success=%d, version=0x%02X, TxControlReg=0x%02X", success, v, tx);

  return success;
}

RfidId NfcController::loop() {
  RfidId rfidId = nullptr;

  static unsigned long lastHealthCheck = 0;
  if (millis() - lastHealthCheck > 2000) {
    lastHealthCheck = millis();
    byte tx = mfrc522.PCD_ReadRegister(mfrc522.TxControlReg);
    if ((tx & 0x03) != 0x03) {
      LOG("mfrc522 antenna off (0x%02X) -> re-initializing!", tx);
      mfrc522.PCD_Init();
    }
  }

  if (millis() - lastCheckTime > 250) {
    lastCheckTime = millis();

    // checking twice : a card might just respond to second call
    bool cardPresent = mfrc522.PICC_IsNewCardPresent() || mfrc522.PICC_IsNewCardPresent();

    if (cardPresent && mfrc522.PICC_ReadCardSerial()) {
      missingCount = 0;

      if (mfrc522.uid.size != currentUIDLength || memcmp(mfrc522.uid.uidByte, currentUID, mfrc522.uid.size) != 0) {
        currentUIDLength = mfrc522.uid.size;
        memcpy(currentUID, mfrc522.uid.uidByte, mfrc522.uid.size);
        activityLogger.tohex(currentUID, currentUIDLength, uid);
        LOG("found new card: uid=%s", uid);
        rfidId = uid;
      }

      mfrc522.PCD_StopCrypto1();
    }
    else {
      if (currentUIDLength > 0) {
        missingCount++;
        if (missingCount >= 3) {
          LOG("card removed");
          currentUIDLength = 0;
          memset(currentUID, 0, sizeof(currentUID));
          missingCount = 0;
        }
      }
    }
  }

  return rfidId;
}
#endif
