#include <LED_Matrix.h> // import the LED_Matrix library
#include <Arduino.h>
#include <Joystick.h> // import the Joystick library
#include <ESP32Servo.h>

const int SERVO_PIN = 15; // global for the servo pin

Joystick joystick(32, 33, 25); // X-axis pin, Y-axis pin, button pin
Servo servo1; // Create a Servo object

void setup() {
    // initialize serial communication at 115200 baud
    Serial.begin(115200);

    joystick.begin(); // initialize the joystick

    servo1.attach(SERVO_PIN); // Attach servo to pin
}

void loop() {

    if (joystick.pressed()) {
    // Move servo to 0 degrees when joystick button is pressed
    servo1.write(0);
  } else {
    // Move servo back to 90 degrees when joystick button is released
    servo1.write(90);
  }

  joystick.update(); // update the joystick state
}