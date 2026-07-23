/*
 * leds.cpp — RGB ring feedback for the Sound Board.
 */
#include "leds.h"
#include "config.h"
#include <FastLED.h>

static CRGB leds[NUM_LEDS];

enum LedMode { MODE_IDLE, MODE_RECORDING, MODE_PLAY };
static LedMode mode = MODE_IDLE;
static uint32_t flashUntil = 0;
static bool dirty = true;

static void fill(const CRGB &c) {
  for (int i = 0; i < NUM_LEDS; i++) leds[i] = c;
}

void ledsBegin() {
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(LED_BRIGHTNESS);
  ledsIdle();
}

void ledsIdle() {
  mode = MODE_IDLE;
  dirty = true;
}

void ledsRecording() {
  mode = MODE_RECORDING;
  dirty = true;
}

void ledsPlay() {
  mode = MODE_PLAY;
  flashUntil = millis() + 250;
  dirty = true;
}

void ledsUpdate() {
  if (mode == MODE_PLAY && millis() > flashUntil) {
    mode = MODE_IDLE;
    dirty = true;
  }
  if (!dirty) return;
  switch (mode) {
    case MODE_RECORDING: fill(CRGB::Red); break;
    case MODE_PLAY:      fill(CRGB::Green); break;
    case MODE_IDLE:      fill(CRGB(0, 0, 6)); break;  // faint blue "ready"
  }
  FastLED.show();
  dirty = false;
}
