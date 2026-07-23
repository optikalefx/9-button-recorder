/*
 * player.h — polyphonic playback of the recorded button sounds.
 *
 * Up to POLYPHONY sounds play at once, summed into the speaker. Tapping a button
 * that is already playing restarts it (voice re-trigger).
 *
 * This uses a small custom PCM mixer rather than the library's OutputMixer: our
 * voices are independent, variable-length, and individually restartable/stealable
 * files, which does not fit OutputMixer's equal-write-size-per-cycle model. All
 * files share one fixed format (16 kHz / mono / 16-bit), so summing is trivial.
 */
#pragma once
#include <Arduino.h>

void playerBegin();

// Start (or restart) the sound for a button. No-op if it has no recording.
void playerPlay(uint8_t index);

// Mix all active voices and push one chunk to the speaker. Call every loop.
void playerUpdate();

// Stop every voice immediately (e.g. when a recording starts).
void playerStopAll();

// True if at least one voice is currently playing.
bool playerActive();
