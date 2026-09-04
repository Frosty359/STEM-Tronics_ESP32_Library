#include <LED_Matrix.h>
#include <Arduino.h>

// width, height, data pin
LEDMatrix<16, 16, 23> matrix;


void setup() {
  Serial.begin(115200);
  matrix.begin(12);

}

void loop() {
  matrix.clear();

  matrix.drawDiamond(8, 8, 6, matrix.solid(255, 0, 0), false);

  matrix.update();

  delay(80);
}