/*
 * recorder.h — records the microphone to a button's WAV file.
 *
 * Recording is exclusive (there is one mic): start on a hold, stop on release or
 * when the length cap is hit. The file is written straight to the button's final
 * path as 16 kHz / mono / 16-bit WAV.
 */
#pragma once
#include <Arduino.h>

// Begin recording the mic into button `index`'s file. Returns false if the file
// could not be opened (in which case nothing is recording).
bool recorderStart(uint8_t index);

// Pump mic data to the open file; auto-stops at RECORD_MAX_MS. Call every loop
// while recording.
void recorderUpdate();

// Finish and close the current recording (safe to call when not recording).
void recorderStop();

// True while a recording is in progress.
bool recorderActive();
