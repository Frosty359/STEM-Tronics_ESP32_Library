#include <LED_Matrix.h> // import the LED_Matrix library
#include <Arduino.h>
#include <Joystick.h> // import the Joystick library

Joystick joystick(32, 33, 25); // X-axis pin, Y-axis pin, button pin

//introduce global variables
// these are the pins connecting the L298N motor driver to the ESP32
const int ENABLE_PIN_A = 26;
const int IN1_PIN = 27; 
const int IN2_PIN = 14; 
const int ENABLE_PIN_B = 18; 
const int IN3_PIN = 17; 
const int IN4_PIN = 5; 

// set the motor speed (0-255)
const int MOTOR_SPEED = 100;

void stick2Speed(){
    // Overall speed (0 to 255) remember that norm values are -1 to 1
    int baseSpeed = joystick.yNorm() * 255;

    // Steering adjustment (up to 155 PWM)
    int turnAmount = joystick.xNorm() * 155;

    // Right motor B speeds up; left motor A slows down
    int speedA = baseSpeed - turnAmount;
    int speedB = baseSpeed + turnAmount;

    // Clamp motor speeds
    speedA = constrain(speedA, 0, 255);
    speedB = constrain(speedB, 0, 255);
  
    Serial.print("Speed A: ");
    Serial.print(speedA);
    Serial.print(", Speed B: ");
    Serial.println(speedB);

    // Apply motor speeds
    analogWrite(ENABLE_PIN_A, speedA);
    analogWrite(ENABLE_PIN_B, speedB);

    joystick.update();
}

void setup() {
    // initialize serial communication at 115200 baud
    Serial.begin(115200);

    // set the motor control pins as outputs
    pinMode(ENABLE_PIN_A, OUTPUT);
    pinMode(IN1_PIN, OUTPUT);
    pinMode(IN2_PIN, OUTPUT);
    pinMode(ENABLE_PIN_B, OUTPUT);
    pinMode(IN3_PIN, OUTPUT);
    pinMode(IN4_PIN, OUTPUT);

    // Enable PWM on both motors.
    // writes how fast the motor will spin
    analogWrite(ENABLE_PIN_A, MOTOR_SPEED);
    analogWrite(ENABLE_PIN_B, MOTOR_SPEED);
}

void loop() {

    // read the joystick values and convert them to motor speeds
    stick2Speed();

    // set the motor direction and speed
    // towards out 2
    digitalWrite(IN1_PIN, HIGH);
    digitalWrite(IN2_PIN, LOW);

    // towards out 3
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, HIGH);

    Serial.println("Motor running");
}