/*
 * app.cpp — top-level Sound Board behaviour (state machine + wiring).
 */
#include "app.h"
#include "config.h"
#include "board_audio.h"
#include "storage.h"
#include "recorder.h"
#include "player.h"
#include "buttons.h"
#include "leds.h"

enum AppState { ST_IDLE, ST_RECORDING };
static AppState state = ST_IDLE;
static int8_t recButton = -1;

// Per-button flag: did this press reach the hold threshold? A release without a
// hold is a tap (play); a release of the hold that started recording saves.
static bool reachedHold[NUM_BUTTONS];

// Taps on a button are ignored until this time — swallows the mechanical release
// bounce right after a recording, which would otherwise read as a phantom tap.
static uint32_t ignoreTapUntil[NUM_BUTTONS];
#define POST_RECORD_LOCKOUT_MS 350

// Last time each button started playing — used to reject bounce re-triggers while
// still allowing intentional rapid re-taps (which restart the sound).
static uint32_t lastPlayMs[NUM_BUTTONS];

static void onButton(uint8_t index, ButtonEvent event) {
  switch (event) {
    case BTN_PRESS:
      reachedHold[index] = false;
      break;

    case BTN_HOLD:
      reachedHold[index] = true;
      Serial.printf("[btn] HOLD %u (state=%d)\n", index, state);
      if (state == ST_IDLE) {
        // Begin recording this button.
        playerStopAll();               // free the speaker for the mic
        ledsRecording();
        ledsUpdate();
        audioPlayTone(TONE_FREQ_HZ, TONE_MS, TONE_AMPLITUDE);
        if (recorderStart(index)) {    // drains the tone, then records
          state = ST_RECORDING;
          recButton = index;
          Serial.printf("[rec] start %u\n", index);
        } else {
          ledsIdle();                  // open failed; stay idle
          Serial.printf("[rec] start FAILED %u\n", index);
        }
      }
      // If already recording another button, ignore this hold.
      break;

    case BTN_RELEASE:
      Serial.printf("[btn] RELEASE %u (state=%d hold=%d)\n", index, state, reachedHold[index]);
      if (state == ST_RECORDING && index == recButton) {
        recorderStop();                // finalize + save this button's WAV
        state = ST_IDLE;
        recButton = -1;
        ignoreTapUntil[index] = millis() + POST_RECORD_LOCKOUT_MS;
        ledsIdle();
        Serial.printf("[rec] saved %u\n", index);
      } else if (!reachedHold[index]) {
        // A tap: play this button's sound, rejecting bounce re-triggers.
        uint32_t now = millis();
        if (now < ignoreTapUntil[index]) {
          // post-record release bounce — ignore
        } else if (now - lastPlayMs[index] < REPLAY_MIN_MS) {
          // contact-bounce double tap — ignore
        } else if (storageHasSound(index)) {
          playerPlay(index);
          ledsPlay();
          lastPlayMs[index] = now;
          Serial.printf("[play] %u\n", index);
        }
      }
      reachedHold[index] = false;
      break;
  }
}

bool appBegin() {
  ledsBegin();
  if (!audioBegin()) return false;
  storageBegin();
  playerBegin();
  buttonsBegin(onButton);
  ledsIdle();
  return true;
}

#ifdef SB_DEBUG
// Temporary serial harness to exercise record/playback without the wired matrix:
//   'A'..'I' = record buttons 0..8 for 3 s   |   '1'..'9' = play buttons 0..8
#include "FS.h"
#include "SD_MMC.h"
static void appDebugSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c >= '1' && c <= '9') {
    uint8_t idx = c - '1';
    if (storageHasSound(idx)) { playerPlay(idx); ledsPlay(); Serial.printf("play %u\n", idx); }
    else Serial.printf("btn %u empty\n", idx);
  } else if (c >= 'A' && c <= 'I') {
    uint8_t idx = c - 'A';
    Serial.printf("recording btn %u for 3 s (make noise)...\n", idx);
    playerStopAll();
    ledsRecording(); ledsUpdate();
    audioPlayTone(TONE_FREQ_HZ, TONE_MS, TONE_AMPLITUDE);
    if (recorderStart(idx)) {
      uint32_t until = millis() + 3000;
      while (millis() < until) recorderUpdate();
      recorderStop();
      File f = SD_MMC.open(storageSoundPath(idx), FILE_READ);
      Serial.printf("saved %s (%d bytes)\n", storageSoundPath(idx), f ? f.size() : -1);
      if (f) f.close();
    } else {
      Serial.println("record start failed");
    }
    ledsIdle();
  }
}
#endif

void appLoop() {
#ifdef SB_DEBUG
  appDebugSerial();
#endif
  buttonsUpdate();
  if (state == ST_RECORDING) {
    recorderUpdate();
  } else {
    playerUpdate();
  }
  ledsUpdate();
}
