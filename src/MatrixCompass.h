#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "IMU.h"

/*
 * MatrixCompass
 * -------------
 * Draws a compass-housing icon (gray body, dark face, a light highlight,
 * like a physical compass casing) with a red needle from the center
 * pointing toward magnetic north, using the IMU wrapper's fused yaw.
 *
 * This is a stylized approximation of a compass icon, built from a few
 * concentric drawCircle() calls rather than a pixel-perfect bitmap -- at
 * 16x16 with real LED diffusion, a few clean shapes read more clearly as
 * "compass" than fine icon detail would survive anyway. If you want an
 * exact pixel-for-pixel reproduction of a specific icon instead, that's a
 * setRGB() bitmap swapped in for the body-drawing part below.
 *
 * ORIENTATION IS HARDWARE-DEPENDENT: which way "north" appears to rotate
 * on your matrix depends on how the IMU chip is physically mounted
 * relative to the matrix -- there's no way to derive that from software
 * alone. Calibrate it once: point the board at a known north, then adjust
 * `rotationOffsetDeg` until the needle points where you expect. If it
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
  //                     points the needle up (toward -y) when yaw is 0.
  // invert            - flips which way the needle sweeps as the board
  //                     turns, in case it's mounted mirrored.
  explicit MatrixCompass(IMU &imu, float rotationOffsetDeg = -90.0f, bool invert = false)
    : _imu(imu), _rotationOffset(rotationOffsetDeg), _invert(invert) {}

  // Draws the compass housing and the north-pointing needle for the
  // current heading. Sizes itself to whatever matrix it's given.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void draw(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    float cx = (W - 1) / 2.0f;
    float cy = (H - 1) / 2.0f;
    float outerR = min(W, H) / 2.0f - 0.5f; // fills the matrix, leaving a hair of margin

    // Body: mid-gray disc, with a darker rim outline for definition.
    matrix.drawCircle(cx, cy, outerR, matrix.solid(110, 110, 110), true);
    matrix.drawCircle(cx, cy, outerR, matrix.solid(40, 40, 40), false);

    // Face: near-black inner disc, like the dark dial in the reference icon.
    matrix.drawCircle(cx, cy, outerR * 0.62f, matrix.solid(20, 20, 20), true);

    // Needle: red, on top of everything, pointing at magnetic north.
    float heading = _imu.getYaw(); // 0 = north, increasing clockwise (compass convention)
    float direction = _invert ? heading : -heading;
    float screenAngle = _rotationOffset + direction;
    float needleLen = outerR * 0.8f;

    matrix.drawLineAngle(cx, cy, screenAngle, needleLen, 1.0f, matrix.solid(200, 0, 0));
  }

  // Passthrough in case you want the raw heading for something else
  // (e.g. printing it, or driving a separate UI element).
  float headingDegrees() { return _imu.getYaw(); }

private:
  IMU &_imu;
  float _rotationOffset;
  bool _invert;
};