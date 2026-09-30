#include <LED_Matrix.h>
#include <Joystick.h>
#include <MatrixCursor.h>
#include <MatrixDrawer.h>
#include <MatrixMaze.h>
#include <Navi.h>
#include <Arduino.h>
#include <IMU.h>
#include <MatrixCompass.h>

// width, height, data pin
LEDMatrix<16, 16, 23> matrix; // 16x16 matrix, data pin 23
Joystick joystick(32, 33, 25); // X-axis pin, Y-axis pin, button pin
MatrixCursor cursor(16, 16); // width, height, start x, start y
MatrixDrawer drawer(cursor);
MatrixMaze maze(cursor);
IMU imu(19, 21, false, true);

MatrixCompass compass(imu, 30, true);

Navi<16, 16, 23> navi(0, 0);

bool lastButtonState = HIGH;
void toggleNaviColor();

void setup() {
  Serial.begin(115200);
  matrix.begin(12);
  joystick.begin();

  if (!imu.begin()) {
    Serial.println("IMU not found -- check wiring/address");
  }

  //Draw here
  //drawNavi(matrix);

}

void loop() {


  // Render Navi's animations onto matrix frame buffer
  //toggleNaviColor();
  //navi.update(matrix);

  // Maze Game
  //maze.update(matrix, joystick, imu);
  imu.update();

  matrix.clear();
  imu.update();
  compass.draw(matrix);
  Serial.println(compass.headingDegrees());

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