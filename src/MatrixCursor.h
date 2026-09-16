#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "Joystick.h"

/*
 * MatrixCursor
 * ------------
 * A movable cursor position on an LEDMatrix, plus the "hover pulse"
 * rendering that shows where it is.
 *
 * This class deliberately knows NOTHING about drawing tools, color
 * selection, erasing, or button semantics. It only answers:
 *   - where am I?
 *   - move me (by stick, or by explicit coordinate)
 *   - show me on the matrix without permanently altering it
 *
 * The save/restore helpers are public because a caller that draws its own
 * overlay on the cursor position (like MatrixDrawer's color preview) needs
 * to clear the pulse pixel first.
 */
class MatrixCursor {
public:
  MatrixCursor(uint8_t width, uint8_t height, int startX = 0, int startY = 0)
    : _width(width), _height(height), _x(startX), _y(startY) {}

  int x() const { return _x; }
  int y() const { return _y; }
  uint8_t width() const { return _width; }
  uint8_t height() const { return _height; }

  void setX(int x) { _x = constrain(x, 0, _width - 1); }
  void setY(int y) { _y = constrain(y, 0, _height - 1); }
  void setPosition(int x, int y) { setX(x); setY(y); }

  // Moves the cursor one grid step when the stick is pushed past its dead
  // zone. `moveDelayMs` is a cooldown so holding the stick walks the cursor
  // pixel by pixel instead of flying across the matrix in one frame.
  void moveCursor(Joystick &stick, unsigned long moveDelayMs = 150) {
    if (millis() - _lastMoveTime < moveDelayMs) return;

    float x = stick.xNorm();
    float y = stick.yNorm();

    int dx = 0, dy = 0;
    if (x > 0.5f)       dx = 1;
    else if (x < -0.5f) dx = -1;

    if (y > 0.5f)       dy = 1;
    else if (y < -0.5f) dy = -1;

    if (dx == 0 && dy == 0) return;

    _x = constrain(_x + dx, 0, _width - 1);
    _y = constrain(_y + dy, 0, _height - 1);
    _lastMoveTime = millis();
  }

  // Draws the cursor as a fading pulse over whatever color is underneath,
  // falling back to white if that pixel is blank or rainbow. Restores the
  // previous frame's pixel first, so it never permanently alters the matrix.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawPulse(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    restorePreviousPixel(matrix);

    using Color = typename LEDMatrix<W, H, PIN, ORDER>::Color;
    Color base = matrix.getPixel(_x, _y);
    saveBackground(base, _x, _y);

    uint8_t r = _savedR, g = _savedG, b = _savedB;
    bool blank = (!_savedIsRainbow && r == 0 && g == 0 && b == 0);
    if (_savedIsRainbow || blank) {
      r = g = b = 255;
    }

    matrix.setPixel(_x, _y, matrix.solid(uint8_t(r * pulseBrightness()),
                                          uint8_t(g * pulseBrightness()),
                                          uint8_t(b * pulseBrightness())));
  }

  // Restores the pixel the cursor last drew over. Public so external
  // drawing code can clear the pulse before drawing its own overlay.
  //
  // NOTE: restores as a flat color -- a rainbow pixel underneath comes back
  // static rather than animated.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void restorePreviousPixel(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    if (_hasSavedColor && _lastDrawnX >= 0 && _lastDrawnY >= 0) {
      matrix.setPixel(_lastDrawnX, _lastDrawnY, matrix.solid(_savedR, _savedG, _savedB));
      _hasSavedColor = false;
    }
  }

  // Records the true background color at (x, y) so it can be restored later.
  template <typename ColorType>
  void saveBackground(const ColorType &base, int x, int y) {
    _savedR = base.r;
    _savedG = base.g;
    _savedB = base.b;
    _savedIsRainbow = base.isRainbow;
    _lastDrawnX = x;
    _lastDrawnY = y;
    _hasSavedColor = true;
  }

  // Tells the cursor that the pixel at its position is now permanently this
  // color, so it won't try to restore a stale background over it.
  void updateSavedColor(uint8_t r, uint8_t g, uint8_t b) {
    _savedR = r;
    _savedG = g;
    _savedB = b;
    _savedIsRainbow = false;
    _lastDrawnX = _x;
    _lastDrawnY = _y;
    _hasSavedColor = true;
  }

  // The shared breathing curve, exposed so overlays drawn by other classes
  // (e.g. a color preview) pulse in sync with the cursor itself.
  static float pulseBrightness() {
    float phase = millis() / 200.0f;
    float pulse = (sin(phase) + 1.0f) / 2.0f;
    return 0.05f + pulse * 0.25f;
  }

private:
  uint8_t _width, _height;
  int _x, _y;
  unsigned long _lastMoveTime = 0;

  bool _hasSavedColor = false;
  int _lastDrawnX = -1;
  int _lastDrawnY = -1;
  uint8_t _savedR = 0, _savedG = 0, _savedB = 0;
  bool _savedIsRainbow = false;
};