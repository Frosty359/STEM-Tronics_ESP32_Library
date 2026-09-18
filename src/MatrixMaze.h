#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "Joystick.h"
#include "MatrixCursor.h"

/*
 * MatrixMaze
 * ----------
 * A maze game built on a MatrixCursor. The cursor supplies position and
 * the hover pulse; this class supplies the rules.
 *
 * Flow:
 *   SELECTSTART - move the cursor, tap to place the start point (blue).
 *   SELECTEND   - move the cursor, tap to place the end point (green).
 *   DRAWWALL    - tap to anchor a wall line, move to preview it, tap again
 *                 to commit it (red). Long-press when finished building.
 *   PLAY        - cursor jumps to the start point and can only move through
 *                 open cells; walls block it. Reach the end to win.
 *   WIN         - end flashes; tap to build a new maze from scratch.
 *
 */
class MatrixMaze {
public:
  explicit MatrixMaze(MatrixCursor &cursor) : _cursor(cursor) {
    clearWalls();
  }

  // Call once per loop(). Reads the stick and drives the state machine.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void update(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    stick.update();
    handleInputs(matrix, stick);
    drawMaze(matrix);
    drawCursor(matrix);
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void handleInputs(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick) {
    bool isPressed = stick.pressing();
    bool justPressed = isPressed && !_wasPressed;
    bool justReleased = !isPressed && _wasPressed;

    if (justPressed) {
      _pressStartTime = millis();
      _longPressHandled = false;
    }

    // A long press only means something while building walls -- it's the
    // "I'm done, let me play" signal. Handled here rather than per-mode so
    // it fires once, the moment the threshold is crossed.
    bool longPress = isPressed && !_longPressHandled &&
                     (millis() - _pressStartTime >= LONG_PRESS_MS);

    switch (_mode) {
      case Mode::SELECTSTART:
        _cursor.moveCursor(stick);
        if (justReleased) {
          _startX = _cursor.x();
          _startY = _cursor.y();
          _hasStart = true;
          _mode = Mode::SELECTEND;
        }
        break;

      case Mode::SELECTEND:
        _cursor.moveCursor(stick);
        if (justReleased) {
          // Don't let the end sit on top of the start.
          if (_cursor.x() != _startX || _cursor.y() != _startY) {
            _endX = _cursor.x();
            _endY = _cursor.y();
            _hasEnd = true;
            _mode = Mode::DRAWWALL;
          }
        }
        break;

      case Mode::DRAWWALL:
        _cursor.moveCursor(stick);
        if (longPress) {
          _longPressHandled = true;
          _hasAnchor = false;      // discard any half-drawn wall
          startPlaying();
        } else if (justReleased && !_longPressHandled) {
          if (!_hasAnchor) {
            _anchorX = _cursor.x();
            _anchorY = _cursor.y();
            _hasAnchor = true;
          } else {
            commitWallLine(_anchorX, _anchorY, _cursor.x(), _cursor.y());
            _hasAnchor = false;
          }
        }
        break;

      case Mode::PLAY:
        moveWithCollision(stick);
        if (_cursor.x() == _endX && _cursor.y() == _endY) {
          _mode = Mode::WIN;
          _winTime = millis();
        }
        break;

      case Mode::WIN:
        // Wait for a tap, then start a fresh maze.
        if (justReleased) resetGame();
        break;
    }

    _wasPressed = isPressed;
  }

  // Lets main.cpp show progress/state if you want it.
  bool isPlaying() const { return _mode == Mode::PLAY; }
  bool hasWon() const { return _mode == Mode::WIN; }

  // Wipe everything and go back to placing the start point.
  void resetGame() {
    clearWalls();
    _hasStart = _hasEnd = _hasAnchor = false;
    _mode = Mode::SELECTSTART;
    _cursor.setPosition(0, 0);
  }

private:
  enum class Mode { SELECTSTART, SELECTEND, DRAWWALL, PLAY, WIN };

  static const unsigned long LONG_PRESS_MS = 400;
  static const unsigned long PLAY_MOVE_MS = 150;  // step cooldown while playing

  // Upper bound on matrix size the wall grid can hold. 32x32 bools = 1KB,
  // which is nothing on an ESP32. Raise if you use a bigger matrix.
  static const uint8_t MAX_DIM = 32;

  MatrixCursor &_cursor;

  Mode _mode = Mode::SELECTSTART;
  bool _wasPressed = false;
  unsigned long _pressStartTime = 0;
  bool _longPressHandled = false;

  bool _walls[MAX_DIM][MAX_DIM];

  int _startX = 0, _startY = 0;
  int _endX = 0, _endY = 0;
  bool _hasStart = false, _hasEnd = false;

  // Wall line being drawn right now (anchor -> cursor).
  int _anchorX = 0, _anchorY = 0;
  bool _hasAnchor = false;

  unsigned long _lastPlayMove = 0;
  unsigned long _winTime = 0;

  void clearWalls() {
    for (uint8_t y = 0; y < MAX_DIM; y++)
      for (uint8_t x = 0; x < MAX_DIM; x++)
        _walls[y][x] = false;
  }

