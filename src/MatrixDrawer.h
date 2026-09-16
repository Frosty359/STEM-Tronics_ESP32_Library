#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "Joystick.h"
#include "MatrixCursor.h"

/*
 * MatrixDrawer
 * ------------
 * A paint tool built on top of a MatrixCursor. Owns everything that is
 * specific to *drawing*: the input state machine, stick-based color
 * selection, erasing, and line preview/commit.
 *
 * The cursor is passed in by reference rather than owned, so the same
 * cursor could be handed to a different tool (or a game) without the
 * drawing logic coming along with it.
 *
 * Modes:
 *   IDLE          - cursor pulses and moves normally.
 *   SELECTING     - button held: cursor sits still, previewing a color
 *                   picked from stick angle (hue) and distance (saturation).
 *   SELECTCOLOR   - button released from SELECTING: keep previewing until
 *                   the next press locks the color in.
 *   ERASING       - button held past LONG_PRESS_MS: drag to erase pixels.
 *   LINE_PREVIEW  - after locking a color: a preview line follows the
 *                   cursor from the anchor point until the next press
 *                   commits it permanently.
 *
 */
class MatrixDrawer {
public:
  explicit MatrixDrawer(MatrixCursor &cursor) : _cursor(cursor) {}

  // Call once per loop(). Reads the stick and drives the state machine.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void update(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    stick.update();
    handleInputs(matrix, stick);
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void handleInputs(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    bool isPressed = stick.pressing();
    bool justPressed = isPressed && !_wasPressed;

    switch (_mode) {
      case Mode::IDLE:
        if (justPressed) {
          _pressStartTime = millis();
          _mode = Mode::SELECTING;
        } else {
          _cursor.drawPulse(matrix);
          _cursor.moveCursor(stick);
        }
        break;

      case Mode::SELECTING:
        selectColor(matrix, stick);
        if (!isPressed) {
          _mode = Mode::SELECTCOLOR;
        } else if (millis() - _pressStartTime >= LONG_PRESS_MS) {
          _cursor.restorePreviousPixel(matrix);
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
        _cursor.moveCursor(stick);
        if (!isPressed) _mode = Mode::IDLE;
        break;

      case Mode::LINE_PREVIEW:
        drawLinePreview(matrix);
        _cursor.moveCursor(stick);
        if (justPressed) {
          commitLine(matrix);
          _mode = Mode::IDLE;
        }
        break;
    }

    _wasPressed = isPressed;
  }

  // Previews the stick-selected color at the cursor position, pulsing in
  // sync with the cursor's own breathing curve.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void selectColor(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    _cursor.restorePreviousPixel(matrix);

    int cx = _cursor.x(), cy = _cursor.y();
    _cursor.saveBackground(matrix.getPixel(cx, cy), cx, cy);

    uint8_t r, g, b;
    colorFromStick(stick, r, g, b);
    float brightness = MatrixCursor::pulseBrightness();

    matrix.setPixel(cx, cy, matrix.solid(uint8_t(r * brightness),
                                          uint8_t(g * brightness),
                                          uint8_t(b * brightness)));
  }

  // Permanently erases the pixel under the cursor.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void erasePixel(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    matrix.setPixel(_cursor.x(), _cursor.y(), matrix.solid(0, 0, 0));
    _cursor.updateSavedColor(0, 0, 0);
  }

  // Locks in the stick color at the cursor and anchors a line from there.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void commitColorAndStartLine(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    _cursor.restorePreviousPixel(matrix);

    colorFromStick(stick, _lineR, _lineG, _lineB);
    matrix.setPixel(_cursor.x(), _cursor.y(), matrix.solid(_lineR, _lineG, _lineB));
    _cursor.updateSavedColor(_lineR, _lineG, _lineB);

    _lineStartX = _cursor.x();
    _lineStartY = _cursor.y();
    _previewCount = 0;
  }

  // Non-destructive preview line from the anchor to the cursor.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawLinePreview(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    uint8_t newX[MAX_PREVIEW_PIXELS], newY[MAX_PREVIEW_PIXELS];
    uint8_t newCount = bresenhamLine(_lineStartX, _lineStartY,
                                      _cursor.x(), _cursor.y(),
                                      newX, newY, MAX_PREVIEW_PIXELS);

    // Restore previewed pixels that are no longer part of the line.
    for (uint8_t i = 0; i < _previewCount; i++) {
      bool stillInLine = false;
      for (uint8_t j = 0; j < newCount; j++) {
        if (_previewBackup[i].x == newX[j] && _previewBackup[i].y == newY[j]) {
          stillInLine = true;
          break;
        }
      }
      if (!stillInLine) {
        matrix.setPixel(_previewBackup[i].x, _previewBackup[i].y,
            matrix.solid(_previewBackup[i].r, _previewBackup[i].g, _previewBackup[i].b));
      }
    }

    // Rebuild the backup list, capturing true background only on first touch.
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

    for (uint8_t j = 0; j < newCount; j++) {
      matrix.setPixel(newX[j], newY[j], matrix.solid(_lineR, _lineG, _lineB));
    }
  }

  // Commits the previewed line permanently.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void commitLine(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    matrix.drawLine((float)_lineStartX, (float)_lineStartY,
                     (float)_cursor.x(), (float)_cursor.y(), 1.0f,
                     matrix.solid(_lineR, _lineG, _lineB));
    _cursor.updateSavedColor(_lineR, _lineG, _lineB);
    _previewCount = 0;
  }

private:
  enum class Mode { IDLE, SELECTING, SELECTCOLOR, ERASING, LINE_PREVIEW };

  static const unsigned long LONG_PRESS_MS = 400;
  static const uint8_t MAX_PREVIEW_PIXELS = 64;

  struct PixelBackup {
    uint8_t x = 0, y = 0;
    uint8_t r = 0, g = 0, b = 0;
  };

  MatrixCursor &_cursor;

  Mode _mode = Mode::IDLE;
  bool _wasPressed = false;
  unsigned long _pressStartTime = 0;

  uint8_t _lineR = 0, _lineG = 0, _lineB = 0;
  int _lineStartX = 0, _lineStartY = 0;
  PixelBackup _previewBackup[MAX_PREVIEW_PIXELS];
  uint8_t _previewCount = 0;

  // Stick tilt -> color: angle picks hue, distance picks saturation.
  static void colorFromStick(Joystick &stick, uint8_t &r, uint8_t &g, uint8_t &b) {
    float nx = stick.xNorm();
    float ny = stick.yNorm();

    float dist = sqrtf(nx * nx + ny * ny);
    if (dist < 0.15f)     dist = 0.0f;
    else if (dist > 1.0f) dist = 1.0f;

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

  // Standard Bresenham line: writes pixel coords from (x0,y0) to (x1,y1).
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