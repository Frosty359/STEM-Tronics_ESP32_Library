#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "Joystick.h"

/*
 * MatrixCursor
 * ------------
 * Owns cursor position and interprets joystick button input as one of
 * four modes:
 *
 *   IDLE          - cursor pulses in place, moves with the stick.
 *   SELECTING     - button held (short tap so far): cursor sits still,
 *                   previews a color chosen from stick angle/distance.
 *   ERASING       - button held past LONG_PRESS_MS: cursor can move,
 *                   erases whatever pixel it's over as you drag it.
 *   LINE_PREVIEW  - after releasing from SELECTING: the selected color is
 *                   committed at that point, and a preview line follows
 *                   the cursor from there until the next tap commits it
 *                   permanently.
 *
 * NOTE ON BUTTON SEMANTICS: this assumes Joystick::pressed() is a LEVEL
 * reading -- true for the entire time the button is physically held down,
 * not just a single-frame edge. Short-press vs. long-press is timed here
 * with millis(). If your Joystick reports pressed() as an edge instead,
 * this will need a small adjustment.
 */
class MatrixCursor {
public:
  MatrixCursor(uint8_t width, uint8_t height, int startX = 0, int startY = 0)
    : _width(width), _height(height), _x(startX), _y(startY) {}

  int x() const { return _x; }
  int y() const { return _y; }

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

    float phase = millis() / 200.0f;
    float pulse = (sin(phase) + 1.0f) / 2.0f;
    float brightness = 0.05f + pulse * 0.25f;

    matrix.setPixel(_x, _y,
        matrix.solid(uint8_t(r * brightness),
                      uint8_t(g * brightness),
                      uint8_t(b * brightness)));
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void selectColor(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    restorePreviousPixel(matrix);

    using Color = typename LEDMatrix<W, H, PIN, ORDER>::Color;
    Color base = matrix.getPixel(_x, _y);
    saveBackground(base, _x, _y);

    uint8_t r, g, b;
    colorFromStick(stick, r, g, b);

    float phase = millis() / 200.0f;
    float pulse = (sin(phase) + 1.0f) / 2.0f;
    float brightness = 0.05f + pulse * 0.25f;

    matrix.setPixel(_x, _y,
        matrix.solid(uint8_t(r * brightness),
                      uint8_t(g * brightness),
                      uint8_t(b * brightness)));
  }

  // Permanently erases whatever pixel the cursor is currently over.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void erasePixel(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    matrix.setPixel(_x, _y, matrix.solid(0, 0, 0));
  }

  // Commits the color currently indicated by the stick at the cursor's
  // position, then anchors a new line-preview session starting from there.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void commitColorAndStartLine(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    restorePreviousPixel(matrix); // clean up the selection-preview pixel

    colorFromStick(stick, _lineR, _lineG, _lineB);
    matrix.setPixel(_x, _y, matrix.solid(_lineR, _lineG, _lineB));

    _lineStartX = _x;
    _lineStartY = _y;
    _previewCount = 0; // fresh line, nothing previewed yet
  }

  // Draws a live, non-destructive preview line from the anchor point to
  // the cursor's current position, in the committed line color.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawLinePreview(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    uint8_t newX[MAX_PREVIEW_PIXELS], newY[MAX_PREVIEW_PIXELS];
    uint8_t newCount = bresenhamLine(_lineStartX, _lineStartY, _x, _y,
                                      newX, newY, MAX_PREVIEW_PIXELS);

    // Restore any previously-previewed pixels no longer part of the line.
    for (uint8_t i = 0; i < _previewCount; i++) {
      bool stillInLine = false;
      for (uint8_t j = 0; j < newCount; j++) {
        if (_previewBackup[i].x == newX[j] && _previewBackup[i].y == newY[j]) {
          stillInLine = true;
          break;
        }
      }
      if (!stillInLine) {
        // NOTE: restores as a flat color, same limitation as
        // restorePreviousPixel() -- a rainbow pixel underneath won't get
        // its animation back, just its last-seen solid color.
        matrix.setPixel(_previewBackup[i].x, _previewBackup[i].y,
            matrix.solid(_previewBackup[i].r, _previewBackup[i].g, _previewBackup[i].b));
      }
    }

    // Rebuild the backup list to match the current line, capturing the
    // true background only the first time a pixel is touched.
    PixelBackup rebuilt[MAX_PREVIEW_PIXELS];
    uint8_t rebuiltCount = 0;
    for (uint8_t j = 0; j < newCount && rebuiltCount < MAX_PREVIEW_PIXELS; j++) {
      PixelBackup entry;
      bool found = false;
      for (uint8_t i = 0; i < _previewCount; i++) {
        if (_previewBackup[i].x == newX[j] && _previewBackup[i].y == newY[j]) {
          entry = _previewBackup[i];
          found = true;
          break;
        }
      }
      if (!found) {
        auto c = matrix.getPixel(newX[j], newY[j]);
        entry.x = newX[j];
        entry.y = newY[j];
        entry.r = c.r;
        entry.g = c.g;
        entry.b = c.b;
      }
      rebuilt[rebuiltCount++] = entry;
    }
    for (uint8_t i = 0; i < rebuiltCount; i++) _previewBackup[i] = rebuilt[i];
    _previewCount = rebuiltCount;

    // Draw the preview line.
    for (uint8_t j = 0; j < newCount; j++) {
      matrix.setPixel(newX[j], newY[j], matrix.solid(_lineR, _lineG, _lineB));
    }
  }

  // Commits the previewed line permanently and clears preview state.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void commitLine(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    matrix.drawLine((float)_lineStartX, (float)_lineStartY,
                     (float)_x, (float)_y, 1.0f,
                     matrix.solid(_lineR, _lineG, _lineB));
    _previewCount = 0;
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void handleInputs(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    bool isPressed = stick.pressing(); // level: physically held right now
    bool justPressed = isPressed && !_wasPressed;

    switch (_mode) {
      case Mode::IDLE:
        if (justPressed) {
          _pressStartTime = millis();
          _mode = Mode::SELECTING;
        } else {
          drawPulse(matrix);
          moveCursor(stick);
        }
        break;

      case Mode::SELECTING:
        selectColor(matrix, stick);
        if (!isPressed) {
          _mode = Mode::SELECTCOLOR;
        } else if (millis() - _pressStartTime >= LONG_PRESS_MS) {
          // Held long enough: switch to erase mode instead.
          restorePreviousPixel(matrix);
          _mode = Mode::ERASING;
        }
        break;

      case Mode::SELECTCOLOR:
        selectColor(matrix, stick);
        if (justPressed) {
          commitColorAndStartLine(matrix, stick);
          _mode = Mode::LINE_PREVIEW;
        }
        break;

      case Mode::ERASING:
        erasePixel(matrix);
        moveCursor(stick); // drag to erase a swath of pixels
        if (!isPressed) {
          _mode = Mode::IDLE;
        }
        break;

      case Mode::LINE_PREVIEW:
        drawLinePreview(matrix);
        moveCursor(stick);
        if (justPressed) {
          commitLine(matrix);
          _mode = Mode::IDLE;
        }
        break;
    }

    _wasPressed = isPressed;
  }

  // Reads the joystick and updates the cursor/matrix accordingly. Call this
  // once per loop() -- the only cursor-related call main.cpp needs.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void update(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    stick.update();
    handleInputs(matrix, stick);
  }

