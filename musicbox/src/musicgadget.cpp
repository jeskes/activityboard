#include "musicgadget.h"

#include <SPI.h>

#include "const.h"

MusicGadget::MusicGadget()
    : core(MUSICGADGET_ID),
      nfc(RC522_RST),
      ledController(categorySwitch.pcf8574),
      mode(PlayingMode::INITIAL),
      paused(false),
      autoPlayTeaser(false),
      lastRfid{0},
      sequential{0},
      selectionTimeout(0) {
}

void MusicGadget::setup() {
  GadgetBase::setup(0xFF);

  SPI.begin();

  bool success = true;
  success &= nfc.setup();

  core.setup(CORE_STATUS_IRQ);
  categorySwitch.setup();
  ledController.setup();
  inputController.setup();

  core.setStatusHandler(this);

  category = categorySwitch.get();
  LOG("got category: category=%d", category);
  reset(true);

  ledController.indicateStatus(success);
  LOG("Music Gadget started: category=%d, success=%d", category, success);
}

void MusicGadget::loop() {
  GadgetBase::loop();

  core.loop();

  RfidId rfid = nfc.loop();
  if (rfid) {
    playRfidTrack(rfid);
  }
  else {
    Input input = inputController.get();
    handleInput(input);
  }

  MusicCategory cat = categorySwitch.loop();
  if (cat != CATEGORY_UNDEF) {
    onCategoryChanged(cat);
  }

  if (!playing) {
    if (wasPlaying) {
      notPlayingSince = millis();
    }
    else if (notPlayingSince && millis() > notPlayingSince + NOTPLAYING_RESET_TIMEOUT) {
      reset(false);
    }
  }

  wasPlaying = playing;
  ledController.update(playing, paused, mode, category);

  if (selectionTimeout && millis() > selectionTimeout) {
    selectionTimeout = 0;
    next();
  }

  if (stopAll) {
    LOG("stop all");
    stopAll = false;
    stop();
  }
}

void MusicGadget::handleInput(Input input) {
  switch (input) {
    case StdInput::START:
      start();
      break;
    case MusicgadgetInput::START_AUTOPLAY:
      startAutoplay();
      break;
    case MusicgadgetInput::START_FAST_AUTOPLAY:
      startFastAutoplay();
      break;
    case StdInput::REPEAT:
      repeat();
      break;
    case StdInput::NEXT:
      next();
      break;
    case StdInput::STOP:
      stop();
      break;
    default:
      if (input > 0 && input <= 10) {
        if (mode == PlayingMode::INITIAL) {
          mode = PlayingMode::SEQUENTIAL;
        }
        sequential[category] = input - 1;
        playTrack();
      }
      break;
  }
}

void MusicGadget::reset(bool playTrack) {
  LOG("reset");
  paused = false;
  notPlayingSince = 0;
  mode = PlayingMode::INITIAL;
  autoPlayTeaser = false;
  *lastRfid = 0;
  selectionTimeout = 0;

  char buffer[ID_BUFFER_SIZE];
  sprintf(buffer, "@category-image-%01d", category);
  core.displayImage(buffer);

  if (playTrack) {
    sprintf(buffer, "@category-track-%01d", category);
    core.playTrack(buffer);
    playing = true;
  }
}

void MusicGadget::start() {
  LOG("start");
  switch (mode) {
    case PlayingMode::INITIAL:
      mode = PlayingMode::SELECTION;
      sequential[category] = 0;
      break;
    case PlayingMode::SELECTION:
      selectionTimeout = 0;
      mode = PlayingMode::SEQUENTIAL;
      break;
    case PlayingMode::SEQUENTIAL:
    case PlayingMode::FAST_AUTOPLAY:
    case PlayingMode::RFIDPLAY:
      togglePaused();
      return;
    case PlayingMode::AUTOPLAY:
      if (!autoPlayTeaser) {
        togglePaused();
        return;
      }
      autoPlayTeaser = false;
      break;
  }
  playTrack();
}

void MusicGadget::startAutoplay() {
  LOG("autoplay");
  if (mode == PlayingMode::INITIAL) {
    mode = PlayingMode::AUTOPLAY;
    sequential[category] = 0;
    autoPlayTeaser = true;
    playTrack();
  }
}

