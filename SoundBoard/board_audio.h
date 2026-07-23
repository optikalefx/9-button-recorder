/*
 * board_audio.h — the shared codec / I2S / SD hardware for the audio board.
 *
 * Owns the single full-duplex AudioBoardStream (speaker on TX, mic on RX) for the
 * Waveshare ESP32-S3-AUDIO-Board, plus SD-card mounting and a cue-tone helper.
 * Everything else reads the mic or writes the speaker through the stream returned
 * by audioStream().
 */
#pragma once
#include "AudioTools.h"
#include "AudioTools/AudioLibs/AudioBoardStream.h"

// Bring the codec up once in full duplex and mount the SD card. Returns false if
// the card could not be mounted. Must be called before any other audio use.
bool audioBegin();

// The shared full-duplex audio stream: write() -> speaker, readBytes() -> mic.
AudioBoardStream &audioStream();

// The project-wide audio format (16 kHz / mono / 16-bit).
AudioInfo &audioInfo();

// Play a short sine cue directly to the speaker (blocks for `ms`).
void audioPlayTone(float freqHz, uint16_t ms, int16_t amplitude);

// Read and discard `ms` of mic input, flushing buffered audio (e.g. the cue tone
// captured by the always-on RX DMA) so a recording starts clean.
void audioDrainMic(uint16_t ms);
