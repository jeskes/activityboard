#include <modules/coreclient.h>
#include <modules/gadget.h>
#include <nfc/nfccontroller.h>

#include "categoryswitch.h"
#include "inputcontroller.h"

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

  uint8_t category;
  void onCategoryChanged(MusicCategory category);

  enum class Mode {
    INITIAL,
    SELECTION,
    SEQUENTIAL,
    AUTOPLAY,
	FAST_AUTOPLAY,
  };

  Mode mode;
  bool paused;
  bool autoPlayTeaser;

  int sequential[CATEGORY_COUNT];
  unsigned long selectionTimeout;

  void playTrack();
  void playRfidTrack(RfidId rfid);
};
