/*
 * leds.h — RGB ring feedback for the Sound Board.
 *
 * Simple visual cues: solid red while recording, a green flash on playback, dim
 * idle otherwise. Kept lightweight and only refreshes the strip when something
 * changes (WS2812 refreshes briefly disable interrupts).
 */
#pragma once
#include <Arduino.h>

void ledsBegin();
void ledsIdle();
void ledsRecording();
void ledsPlay();      // trigger a short green flash
void ledsUpdate();    // handle flash timing; call every loop
