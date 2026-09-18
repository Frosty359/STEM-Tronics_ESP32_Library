#pragma once
#include "LED_Matrix.h"

template <uint8_t WIDTH = 16, uint8_t HEIGHT = 16, uint8_t DATA_PIN = 5>
class MatrixAvatar {
private:
  LEDMatrix<WIDTH, HEIGHT, DATA_PIN>& _matrix;
  uint8_t _grid[HEIGHT][WIDTH];
  const uint8_t (*_palette)[3] = nullptr;
  size_t _paletteSize = 0;

  // Handles shifting pixel coordinates in grid
  void shift(int dx, int dy, int targetColor) {
    uint8_t temp[HEIGHT][WIDTH];

    // Prepare temporary grid (preserve static pixels)
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        if (targetColor != -1 && _grid[y][x] != targetColor) {
          temp[y][x] = _grid[y][x];
        } else {
          temp[y][x] = 0;
        }
      }
    }

    // Move target colors to new coordinates
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        uint8_t color = _grid[y][x];

        if ((targetColor == -1 && color != 0) || (targetColor != -1 && color == targetColor)) {
          int newX = x + dx;
          int newY = y + dy;

          if (newX >= 0 && newX < WIDTH && newY >= 0 && newY < HEIGHT) {
            temp[newY][newX] = color;
          }
        }
      }
    }

    // Save new grid state
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        _grid[y][x] = temp[y][x];
      }
    }
  }

public:
  MatrixAvatar(LEDMatrix<WIDTH, HEIGHT, DATA_PIN>& matrix) : _matrix(matrix) {
    memset(_grid, 0, sizeof(_grid));
  }

  template <size_t PALETTE_SIZE>
  void load(const uint8_t grid[HEIGHT][WIDTH], const uint8_t (&palette)[PALETTE_SIZE][3]) {
    _palette = palette;
    _paletteSize = PALETTE_SIZE;
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        _grid[y][x] = grid[y][x];
      }
    }
  }

  void draw() {
    if (!_palette) return;

    uint8_t rgbBuffer[HEIGHT][WIDTH][3];
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        // Flips Y index so row 0 in array renders at top of matrix
        uint8_t colorIdx = _grid[HEIGHT - 1 - y][x];

        if (colorIdx < _paletteSize) {
          rgbBuffer[y][x][0] = _palette[colorIdx][0];
          rgbBuffer[y][x][1] = _palette[colorIdx][1];
          rgbBuffer[y][x][2] = _palette[colorIdx][2];
        } else {
          rgbBuffer[y][x][0] = 0;
          rgbBuffer[y][x][1] = 0;
          rgbBuffer[y][x][2] = 0;
        }
      }
    }

    _matrix.clear();           // Wipe matrix buffer[cite: 1]
    _matrix.setRGB(rgbBuffer); // Apply translated RGB frame[cite: 1]
    _matrix.update();          // Render to hardware[cite: 1]
  }

  void moveUp(int color = -1)    { shift(0, -1, color); }
  void moveDown(int color = -1)  { shift(0, 1, color); }
  void moveLeft(int color = -1)  { shift(-1, 0, color); }
  void moveRight(int color = -1) { shift(1, 0, color); }
};