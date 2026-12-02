#include <modules/coreclient.h>
#include <modules/gadget.h>
#include <nfc/nfccontroller.h>

#include "categoryswitch.h"
#include "inputcontroller.h"
#include "ledcontroller.h"

class MusicGadget : public GadgetBase, public CoreStatusHandler {
 public:
  MusicGadget();

  void setup();
  void loop();

  void handleInput(Input in);
  void handleCoreStatus(CoreStatus status) override;

 private:
  ActivityCoreClient core;
  NfcController nfc;
  InputController inputController;
  CategorySwitch categorySwitch;
  LedController ledController;

  bool playing;
  bool wasPlaying;
  unsigned long notPlayingSince;

  bool stopAll;
  void reset(bool playTrack);

  void start();
  void startAutoplay();
  void startFastAutoplay();
  void repeat();
  void next();
  void stop();

  MusicCategory category;
  void onCategoryChanged(MusicCategory category);

  PlayingMode mode;
  bool paused;
  bool autoPlayTeaser;
  char lastRfid[RFID_BUFFER_SIZE];

  int sequential[CATEGORY_COUNT];
  unsigned long selectionTimeout;

  void playTrack();
  void playRfidTrack(RfidId rfid);
  void togglePaused();
};