private:
  enum class Mode { IDLE, SELECTING, SELECTCOLOR, ERASING, LINE_PREVIEW };

  static const unsigned long LONG_PRESS_MS = 400;
  // Generous upper bound on how many pixels a single preview line can
  // cover -- comfortably above the diagonal of a 16x16 matrix (~23px).
  // Raise this if you use a much larger matrix.
  static const uint8_t MAX_PREVIEW_PIXELS = 64;

  struct PixelBackup {
    uint8_t x = 0, y = 0;
    uint8_t r = 0, g = 0, b = 0;
  };

  uint8_t _width, _height;
  int _x, _y;
  unsigned long _lastMoveTime = 0;

  Mode _mode = Mode::IDLE;
  bool _wasPressed = false;
  unsigned long _pressStartTime = 0;

  // Single-pixel save/restore, used by drawPulse() and selectColor().
  mutable bool _hasSavedColor = false;
  mutable int _lastDrawnX = -1;
  mutable int _lastDrawnY = -1;
  mutable uint8_t _savedR = 0, _savedG = 0, _savedB = 0;
  mutable bool _savedIsRainbow = false;

  // Line-preview state.
  uint8_t _lineR = 0, _lineG = 0, _lineB = 0;
  int _lineStartX = 0, _lineStartY = 0;
  PixelBackup _previewBackup[MAX_PREVIEW_PIXELS];
  uint8_t _previewCount = 0;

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

  // Converts the stick's current tilt into a color: angle picks hue,
  // distance from center picks saturation (full brightness always).
  static void colorFromStick(Joystick &stick, uint8_t &r, uint8_t &g, uint8_t &b) {
    float nx = stick.xNorm();
    float ny = stick.yNorm();

    float dist = sqrtf(nx * nx + ny * ny);
    if (dist < 0.15f)      dist = 0.0f;
    else if (dist > 1.0f)  dist = 1.0f;

    float angle = atan2f(ny, nx) * (180.0f / M_PI);
    if (angle < 0.0f) angle += 360.0f;

    hsvToRgb(angle, dist, 1.0f, r, g, b);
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

  // Standard Bresenham line algorithm: writes the integer pixel coordinates
  // from (x0,y0) to (x1,y1) into outX/outY, up to maxCount points.
  static uint8_t bresenhamLine(int x0, int y0, int x1, int y1,
                                uint8_t outX[], uint8_t outY[], uint8_t maxCount) {
    int dx = abs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    uint8_t count = 0;
    int x = x0, y = y0;

    while (true) {
      if (count < maxCount) {
        outX[count] = (uint8_t)x;
        outY[count] = (uint8_t)y;
        count++;
      }
      if (x == x1 && y == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x += sx; }
      if (e2 <= dx) { err += dx; y += sy; }
    }
    return count;
  }
};