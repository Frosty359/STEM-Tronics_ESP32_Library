#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "Joystick.h"

class MatrixCursor {
public:
  MatrixCursor(uint8_t width, uint8_t height, int startX = 0, int startY = 0)
    : _width(width), _height(height), _x(startX), _y(startY) {}

  int x() const { return _x; }
  int y() const { return _y; }

  void update(Joystick &stick, unsigned long moveDelayMs = 150) {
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

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawPulse(LEDMatrix<W, H, PIN, ORDER> &matrix) const {
    // 1. Restore the pixel from the previous frame before moving/drawing
    restorePreviousPixel(matrix);

    // 2. Save the pure, un-pulsed background color at current position
    using Color = typename LEDMatrix<W, H, PIN, ORDER>::Color;
    Color base = matrix.getPixel(_x, _y);
    saveBackground(base, _x, _y);

    // 3. Determine base color for pulse
    uint8_t r = _savedR, g = _savedG, b = _savedB;
    bool blank = (!_savedIsRainbow && r == 0 && g == 0 && b == 0);
    if (_savedIsRainbow || blank) {
      r = g = b = 255;
    }

    // 4. Calculate pulse intensity
    float phase = millis() / 200.0f;
    float pulse = (sin(phase) + 1.0f) / 2.0f;
    float brightness = 0.05f + pulse * 0.25f;

    // 5. Output cursor overlay
    matrix.setPixel(_x, _y,
        matrix.solid(uint8_t(r * brightness),
                      uint8_t(g * brightness),
                      uint8_t(b * brightness)));
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void selectColor(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) const {
    restorePreviousPixel(matrix);

    using Color = typename LEDMatrix<W, H, PIN, ORDER>::Color;
    Color base = matrix.getPixel(_x, _y);
    saveBackground(base, _x, _y);

    float nx = stick.xNorm(); 
    float ny = stick.yNorm();

    float dist = sqrtf(nx * nx + ny * ny);
    if (dist < 0.15f) {
      dist = 0.0f; 
    } else if (dist > 1.0f) {
      dist = 1.0f;
    }

    float angle = atan2f(ny, nx) * (180.0f / M_PI);
    if (angle < 0.0f) angle += 360.0f;

    uint8_t r, g, b;
    hsvToRgb(angle, dist, 1.0f, r, g, b);

    float phase = millis() / 200.0f;
    float pulse = (sin(phase) + 1.0f) / 2.0f;
    float brightness = 0.05f + pulse * 0.25f;

    matrix.setPixel(_x, _y,
        matrix.solid(uint8_t(r * brightness),
                     uint8_t(g * brightness),
                     uint8_t(b * brightness)));
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void commitColor(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) const {
    float nx = stick.xNorm();
    float ny = stick.yNorm();

    float dist = sqrtf(nx * nx + ny * ny);
    if (dist < 0.15f) {
      dist = 0.0f; 
    } else if (dist > 1.0f) {
      dist = 1.0f;
    }

    float angle = atan2f(ny, nx) * (180.0f / M_PI);
    if (angle < 0.0f) angle += 360.0f;

    uint8_t r, g, b;
    hsvToRgb(angle, dist, 1.0f, r, g, b);

    // Commit solid color permanently into matrix
    matrix.setPixel(_x, _y, matrix.solid(r, g, b));

    // Update saved state so the cursor knows this is the new background color
    _savedR = r;
    _savedG = g;
    _savedB = b;
    _savedIsRainbow = false;
    _lastDrawnX = _x;
    _lastDrawnY = _y;
    _hasSavedColor = true;
  }

private:
  uint8_t _width, _height;
  int _x, _y;
  unsigned long _lastMoveTime = 0;

  // State variables for non-destructive cursor rendering
  mutable bool _hasSavedColor = false;
  mutable int _lastDrawnX = -1;
  mutable int _lastDrawnY = -1;
  mutable uint8_t _savedR = 0, _savedG = 0, _savedB = 0;
  mutable bool _savedIsRainbow = false;

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void restorePreviousPixel(LEDMatrix<W, H, PIN, ORDER> &matrix) const {
    if (_hasSavedColor && _lastDrawnX >= 0 && _lastDrawnY >= 0) {
      matrix.setPixel(_lastDrawnX, _lastDrawnY, matrix.solid(_savedR, _savedG, _savedB));
      _hasSavedColor = false;
    }
  }

  template <typename ColorType>
  void saveBackground(const ColorType &base, int x, int y) const {
    _savedR = base.r;
    _savedG = base.g;
    _savedB = base.b;
    _savedIsRainbow = base.isRainbow;
    _lastDrawnX = x;
    _lastDrawnY = y;
    _hasSavedColor = true;
  }

  static void hsvToRgb(float h, float s, float v, uint8_t &r, uint8_t &g, uint8_t &b) {
      float c = v * s;
      float x = c * (1.0f - fabsf(fmodf(h / 60.0f, 2.0f) - 1.0f));
      float m = v - c;

      float r_f = 0, g_f = 0, b_f = 0;

      if (h < 60.0f)        { r_f = c; g_f = x; b_f = 0; }
      else if (h < 120.0f)  { r_f = x; g_f = c; b_f = 0; }
      else if (h < 180.0f)  { r_f = 0; g_f = c; b_f = x; }
      else if (h < 240.0f)  { r_f = 0; g_f = x; b_f = c; }
      else if (h < 300.0f)  { r_f = x; g_f = 0; b_f = c; }
      else                  { r_f = c; g_f = 0; b_f = x; }

      r = static_cast<uint8_t>((r_f + m) * 255.0f);
      g = static_cast<uint8_t>((g_f + m) * 255.0f);
      b = static_cast<uint8_t>((b_f + m) * 255.0f);
  }
};