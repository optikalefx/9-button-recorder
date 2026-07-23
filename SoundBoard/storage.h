/*
 * storage.h — SD-card layout helpers for the per-button sound files.
 *
 * Each button owns one WAV file: /sounds/btn<index>.wav. This module hides the
 * path building and existence checks. The card itself is mounted in board_audio.
 */
#pragma once
#include <Arduino.h>

// Ensure the sounds directory exists. Call once after the card is mounted.
void storageBegin();

// Full path to a button's sound file (valid until the next call).
const char *storageSoundPath(uint8_t index);

// True if the button has a usable (non-empty) recording.
bool storageHasSound(uint8_t index);
