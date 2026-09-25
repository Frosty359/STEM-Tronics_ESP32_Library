#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"
#include "Joystick.h"
#include "MatrixCursor.h"
#include "IMU.h"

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
 *                 to commit it (red). Committing toggles each pixel the
 *                 line touches: empty cells become wall, existing wall
 *                 cells are erased -- so drawing back over a wall removes
 *                 it. Long-press when finished building.
 *   PLAY        - cursor jumps to the start point and can only move through
 *                 open cells; walls block it. Reach the end to win.
 *   WIN         - end flashes and a couple of rings ripple outward from it;
 *                 tap to build a new maze from scratch.
 *
 * WHY A SEPARATE WALL GRID:
 * The matrix is a display buffer, not game state. Asking "is this pixel
 * red?" to detect a wall would break as soon as the cursor pulse dims the
 * pixel it's sitting on. So _walls[][] is the source of truth, and the
 * matrix is redrawn from it every frame. That also means preview lines and
 * the cursor need no save/restore bookkeeping -- the next redraw erases them.
 *
 * Assumes Joystick::pressing() is a LEVEL reading (true the whole time the
 * button is held), same as MatrixDrawer.
 */
class MatrixMaze {
public:
  explicit MatrixMaze(MatrixCursor &cursor) : _cursor(cursor) {
    clearWalls();
  }

