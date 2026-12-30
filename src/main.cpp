#include <LED_Matrix.h>
#include <Joystick.h>
#include <MatrixCursor.h>
#include <MatrixDrawer.h>
#include <MatrixMaze.h>
#include <Navi.h>
#include <Arduino.h>
#include <IMU.h>
#include <MatrixCompass.h>
#include <ESP32Servo.h>

// width, height, data pin
LEDMatrix<16, 16, 23> matrix; // 16x16 matrix, data pin 23
Joystick joystick(32, 33, 25); // X-axis pin, Y-axis pin, button pin
MatrixCursor cursor(16, 16); // width, height, start x, start y
MatrixDrawer drawer(cursor);
MatrixMaze maze(cursor);
IMU imu(19, 21, false, true);

MatrixCompass compass(imu, 30, true);

Navi<16, 16, 23> navi(0, 0);

Servo servo1;

const int ENABLE_PIN_A = 26; 
const int IN1_PIN = 27; 
const int IN2_PIN = 14; 
const int ENABLE_PIN_B = 18; 
const int IN3_PIN = 17; 
const int IN4_PIN = 5; 
const int MOTOR_SPEED = 75;

bool lastButtonState = HIGH;
void toggleNaviColor();

void stick2Speed(){
    // Overall speed (0 to 255)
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
  Serial.begin(115200);
  matrix.begin(12);
  joystick.begin();

  if (!imu.begin()) {
    Serial.println("IMU not found -- check wiring/address");
  }

  //Draw here
  //drawNavi(matrix);
  pinMode(ENABLE_PIN_A, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(ENABLE_PIN_B, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);

  // Enable PWM on both motors.
  analogWrite(ENABLE_PIN_A, MOTOR_SPEED);
  analogWrite(ENABLE_PIN_B, MOTOR_SPEED);

  servo1.attach(15); // Attach servo to pin 15

}

void loop() {


  // Render Navi's animations onto matrix frame buffer
  //toggleNaviColor();
  //navi.update(matrix);

  // Maze Game
  maze.update(matrix, joystick, imu);
  imu.update();

  //matrix.clear();
  //imu.update();
  //compass.draw(matrix);

  stick2Speed();

  // towards out 1
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, HIGH);

  // towards out 4
  digitalWrite(IN3_PIN, HIGH);
  digitalWrite(IN4_PIN, LOW);


  //Serial.println("Motor running");

  if (joystick.pressed()) {
    // Move servo to 90 degrees when joystick button is pressed
    servo1.write(90);
  } else {
    // Move servo back to 0 degrees when joystick button is released
    servo1.write(0);
  }


  matrix.update();
  
  delay(20);
}

void toggleNaviColor(){
  // Cycle fairy colors when joystick button is clicked
  bool currentButtonState = digitalRead(25);
  if (lastButtonState == HIGH & currentButtonState == LOW) {
    navi.nextColor();
  }
  lastButtonState = currentButtonState;
}