void MusicGadget::startFastAutoplay() {
  LOG("fastautoplay");
  if (mode == PlayingMode::INITIAL) {
    mode = PlayingMode::FAST_AUTOPLAY;
    sequential[category] = 0;
    playTrack();
  }
}

void MusicGadget::repeat() {
  LOG("repeat");
  switch (mode) {
    case PlayingMode::INITIAL:
      break;
    case PlayingMode::SELECTION:
    case PlayingMode::SEQUENTIAL:
    case PlayingMode::FAST_AUTOPLAY:
      playTrack();
      break;
    case PlayingMode::AUTOPLAY:
      autoPlayTeaser = true;
      playTrack();
      break;
    case PlayingMode::RFIDPLAY:
      playRfidTrack(lastRfid);
      break;
  }
}

void MusicGadget::next() {
  LOG("next");
  switch (mode) {
    case PlayingMode::INITIAL:
      break;
    case PlayingMode::SELECTION:
    case PlayingMode::SEQUENTIAL:
      mode = PlayingMode::SELECTION;
	  selectionTimeout = 0;
      sequential[category]++;
      playTrack();
      break;
    case PlayingMode::AUTOPLAY:
      sequential[category]++;
      autoPlayTeaser = true;
      playTrack();
      break;
    case PlayingMode::FAST_AUTOPLAY:
      sequential[category]++;
      playTrack();
      break;
    case PlayingMode::RFIDPLAY:
      stop();
      break;
  }
}

void MusicGadget::stop() {
  LOG("stop");
  core.stopSound();
  playing = false;
  reset(false);
}

void MusicGadget::playTrack() {
  paused = false;
  char folder[10];
  sprintf(folder, "%02d", CATEGORY_FOLDERS[category]);
  if (mode == PlayingMode::SELECTION || autoPlayTeaser) {
    strcat(folder, "/teaser");
  }

  LOG("play track: category=%d, sequential=%d, folder=%s", category, sequential[category], folder);
  char path[ID_BUFFER_SIZE];
  sprintf(path, "/%s/#%d", folder, sequential[category]);

  SoundControl soundControl(SoundControl::DISPLAY_INFO);
  core.playTrack(path, soundControl);

  playing = true;
}

void MusicGadget::playRfidTrack(RfidId rfid) {
  mode = PlayingMode::RFIDPLAY;
  strcpy(lastRfid, rfid);
  char path[ID_BUFFER_SIZE];
  sprintf(path, "@rfid-track-%s", rfid);
  core.playTrack(path, SoundControl(SoundControl::DISPLAY_INFO));
  playing = true;
}

void MusicGadget::onCategoryChanged(MusicCategory category) {
  LOG("category changed: category=%d", category);
  this->category = category;
  reset(true);
}

void MusicGadget::togglePaused() {
  if (paused) {
    core.resumeTrack();
  }
  else {
    core.pauseTrack();
  }
  paused = !paused;
  playing = !paused;
}

void MusicGadget::handleCoreStatus(CoreStatus coreStatus) {
  playing = coreStatus.playerState == PlayerState::PLAYING;
  if (!playing) {
    /* playing stopped or paused */
    switch (mode) {
      case PlayingMode::INITIAL:
        break;
      case PlayingMode::SELECTION:
        LOG("track stopped in selection");
        if (!selectionTimeout) {
          selectionTimeout = millis() + SELECTION_TIMEOUT;
          LOG("set selection timeout");
        }
        break;
      case PlayingMode::SEQUENTIAL:
        LOG("track stopped/paused in sequential: paused=%d", paused);
        if (!paused) {
          mode = PlayingMode::SELECTION;
          next();
        }
        break;
      case PlayingMode::AUTOPLAY:
        LOG("track stopped/paused in autoplay: paused=%d", paused);
        if (!paused) {
          if (autoPlayTeaser) {
            autoPlayTeaser = false;
            playTrack();
          }
          else {
            next();
          }
        }
        break;
      case PlayingMode::FAST_AUTOPLAY:
        LOG("track stopped/paused in fast autoplay: paused=%d", paused);
        if (!paused) {
          next();
        }
        break;
      case PlayingMode::RFIDPLAY:
        if (!paused) {
          mode = PlayingMode::INITIAL;
        }
        break;
    }
  }

  if (coreStatus.control.has(CoreControl::STOP_ALL)) {
    stopAll = true;
  }

  handleInput(coreStatus.webState.input);
}
