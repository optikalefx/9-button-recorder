/*
 * buttons.h — 3x3 button matrix scanning (wraps the Keypad library).
 *
 * Emits raw, per-button events (press / hold / release) to a handler. The tap-vs-
 * record policy lives in app.cpp, not here. Button indices are 0..8, numbered
 * row-major (row0col0=0 .. row2col2=8).
 */
#pragma once
#include <Arduino.h>

enum ButtonEvent { BTN_PRESS, BTN_HOLD, BTN_RELEASE };

typedef void (*ButtonHandler)(uint8_t index, ButtonEvent event);

// Set up the matrix pins and register the event handler.
void buttonsBegin(ButtonHandler handler);

// Scan the matrix and dispatch any state changes. Call every loop.
void buttonsUpdate();
