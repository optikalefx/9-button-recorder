/*
 * SoundBoard.ino — entry point for the 9-button voice sound board.
 *
 * Hold a button to record your voice (a cue tone plays first); release to save it
 * to the SD card for that button. Tap a button to play its sound back — many can
 * overlap, and re-tapping restarts a sound. All behaviour lives in app.cpp; this
 * file only starts it and pumps the loop.
 *
 * Board: Waveshare ESP32-S3-AUDIO-Board. Build with:
 *   esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=cdc,PSRAM=opi,PartitionScheme=huge_app
 */
#include "app.h"

void setup() {
  Serial.begin(115200);
  delay(500);
  if (!appBegin()) {
    Serial.println("Sound Board: audio/SD init failed — check the SD card.");
  } else {
    Serial.println("Sound Board ready. Hold=record, tap=play.");
  }
}

void loop() {
  appLoop();
}
