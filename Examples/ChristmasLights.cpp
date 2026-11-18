#include <Arduino.h>
#include <ESP32Servo.h>
#include "ChristmasLights.h"

#define LED_PIN_1     15    // data line GPIO
#define LED_PIN_2     2    // data line GPIO
#define LED_COUNT   60   // number of LEDs
#define BUTTON_PIN  0    // built-in BOOT button on most ESP32 dev boards

#define SERVO_PIN_1  4
#define SERVO_PIN_2  16

Servo servo1; // Create a Servo object
Servo servo2; // Create a Servo object

// ChristmasLights lights(LED_PIN, LED_COUNT, brightness, stepDelayMs, blockSize, moveForward);
ChristmasLights lights1(LED_PIN_1, LED_COUNT);
ChristmasLights lights2(LED_PIN_2, LED_COUNT);

unsigned long lastServoMove = 0;
const unsigned long SERVO_INTERVAL = 1000;  // ms between servo moves
bool servoUp = false;

void setup() {
  Serial.begin(115200);
  lights1.begin();
  lights2.begin();

  lights1.attachButton(BUTTON_PIN);
  lights2.attachButton(BUTTON_PIN);
  
  Serial.println("Mode: Classic");

  servo1.attach(SERVO_PIN_1);
  servo2.attach(SERVO_PIN_2);
}

void loop() {
  static ChristmasLights::Mode lastMode = lights1.getMode();

  lights1.update();
  lights2.update();

  if (lights1.getMode() != lastMode) {
    lastMode = lights1.getMode();
    Serial.printf("Mode: %s\n", lights1.modeName());
  }

  if (millis() - lastServoMove >= SERVO_INTERVAL) {
    lastServoMove = millis();
    servoUp = !servoUp;
    servo1.write(servoUp ? 180 : 0);
    servo2.write(servoUp ? 180 : 0);
  }
}