#include <LED_Matrix.h> // import the LED_Matrix library
#include <Arduino.h>

//introduce global variables
const int ENABLE_PIN_A = 26; 
const int IN1_PIN = 27; 
const int IN2_PIN = 14; 
const int ENABLE_PIN_B = 18; 
const int IN3_PIN = 17; 
const int IN4_PIN = 5; 
const int MOTOR_SPEED = 255;

void setup() {
    pinMode(ENABLE_PIN_A, OUTPUT);
    pinMode(IN1_PIN, OUTPUT);
    pinMode(IN2_PIN, OUTPUT);
    pinMode(ENABLE_PIN_B, OUTPUT);
    pinMode(IN3_PIN, OUTPUT);
    pinMode(IN4_PIN, OUTPUT);

    // Enable PWM on both motors.
    analogWrite(ENABLE_PIN_A, MOTOR_SPEED);
    analogWrite(ENABLE_PIN_B, MOTOR_SPEED);
}

void loop() {

    digitalWrite(IN1_PIN, HIGH);
    digitalWrite(IN2_PIN, LOW);
    digitalWrite(IN3_PIN, HIGH);
    digitalWrite(IN4_PIN, LOW);
    Serial.println("Motor running");
}