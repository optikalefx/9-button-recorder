/*
 * recorder.cpp — records the microphone to a button's WAV file.
 *
 * Mirrors the proven Phase-0 record path: read PCM from the full-duplex stream's
 * RX side and feed it through a WAVEncoder into an SD file. The encoder is bound
 * once to a stable File object which we re-open for each recording.
 */
#include "recorder.h"
#include "config.h"
#include "board_audio.h"
#include "storage.h"
#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecWAV.h"
#include "FS.h"
#include "SD_MMC.h"

static File recFile;
// Created lazily on first use: constructing an EncodedAudioStream at global scope
// would allocate before the heap is ready (static-init-order crash).
static EncodedAudioStream *recEnc = nullptr;
static bool active = false;
static uint32_t startMs = 0;

bool recorderStart(uint8_t index) {
  // Wait out + flush the cue tone before writing: this drains past the speaker's
  // DMA tail and the enclosure's acoustic ring-out so the tone isn't captured.
  audioDrainMic(400);
  const char *path = storageSoundPath(index);
  if (SD_MMC.exists(path)) SD_MMC.remove(path);
  recFile = SD_MMC.open(path, FILE_WRITE);
  if (!recFile) return false;
  if (recEnc == nullptr) {
    recEnc = new EncodedAudioStream(&recFile, new WAVEncoder());
  }
  recEnc->begin(audioInfo());  // writes the WAV header
  active = true;
  startMs = millis();
  return true;
}

void recorderUpdate() {
  if (!active) return;
  uint8_t buf[512];
  int n = audioStream().readBytes(buf, sizeof(buf));  // mic (RX)
  if (n > 0) recEnc->write(buf, n);
  if (millis() - startMs >= RECORD_MAX_MS) recorderStop();
}

void recorderStop() {
  if (!active) return;
  active = false;
  recEnc->end();     // finalizes WAV sizes in the header
  recFile.flush();
  recFile.close();
}

bool recorderActive() { return active; }