  bool isWall(int x, int y) const {
    if (x < 0 || y < 0 || x >= MAX_DIM || y >= MAX_DIM) return true; // off-grid blocks
    return _walls[y][x];
  }

  // Walls can't be placed on the start or end squares, otherwise the maze
  // could be made unsolvable by accident.
  bool isReserved(int x, int y) const {
    if (_hasStart && x == _startX && y == _startY) return true;
    if (_hasEnd   && x == _endX   && y == _endY)   return true;
    return false;
  }

  void commitWallLine(int x0, int y0, int x1, int y1) {
    int px[MAX_LINE], py[MAX_LINE];
    uint8_t n = bresenhamLine(x0, y0, x1, y1, px, py, MAX_LINE);
    for (uint8_t i = 0; i < n; i++) {
      if (!isReserved(px[i], py[i]) &&
          px[i] >= 0 && py[i] >= 0 && px[i] < MAX_DIM && py[i] < MAX_DIM) {
        _walls[py[i]][px[i]] = true;
      }
    }
  }

  void startPlaying() {
    _cursor.setPosition(_startX, _startY);
    _lastPlayMove = millis();
    _mode = Mode::PLAY;
  }

  // Stepped movement that refuses to enter a wall. This is why PLAY can't
  // just call _cursor.moveCursor() -- that moves unconditionally.
  void moveWithCollision(Joystick &stick) {
    if (millis() - _lastPlayMove < PLAY_MOVE_MS) return;

    float nx = stick.xNorm();
    float ny = stick.yNorm();

    int dx = 0, dy = 0;
    if (nx > 0.5f)       dx = 1;
    else if (nx < -0.5f) dx = -1;

    if (ny > 0.5f)       dy = 1;
    else if (ny < -0.5f) dy = -1;

    if (dx == 0 && dy == 0) return;

    int targetX = _cursor.x() + dx;
    int targetY = _cursor.y() + dy;

    // Test each axis separately so sliding along a wall still works
    // instead of the whole diagonal move being rejected.
    if (dx != 0 && !isWall(targetX, _cursor.y())) {
      _cursor.setX(targetX);
    }
    if (dy != 0 && !isWall(_cursor.x(), targetY)) {
      _cursor.setY(targetY);
    }

    _lastPlayMove = millis();
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawMaze(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    matrix.clear();

    // Walls
    for (uint8_t y = 0; y < H; y++) {
      for (uint8_t x = 0; x < W; x++) {
        if (_walls[y][x]) matrix.setPixel(x, y, matrix.solid(120, 0, 0));
      }
    }

    // Live preview of the wall line currently being drawn.
    if (_mode == Mode::DRAWWALL && _hasAnchor) {
      int px[MAX_LINE], py[MAX_LINE];
      uint8_t n = bresenhamLine(_anchorX, _anchorY, _cursor.x(), _cursor.y(),
                                px, py, MAX_LINE);
      for (uint8_t i = 0; i < n; i++) {
        if (!isReserved(px[i], py[i])) {
          matrix.setPixel(px[i], py[i], matrix.solid(60, 0, 0)); // dimmer = not committed yet
        }
      }
    }

    // Start (blue) and end (green) markers. Once play begins, the cursor
    // itself is colored blue and sits on the start cell, so the separate
    // start marker would just be a redundant blue dot under it -- skip it.
    if (_hasStart && _mode != Mode::PLAY && _mode != Mode::WIN) {
      matrix.setPixel(_startX, _startY, matrix.solid(0, 0, 150));
    }
    if (_hasEnd) {
      bool flashOn = (_mode != Mode::WIN) || (((millis() - _winTime) / 150) % 2 == 0);
      matrix.setPixel(_endX, _endY,
                      flashOn ? matrix.solid(0, 150, 0) : matrix.solid(0, 0, 0));
    }
  }

  // Draws the cursor at full-fixed-color intensity (not adapted to
  // whatever's underneath, unlike MatrixCursor::drawPulse) so it stays
  // clearly visible even sitting on top of a same-hued preview line.
  // Color reflects what a tap would currently do:
  //   SELECTSTART        -> blue  (about to place the start point)
  //   SELECTEND          -> green (about to place the end point)
  //   DRAWWALL           -> red   (about to place a wall)
  //   PLAY / WIN         -> blue  (the cursor IS the start-colored player)
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawCursor(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    uint8_t r = 0, g = 0, b = 0;
    switch (_mode) {
      case Mode::SELECTSTART: b = 255; break;
      case Mode::SELECTEND:   g = 255; break;
      case Mode::DRAWWALL:    r = 255; break;
      case Mode::PLAY:
      case Mode::WIN:         b = 255; break;
    }

    float brightness = MatrixCursor::pulseBrightness();
    matrix.setPixel(_cursor.x(), _cursor.y(),
        matrix.solid(uint8_t(r * brightness),
                      uint8_t(g * brightness),
                      uint8_t(b * brightness)));
  }

  static const uint8_t MAX_LINE = 64;

  static uint8_t bresenhamLine(int x0, int y0, int x1, int y1,
                                int outX[], int outY[], uint8_t maxCount) {
    int dx = abs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    uint8_t count = 0;
    int x = x0, y = y0;

    while (true) {
      if (count < maxCount) {
        outX[count] = x;
        outY[count] = y;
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