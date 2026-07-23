/*
 * player.cpp — polyphonic playback of the recorded button sounds.
 */
#include "player.h"
#include "config.h"
#include "board_audio.h"
#include "storage.h"
#include "FS.h"
#include "SD_MMC.h"

// One playing sound: an open WAV file positioned in its PCM data.
struct Voice {
  File file;
  int8_t button = -1;
  bool active = false;
  uint32_t remaining = 0;  // PCM data bytes left to read
};

static Voice voices[POLYPHONY];

void playerBegin() {
  for (int i = 0; i < POLYPHONY; i++) voices[i].active = false;
}

// Point a voice at the start of a button's PCM data.
static void openVoice(Voice &v, uint8_t index) {
  if (v.active) v.file.close();
  v.file = SD_MMC.open(storageSoundPath(index), FILE_READ);
  if (!v.file || v.file.size() <= WAV_HEADER_BYTES) {
    if (v.file) v.file.close();
    v.active = false;
    return;
  }
  v.file.seek(WAV_HEADER_BYTES);
  v.remaining = v.file.size() - WAV_HEADER_BYTES;
  v.button = index;
  v.active = true;
}

void playerPlay(uint8_t index) {
  if (!storageHasSound(index)) return;

  // Already playing this button -> restart it.
  for (int i = 0; i < POLYPHONY; i++) {
    if (voices[i].active && voices[i].button == index) {
      voices[i].file.seek(WAV_HEADER_BYTES);
      voices[i].remaining = voices[i].file.size() - WAV_HEADER_BYTES;
      return;
    }
  }
  // Otherwise use a free voice, else steal the one nearest its end.
  Voice *slot = nullptr;
  for (int i = 0; i < POLYPHONY; i++) {
    if (!voices[i].active) { slot = &voices[i]; break; }
  }
  if (!slot) {
    slot = &voices[0];
    for (int i = 1; i < POLYPHONY; i++) {
      if (voices[i].remaining < slot->remaining) slot = &voices[i];
    }
  }
  openVoice(*slot, index);
}

void playerUpdate() {
  bool any = false;
  for (int i = 0; i < POLYPHONY; i++) if (voices[i].active) any = true;
  if (!any) return;

  int32_t acc[MIX_BLOCK_SAMPLES] = {0};
  for (int i = 0; i < POLYPHONY; i++) {
    Voice &v = voices[i];
    if (!v.active) continue;
    uint8_t rb[MIX_BLOCK_SAMPLES * sizeof(int16_t)];
    uint32_t want = min((uint32_t)sizeof(rb), v.remaining);
    int got = v.file.read(rb, want);
    if (got <= 0) { v.active = false; v.file.close(); continue; }
    v.remaining -= got;
    int samples = got / sizeof(int16_t);
    int16_t *s = (int16_t *)rb;
    for (int j = 0; j < samples; j++) acc[j] += s[j];
    if (v.remaining == 0) { v.active = false; v.file.close(); }
  }

  int16_t out[MIX_BLOCK_SAMPLES];
  for (int j = 0; j < MIX_BLOCK_SAMPLES; j++) {
    int32_t x = acc[j];
    if (x > 32767) x = 32767;
    if (x < -32768) x = -32768;
    out[j] = (int16_t)x;
  }
  audioStream().write((uint8_t *)out, sizeof(out));
}

void playerStopAll() {
  for (int i = 0; i < POLYPHONY; i++) {
    if (voices[i].active) { voices[i].file.close(); voices[i].active = false; }
  }
}

bool playerActive() {
  for (int i = 0; i < POLYPHONY; i++) if (voices[i].active) return true;
  return false;
}
