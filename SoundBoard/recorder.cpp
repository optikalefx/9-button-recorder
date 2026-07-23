/*
 * recorder.cpp — records the microphone to a button's WAV file.
 *
 * Reads PCM from the full-duplex stream's RX side and feeds it through a WAVEncoder
 * into an SD file. The cue tone is kept out of the recording by a mic drain (the
 * tone has fully died away by then); a silence gate then holds off writing until the
 * input crosses a speech-energy threshold, trimming the leading pause, while a small
 * pre-roll ring preserves the audio just before onset so the word attack isn't clipped.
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

// Silence gate + pre-roll ring buffer (bytes held just before speech starts).
static bool gateOpen = false;
static uint32_t maxClosed = 0;
static uint8_t prBuf[PREROLL_BYTES];
static size_t prHead = 0;   // next write position
static size_t prCount = 0;  // bytes currently held (<= PREROLL_BYTES)

static void prReset() { prHead = 0; prCount = 0; }

// Append bytes to the pre-roll ring, overwriting the oldest once full.
static void prPush(const uint8_t *d, size_t len) {
  for (size_t i = 0; i < len; i++) {
    prBuf[prHead] = d[i];
    prHead = (prHead + 1) % PREROLL_BYTES;
    if (prCount < PREROLL_BYTES) prCount++;
  }
}

// Write the pre-roll ring (oldest first) to the encoder.
static void prFlush() {
  size_t start = (prHead - prCount + PREROLL_BYTES) % PREROLL_BYTES;
  size_t first = min(prCount, PREROLL_BYTES - start);
  if (first) recEnc->write(&prBuf[start], first);
  if (prCount > first) recEnc->write(prBuf, prCount - first);
}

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
  gateOpen = false;
  maxClosed = 0;
  prReset();
  active = true;
  startMs = millis();
  return true;
}

void recorderUpdate() {
  if (!active) return;
  uint8_t buf[512];
  int n = audioStream().readBytes(buf, sizeof(buf));  // mic (RX)
  if (n > 1) {
    n &= ~1;  // whole 16-bit samples only
    if (gateOpen) {
      recEnc->write(buf, n);
    } else {
      // Mean absolute amplitude of this block decides speech onset.
      int16_t *s = (int16_t *)buf;
      int count = n / 2;
      uint32_t sum = 0;
      for (int i = 0; i < count; i++) {
        int v = s[i];
        sum += (v < 0) ? -v : v;
      }
      uint32_t meanAbs = count ? sum / count : 0;
      if (meanAbs >= ONSET_THRESHOLD) {
        gateOpen = true;
        prFlush();  // include the pre-roll so the attack isn't clipped
        recEnc->write(buf, n);
        Serial.printf("[rec] onset meanAbs=%lu\n", (unsigned long)meanAbs);
      } else {
        if (meanAbs > maxClosed) maxClosed = meanAbs;
        prPush(buf, n);
      }
    }
  }
  if (millis() - startMs >= RECORD_MAX_MS) recorderStop();
}

void recorderStop() {
  if (!active) return;
  active = false;
  if (!gateOpen) {
    // Never crossed the threshold — save the pre-roll so the file isn't empty, and
    // report the loudest block seen to help tune ONSET_THRESHOLD.
    prFlush();
    Serial.printf("[rec] no onset (maxMeanAbs=%lu)\n", (unsigned long)maxClosed);
  }
  recEnc->end();     // finalizes WAV sizes in the header
  recFile.flush();
  recFile.close();
}

bool recorderActive() { return active; }
