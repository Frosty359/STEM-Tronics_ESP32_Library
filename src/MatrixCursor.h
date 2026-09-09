#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "Joystick.h"

/*
 * MatrixCursor
 * ------------
 * Owns a position on the matrix (x, y) and the timing needed for
 * step-based movement, and knows how to render itself as a fading
 * "hover" pulse on an LEDMatrix.
 *
 * Usage:
 *
 *   MatrixCursor cursor(16, 16, 7, 7); // width, height, start x, start y
 *
 *   void loop() {
 *     stick.update();
 *     cursor.update(stick);
 *
 *     matrix.clear();
 *     // ... draw your normal content ...
 *     cursor.drawPulse(matrix);       // overlay the hover effect last
 *     matrix.update();
 *   }
 */
class MatrixCursor {
public:
  MatrixCursor(uint8_t width, uint8_t height, int startX = 0, int startY = 0)
    : _width(width), _height(height), _x(startX), _y(startY) {}

  int x() const { return _x; }
  int y() const { return _y; }

  // Moves the cursor one grid step whenever the joystick is pushed past its
  // dead zone, in the corresponding direction. `moveDelayMs` is a cooldown
  // so holding the stick moves the cursor one pixel at a time instead of
  // flying across the matrix in a single frame.
  void update(Joystick &stick, unsigned long moveDelayMs = 150) {
    if (millis() - _lastMoveTime < moveDelayMs) return; // still cooling down

    float x = stick.xNorm();
    float y = stick.yNorm();

    int dx = 0, dy = 0;
    if (x > 0.5f)       dx = 1;
    else if (x < -0.5f) dx = -1;

    if (y > 0.5f)       dy = 1;
    else if (y < -0.5f) dy = -1;

    if (dx == 0 && dy == 0) return; // stick roughly centered, no move

    _x = constrain(_x + dx, 0, _width - 1);
    _y = constrain(_y + dy, 0, _height - 1);
    _lastMoveTime = millis();
  }

  // Draws the cursor's current position with its brightness fading in and
  // out ("breathing"). If the pixel underneath has no color set (or is a
  // rainbow pixel), it pulses white instead.
  //
  // Call this AFTER drawing your normal content and BEFORE matrix.update(),
  // so the pulse overlays the frame without permanently altering the
  // stored pixel underneath.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawPulse(LEDMatrix<W, H, PIN, ORDER> &matrix) const {
    using Color = typename LEDMatrix<W, H, PIN, ORDER>::Color;

    Color base = matrix.getPixel(_x, _y);

    uint8_t r = base.r, g = base.g, b = base.b;
    bool blank = (!base.isRainbow && r == 0 && g == 0 && b == 0);
    if (base.isRainbow || blank) {
      r = g = b = 255; // no real color here -- pulse white instead
    }

    // Sine wave, remapped from -1..1 to 0..1, then scaled to a 15%-100%
    // brightness range so the pulse dims but never goes fully dark.
    float phase = millis() / 300.0f;           // higher divisor = slower pulse
    float pulse = (sin(phase) + 1.0f) / 2.0f;  // 0..1
    float brightness = 0.15f + pulse * 0.85f;  // 0.15..1.0

    matrix.setPixel(_x, _y,
        matrix.solid(uint8_t(r * brightness),
                      uint8_t(g * brightness),
                      uint8_t(b * brightness)));
  }

private:
  uint8_t _width, _height;
  int _x, _y;
  unsigned long _lastMoveTime = 0;
};