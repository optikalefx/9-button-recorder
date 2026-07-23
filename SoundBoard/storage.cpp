/*
 * storage.cpp — SD-card layout helpers for the per-button sound files.
 */
#include "storage.h"
#include "config.h"
#include "FS.h"
#include "SD_MMC.h"

static char pathBuf[32];

void storageBegin() {
  if (!SD_MMC.exists(SOUNDS_DIR)) {
    SD_MMC.mkdir(SOUNDS_DIR);
  }
}

const char *storageSoundPath(uint8_t index) {
  snprintf(pathBuf, sizeof(pathBuf), "%s/btn%u.wav", SOUNDS_DIR, index);
  return pathBuf;
}

bool storageHasSound(uint8_t index) {
  const char *path = storageSoundPath(index);
  if (!SD_MMC.exists(path)) return false;
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  bool ok = f.size() > WAV_HEADER_BYTES;
  f.close();
  return ok;
}
