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

}

void loop() {
  matrix.clear();

  matrix.update();
  joystick.update();
  cursor.update(joystick);

  matrix.drawDiamond(8, 8, 6, matrix.solid(255, 0, 0), false);

  cursor.drawPulse(matrix);

  Serial.print("X: ");
  Serial.print(joystick.xNorm());
  Serial.print(" Y: ");
  Serial.println(joystick.yNorm());
  if (joystick.pressed()) {
    Serial.println("Button pressed");
  }

  delay(80);
}