#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "IMU.h"

/*
 * MatrixCompass
 * -------------
 * Draws a line from the matrix's center pointing toward magnetic north,
 * using the IMU wrapper's fused yaw (compass heading).
 *
 * ORIENTATION IS HARDWARE-DEPENDENT: which way "north" appears to rotate
 * on your matrix depends on how the IMU chip is physically mounted
 * relative to the matrix -- there's no way to derive that from software
 * alone. Calibrate it once: point the board at a known north, then adjust
 * `rotationOffsetDeg` until the line points where you expect. If the line
 * rotates the WRONG DIRECTION as you turn the board (rather than just
 * being off by a fixed angle), flip `invert` instead.
 *
 * Usage:
 *
 *   MatrixCompass compass(imu);
 *
 *   void loop() {
 *     imu.update();
 *     matrix.clear();                 // compass doesn't clear for you --
 *     compass.draw(matrix);           // lets you overlay it on other content
 *     matrix.update();
 *   }
 */
class MatrixCompass {
public:
  // rotationOffsetDeg - added to the IMU's yaw before drawing, to align
  //                     "yaw = 0" with whichever direction you've decided
  //                     is visually "up" on your matrix. Default -90
  //                     points the line up (toward -y) when yaw is 0.
  // invert            - flips which way the line sweeps as the board
  //                     turns, in case it's mounted mirrored.
  // length            - line length in pixels. Leave at the default (-1)
  //                     to auto-size to roughly half the matrix's shorter
  //                     side each time draw() is called, or set a fixed
  //                     value yourself.
  // thickness         - line thickness, passed straight to drawLine.
  // drawCenterDot     - draws a single dim pixel at the matrix's center
  //                     as a visual anchor for where the line starts.
  explicit MatrixCompass(IMU &imu, float rotationOffsetDeg = -90.0f,
                          bool invert = false, float length = -1.0f,
                          float thickness = 1.0f, bool drawCenterDot = true)
    : _imu(imu), _rotationOffset(rotationOffsetDeg), _invert(invert),
      _length(length), _thickness(thickness), _drawCenterDot(drawCenterDot) {}

  // Draws the north-pointing line for the current heading. Color defaults
  // to white if you don't pass one.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void draw(LEDMatrix<W, H, PIN, ORDER> &matrix,
            typename LEDMatrix<W, H, PIN, ORDER>::Color color =
                LEDMatrix<W, H, PIN, ORDER>::solid(255, 255, 255)) {
    float centerX = (W - 1) / 2.0f;
    float centerY = (H - 1) / 2.0f;

    float heading = _imu.getYaw(); // 0 = north, increasing clockwise (compass convention)
    float direction = _invert ? heading : -heading;
    float screenAngle = _rotationOffset + direction;

    float len = (_length > 0.0f) ? _length : (min(W, H) / 2.0f - 1.0f);

    if (_drawCenterDot) {
      matrix.setPixel((uint8_t)roundf(centerX), (uint8_t)roundf(centerY),
                       matrix.solid(color.r / 4, color.g / 4, color.b / 4));
    }

    matrix.drawLineAngle(centerX, centerY, screenAngle, len, _thickness, color);
  }

  // Passthroughs in case you want the raw heading for something else
  // (e.g. printing it, or driving a separate UI element).
  float headingDegrees() { return _imu.getYaw(); }

private:
  IMU &_imu;
  float _rotationOffset;
  bool _invert;
  float _length;
  float _thickness;
  bool _drawCenterDot;
};