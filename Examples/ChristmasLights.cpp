#include <Arduino.h>
#include "ChristmasLights.h"

#define LED_PIN     15    // data line GPIO
#define LED_COUNT   60   // number of LEDs
#define BUTTON_PIN  0    // built-in BOOT button on most ESP32 dev boards

// ChristmasLights lights(LED_PIN, LED_COUNT, brightness, stepDelayMs, blockSize, moveForward);
ChristmasLights lights(LED_PIN, LED_COUNT);

void setup() {
  Serial.begin(115200);
  lights.begin();
  lights.attachButton(BUTTON_PIN);
  Serial.println("Mode: Classic");
}

void loop() {
  static ChristmasLights::Mode lastMode = lights.getMode();

  lights.update();

  if (lights.getMode() != lastMode) {
    lastMode = lights.getMode();
    Serial.printf("Mode: %s\n", lights.modeName());
  }
}