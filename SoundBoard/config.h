/*
 * config.h — central configuration for the Sound Board.
 *
 * All hardware pins, audio format, and tunable behaviour live here so the rest of
 * the code reads cleanly and there is a single place to adjust the board.
 */
#pragma once
#include <Arduino.h>

// --- Button matrix (3x3) on the exposed native GPIO header ---------------------
// The Keypad library drives the COLUMNS low and reads the ROWS (INPUT_PULLUP), so
// current flows row->column. A 1N4148 diode is in series with every button, cathode
// (black band) toward the COLUMN pin (IO7/8/9), giving full N-key rollover.
#define MATRIX_ROWS 3
#define MATRIX_COLS 3
#define NUM_BUTTONS (MATRIX_ROWS * MATRIX_COLS)
static const uint8_t MATRIX_ROW_PINS[MATRIX_ROWS] = {4, 5, 6};   // IO4 IO5 IO6
static const uint8_t MATRIX_COL_PINS[MATRIX_COLS] = {7, 8, 9};   // IO7 IO8 IO9

#define HOLD_MS 500        // press longer than this = record; shorter = play
#define DEBOUNCE_MS 50     // absorbs contact bounce on the arcade switches
#define REPLAY_MIN_MS 120  // ignore same-button re-triggers closer than this (bounce)

// --- Audio format (kept identical everywhere so mixing is trivial) -------------
#define SAMPLE_RATE 16000
#define AUDIO_CHANNELS 1
#define AUDIO_BITS 16
#define WAV_HEADER_BYTES 44   // canonical PCM WAV header written by WAVEncoder

// --- Playback ------------------------------------------------------------------
#define POLYPHONY 6           // max simultaneously-playing sounds (mixed)
#define MIX_BLOCK_SAMPLES 256 // samples per mix/output chunk (~16 ms at 16 kHz)

// --- Recording -----------------------------------------------------------------
#define RECORD_MAX_MS 15000   // hard cap on a single recording

// Silence trim: after the tone is drained, hold off writing until the input crosses
// this energy, so the recording starts at the first speech (drops the leading pause).
// A pre-roll ring keeps the audio just before onset so the word attack isn't clipped.
#define ONSET_THRESHOLD 150   // mean |sample|: measured ambient ~21, voice ~315-490
#define PREROLL_BYTES 2048    // ~64 ms kept before onset

// --- Pre-record cue tone -------------------------------------------------------
#define TONE_FREQ_HZ 880.0f
#define TONE_MS 120
#define TONE_AMPLITUDE 1600   // int16 peak (~0.05 of full scale) — gentle beep

// --- Storage -------------------------------------------------------------------
#define SOUNDS_DIR "/sounds"  // one WAV per button: /sounds/btn0.wav .. btn8.wav

// --- RGB LED ring --------------------------------------------------------------
#define LED_PIN 38
#define NUM_LEDS 7
#define LED_BRIGHTNESS 40