  // Call once per loop(). Reads the stick (for menu/button input in every
  // mode) and the IMU (for tilt movement, used only in PLAY) and drives
  // the state machine.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void update(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick, IMU &imu) {
    stick.update();
    imu.update();
    handleInputs(matrix, stick, imu);
    drawMaze(matrix);
    drawCursor(matrix);
    if (_mode == Mode::WIN) drawWinAnimation(matrix);
  }

  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void handleInputs(LEDMatrix<W, H, PIN, ORDER> &matrix, Joystick &stick, IMU &imu) {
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
          if (!hasAnyWalls(W, H)) {
            generateRandomMaze(W, H); // empty board: build one instead of playing an open room
          }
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
        moveWithCollision(imu);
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

  // Wilson's algorithm operates on cells at every other matrix pixel
  // (0, 2, 4, ...), so the cell grid is half MAX_DIM in each dimension.
  static const uint8_t MAX_CELLS = MAX_DIM / 2;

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

  // Toggles every pixel the line touches: empty -> wall, wall -> empty.
  // That's what makes "draw a wall over an existing wall" erase it.
  void commitWallLine(int x0, int y0, int x1, int y1) {
    int px[MAX_LINE], py[MAX_LINE];
    uint8_t n = bresenhamLine(x0, y0, x1, y1, px, py, MAX_LINE);
    for (uint8_t i = 0; i < n; i++) {
      if (!isReserved(px[i], py[i]) &&
          px[i] >= 0 && py[i] >= 0 && px[i] < MAX_DIM && py[i] < MAX_DIM) {
        _walls[py[i]][px[i]] = !_walls[py[i]][px[i]];
      }
    }
  }

  bool hasAnyWalls(uint8_t w, uint8_t h) const {
    for (uint8_t y = 0; y < h; y++)
      for (uint8_t x = 0; x < w; x++)
        if (_walls[y][x]) return true;
    return false;
  }

  // Fills every cell with wall -- the starting state Wilson's algorithm
  // carves into, as opposed to clearWalls()'s "everything open" state.
  void fillWalls(uint8_t w, uint8_t h) {
    for (uint8_t y = 0; y < h; y++)
      for (uint8_t x = 0; x < w; x++)
        _walls[y][x] = true;
  }

  // Cell (cx, cy) lives on the matrix at (2*cx, 2*cy); the pixel between
  // two adjacent cells is their passage/wall.
  void openCell(int cx, int cy) { _walls[cy * 2][cx * 2] = false; }
  void openPassage(int cx, int cy, int nx, int ny) { _walls[cy + ny][cx + nx] = false; }

  // Wilson's algorithm: builds a uniform-random spanning tree over the cell
  // grid using loop-erased random walks, which is what makes it produce an
  // actual maze (every cell reachable by exactly one path, no loops, no
  // isolated pockets) rather than random clutter.
  //
  // The trick that avoids needing a dynamic path stack: cellDir[y][x] records
  // which direction the walk left cell (x,y) in. If the walk revisits a cell
  // already recorded in this walk, overwriting its direction automatically
  // erases the loop -- by the time we trace the path back, only the direction
  // recorded on THIS pass through each cell survives.
  void wilsonsCarve(uint8_t cellsW, uint8_t cellsH) {
    static bool inMaze[MAX_CELLS][MAX_CELLS];
    static int8_t cellDir[MAX_CELLS][MAX_CELLS];
    const int dxs[4] = { 0, 0, -1, 1 };
    const int dys[4] = { -1, 1, 0, 0 };

    for (uint8_t y = 0; y < cellsH; y++)
      for (uint8_t x = 0; x < cellsW; x++)
        inMaze[y][x] = false;

    int startCx = random(0, cellsW);
    int startCy = random(0, cellsH);
    inMaze[startCy][startCx] = true;
    openCell(startCx, startCy);

    uint16_t remaining = (uint16_t)cellsW * cellsH - 1;

    while (remaining > 0) {
      // Pick a random cell not yet in the maze to start this walk from.
      int wx, wy;
      do {
        wx = random(0, cellsW);
        wy = random(0, cellsH);
      } while (inMaze[wy][wx]);

      for (uint8_t y = 0; y < cellsH; y++)
        for (uint8_t x = 0; x < cellsW; x++)
          cellDir[y][x] = -1;

      // Loop-erased random walk until it wanders into the existing maze.
      int cx = wx, cy = wy;
      while (!inMaze[cy][cx]) {
        int d, nx, ny;
        do {
          d = random(0, 4);
          nx = cx + dxs[d];
          ny = cy + dys[d];
        } while (nx < 0 || ny < 0 || nx >= cellsW || ny >= cellsH);
        cellDir[cy][cx] = (int8_t)d;
        cx = nx;
        cy = ny;
      }

      // Retrace from the walk's start, carving as we go, following only
      // the LAST-recorded direction for each cell -- any loop the walk
      // took got overwritten above and simply isn't retraced.
      cx = wx;
      cy = wy;
      while (!inMaze[cy][cx]) {
        inMaze[cy][cx] = true;
        remaining--;
        openCell(cx, cy);
        int d = cellDir[cy][cx];
        int nx = cx + dxs[d];
        int ny = cy + dys[d];
        openPassage(cx, cy, nx, ny);
        cx = nx;
        cy = ny;
      }
    }
  }

  // Carves every pixel of a straight horizontal-or-vertical line open.
  // Used by bridgeToNearestCell()'s two legs -- kept separate from
  // commitWallLine/bresenhamLine's general use since this one always OPENS
  // (never toggles) and doesn't need the reserved-cell check.
  void carveStraight(int x0, int y0, int x1, int y1) {
    int px[MAX_LINE], py[MAX_LINE];
    uint8_t n = bresenhamLine(x0, y0, x1, y1, px, py, MAX_LINE);
    for (uint8_t i = 0; i < n; i++) {
      if (px[i] >= 0 && py[i] >= 0 && px[i] < MAX_DIM && py[i] < MAX_DIM) {
        _walls[py[i]][px[i]] = false;
      }
    }
  }

  // Carves a straight corridor from (x, y) to the nearest maze cell, so a
  // freely-chosen start/end point (which won't generally land exactly on
  // the cell lattice) ends up connected to the generated maze.
  //
  // This has to be an L-shaped path (horizontal leg, then vertical leg),
  // NOT a single diagonal line: the game only checks/moves orthogonally
  // (see isSolvable()'s 4-directional BFS and moveWithCollision()), so a
  // direct diagonal step between (x,y) and its nearest cell -- which
  // happens whenever x and y are BOTH odd, e.g. the far corner (W-1,H-1)
  // -- would carve both endpoints open without ever touching the cell that
  // makes them orthogonally adjacent, leaving them open but unreachable.
  void bridgeToNearestCell(int x, int y, uint8_t cellsW, uint8_t cellsH) {
    int cx = constrain(x / 2, 0, cellsW - 1);
    int cy = constrain(y / 2, 0, cellsH - 1);
    int targetX = cx * 2, targetY = cy * 2;

    carveStraight(x, y, targetX, y);              // horizontal leg
    carveStraight(targetX, y, targetX, targetY);  // vertical leg
  }

  // BFS flood fill from the start cell: true if the end cell is reachable
  // through open (non-wall) cells. Used as generateRandomMaze()'s final
  // safety net. The visited/queue buffers are `static` so they live in
  // .bss rather than on the stack -- at MAX_DIM=32 that's ~3KB, too much
  // to want on the stack of a function called from deep in input handling.
  bool isSolvable(uint8_t w, uint8_t h) {
    static bool visited[MAX_DIM][MAX_DIM];
    for (uint8_t y = 0; y < h; y++)
      for (uint8_t x = 0; x < w; x++)
        visited[y][x] = false;

    static uint8_t qx[MAX_DIM * MAX_DIM];
    static uint8_t qy[MAX_DIM * MAX_DIM];
    uint16_t head = 0, tail = 0;

    qx[tail] = (uint8_t)_startX;
    qy[tail] = (uint8_t)_startY;
    tail++;
    visited[_startY][_startX] = true;

    const int dxs[4] = { 1, -1, 0, 0 };
    const int dys[4] = { 0, 0, 1, -1 };

    while (head < tail) {
      uint8_t cx = qx[head], cy = qy[head];
      head++;
      if (cx == _endX && cy == _endY) return true;

      for (uint8_t d = 0; d < 4; d++) {
        int nx = cx + dxs[d];
        int ny = cy + dys[d];
        if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
        if (visited[ny][nx] || _walls[ny][nx]) continue;
        visited[ny][nx] = true;
        qx[tail] = (uint8_t)nx;
        qy[tail] = (uint8_t)ny;
        tail++;
      }
    }
    return false;
  }

  // Builds a random maze with Wilson's algorithm, then bridges the
  // already-placed start/end points into it. isSolvable() is kept as a
  // cheap final safety net -- construction should always yield a solvable
  // board, but if something's ever off, this falls back to an empty one
  // rather than trapping the player.
  void generateRandomMaze(uint8_t w, uint8_t h) {
    uint8_t cellsW = w / 2;
    uint8_t cellsH = h / 2;

    if (cellsW == 0 || cellsH == 0 || cellsW > MAX_CELLS || cellsH > MAX_CELLS) {
      clearWalls();
      return;
    }

    fillWalls(w, h);
    wilsonsCarve(cellsW, cellsH);
    bridgeToNearestCell(_startX, _startY, cellsW, cellsH);
    bridgeToNearestCell(_endX, _endY, cellsW, cellsH);

    if (!isSolvable(w, h)) {
      clearWalls(); // shouldn't happen, but never leave an unplayable maze
    }
  }

  void startPlaying() {
    _cursor.setPosition(_startX, _startY);
    _lastPlayMove = millis();
    _mode = Mode::PLAY;
  }

  // Stepped movement that refuses to enter a wall. This is why PLAY can't
  // just call _cursor.moveCursor() -- that moves unconditionally.
  //
  // Templated on the input source rather than hardcoded to Joystick: both
  // Joystick and IMU expose xNorm()/yNorm() in the same -1..1 shape, so
  // this works unchanged for either -- it's what lets PLAY read tilt from
  // the IMU while every other mode still reads the stick.
  template <typename InputSource>
  void moveWithCollision(InputSource &input) {
    if (millis() - _lastPlayMove < PLAY_MOVE_MS) return;

    float nx = input.xNorm();
    float ny = input.yNorm();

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

    // Live preview of the wall line currently being drawn. Colored per
    // pixel: dim red where it'll add a wall, dim gray where it'll erase
    // one that's already there (see commitWallLine's toggle logic).
    if (_mode == Mode::DRAWWALL && _hasAnchor) {
      int px[MAX_LINE], py[MAX_LINE];
      uint8_t n = bresenhamLine(_anchorX, _anchorY, _cursor.x(), _cursor.y(),
                                px, py, MAX_LINE);
      for (uint8_t i = 0; i < n; i++) {
        if (!isReserved(px[i], py[i])) {
          bool willErase = isWall(px[i], py[i]);
          matrix.setPixel(px[i], py[i],
              willErase ? matrix.solid(70, 70, 70) : matrix.solid(60, 0, 0));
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

  // A couple of rings expand outward from the end point on a loop, each
  // fading out as it grows, using drawCircle's fill=false outline mode.
  // The two rings are offset by half a cycle so a new one starts as the
  // other fades -- a simple ripple effect.
  template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
  void drawWinAnimation(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    const float period = 1500.0f;       // ms for one ring's full expansion
    const float maxRadius = sqrtf(float(W) * W + float(H) * H) / 2.0f + 1.0f;
    const uint8_t RING_COUNT = 2;

    unsigned long elapsed = millis() - _winTime;

    for (uint8_t ring = 0; ring < RING_COUNT; ring++) {
      float offset = ring * (period / RING_COUNT);
      float phase = fmodf((float)elapsed + offset, period) / period; // 0..1, loops
      float radius = phase * maxRadius;
      uint8_t brightness = uint8_t(150.0f * (1.0f - phase)); // fades as it grows

      matrix.drawCircle((float)_endX, (float)_endY, radius,
                         matrix.solid(0, brightness, 0), false);
    }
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