/*
 * app.h — top-level Sound Board behaviour.
 *
 * Wires the subsystems together and implements the tap-vs-hold state machine:
 *   - hold a button   -> cue tone, then record the mic until release (save)
 *   - tap a button    -> play its sound (polyphonic; re-tap restarts it)
 * Recording is exclusive: presses are ignored while a recording is in progress.
 */
#pragma once

bool appBegin();   // returns false if the audio/SD hardware failed to start
void appLoop();
