/*
 * buttons.cpp — 3x3 button matrix scanning (wraps the Keypad library).
 *
 * The Keypad library scans by driving each column low and reading the pulled-up
 * rows; with the series diodes (cathode/band toward the column) this gives
 * ghost-free multi-key detection. Keys
 * are labelled '1'..'9' so the library's NO_KEY (0) is never a valid key; we map
 * them to 0-based indices for the rest of the app.
 */
#include "buttons.h"
#include "config.h"
#include <Keypad.h>

static char keymap[MATRIX_ROWS][MATRIX_COLS] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
};
static byte rowPins[MATRIX_ROWS];
static byte colPins[MATRIX_COLS];

static Keypad *keypad = nullptr;
static ButtonHandler eventHandler = nullptr;

void buttonsBegin(ButtonHandler handler) {
  eventHandler = handler;
  for (int i = 0; i < MATRIX_ROWS; i++) rowPins[i] = MATRIX_ROW_PINS[i];
  for (int i = 0; i < MATRIX_COLS; i++) colPins[i] = MATRIX_COL_PINS[i];
  keypad = new Keypad(makeKeymap(keymap), rowPins, colPins, MATRIX_ROWS, MATRIX_COLS);
  keypad->setHoldTime(HOLD_MS);
  keypad->setDebounceTime(DEBOUNCE_MS);  // absorbs arcade-switch contact bounce
}

void buttonsUpdate() {
  if (!keypad) return;
  keypad->getKeys();  // refreshes the active-key list
  for (int i = 0; i < LIST_MAX; i++) {
    Key &k = keypad->key[i];
    if (!k.stateChanged) continue;
    uint8_t index = (uint8_t)(k.kchar - '1');  // '1'..'9' -> 0..8
    if (index >= NUM_BUTTONS) continue;
    switch (k.kstate) {
      case PRESSED:  eventHandler(index, BTN_PRESS);   break;
      case HOLD:     eventHandler(index, BTN_HOLD);    break;
      case RELEASED: eventHandler(index, BTN_RELEASE); break;
      default: break;
    }
  }
}
