/*
 * board_audio.cpp — implementation of the shared codec / I2S / SD hardware.
 *
 * The Waveshare ESP32-S3-AUDIO-Board is the arduino-audio-driver built-in
 * "ESP32S3AISmartSpeaker" board (ES8311 speaker + ES7210 mic via one dual codec,
 * with the amplifier and SD chip-select on a TCA9555 expander). Two board quirks
 * are handled here: SD_MMC.begin() must be called by us (the board only sets the
 * pins), and the codec must be started ONCE in full duplex — re-begin()ing would
 * re-init the expander pins and drop the SD chip-select.
 */
#include "board_audio.h"
#include "config.h"
#include "AudioTools/AudioLibs/AudioBoardStream.h"
#include "AudioBoards/ESP32S3AISmartSpeaker.h"
#include "FS.h"
#include "SD_MMC.h"
#include <math.h>

using namespace audio_driver;

static AudioBoardStream board(ESP32S3AISmartSpeaker);
static AudioInfo info(SAMPLE_RATE, AUDIO_CHANNELS, AUDIO_BITS);

AudioBoardStream &audioStream() { return board; }
AudioInfo &audioInfo() { return info; }

bool audioBegin() {
  AudioToolsLogger.begin(Serial, AudioToolsLogLevel::Warning);

  // Full duplex: speaker (TX) and mic (RX) both live for the whole session.
  auto cfg = board.defaultConfig(RXTX_MODE);
  cfg.copyFrom(info);
  cfg.input_device = ADC_INPUT_LINE2;  // ES7210 mic array
  cfg.sdmmc_active = true;             // configure SDMMC pins + assert SD CS
  board.begin(cfg);
  board.setVolume(0.7f);

  // The board only calls SD_MMC.setPins(); mount the card ourselves (1-bit mode).
  if (!SD_MMC.begin("/sdcard", true)) {
    return false;
  }
  return true;
}

void audioPlayTone(float freqHz, uint16_t ms, int16_t amplitude) {
  const int N = 128;
  int16_t buf[N];
  const uint32_t total = (uint32_t)SAMPLE_RATE * ms / 1000;
  const uint32_t fade = SAMPLE_RATE / 200;  // ~5 ms linear fade to avoid clicks
  const double inc = 2.0 * M_PI * freqHz / SAMPLE_RATE;
  double phase = 0.0;
  uint32_t done = 0;
  while (done < total) {
    int n = (int)min((uint32_t)N, total - done);
    for (int i = 0; i < n; i++) {
      float env = 1.0f;
      uint32_t pos = done + i;
      if (pos < fade) env = (float)pos / fade;
      else if (pos > total - fade) env = (float)(total - pos) / fade;
      buf[i] = (int16_t)(amplitude * env * sin(phase));
      phase += inc;
      if (phase > 2.0 * M_PI) phase -= 2.0 * M_PI;
    }
    board.write((uint8_t *)buf, n * sizeof(int16_t));
    done += n;
  }
}

void audioDrainMic(uint16_t ms) {
  // Discard mic input for `ms` of real (wall-clock) time. Because the always-on RX
  // keeps producing samples, this both empties the buffer and outlasts the speaker's
  // TX DMA tail — so the cue tone has fully stopped playing before recording begins.
  uint8_t junk[512];
  uint32_t end = millis() + ms;
  while ((int32_t)(end - millis()) > 0) {
    board.readBytes(junk, sizeof(junk));
  }
}
