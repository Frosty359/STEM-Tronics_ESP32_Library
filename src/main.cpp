#include <LED_Matrix.h>
#include <Joystick.h>
#include <MatrixCursor.h>
#include <Arduino.h>

// width, height, data pin
LEDMatrix<16, 16, 23> matrix; // 16x16 matrix, data pin 23
Joystick joystick(32, 33, 25); // X-axis pin, Y-axis pin, button pin
MatrixCursor cursor(16, 16, 7, 7); // width, height, start x, start y

void setup() {
  Serial.begin(115200);
  matrix.begin(12);
  joystick.begin();

  matrix.drawDiamond(8, 8, 6, matrix.solid(255, 0, 0), false);

}

void loop() {
  joystick.update();  

  if (joystick.pressed()) {
    cursor.selectColor(matrix, joystick);
  } else if (joystick.pressing() && !joystick.pressed()) {
    cursor.commitColor(matrix, joystick);
  } else{
    cursor.drawPulse(matrix);
    cursor.update(joystick);
  }
  
  matrix.update();

  delay(20);
}