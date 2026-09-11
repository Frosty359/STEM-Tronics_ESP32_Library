#include <Arduino.h>
#include "LED_Matrix.h"

// Draws Navi the Fairy onto a 16x16 LED matrix
template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER>
void drawNavi(LEDMatrix<W, H, PIN, ORDER> &matrix, int offsetX = 0, int offsetY = 0) {
  // 1. Color Palette Definitions
  typename LEDMatrix<W, H, PIN, ORDER>::Color palette[] = {
    LEDMatrix<W, H, PIN, ORDER>::solid(0, 0, 0),        // 0: Blank (Transparent)
    LEDMatrix<W, H, PIN, ORDER>::solid(210, 230, 255),  // 1: Wing Highlight (Bright White-Blue)
    LEDMatrix<W, H, PIN, ORDER>::solid(130, 155, 195),  // 2: Wing Shadow (Soft Translucent Blue)
    LEDMatrix<W, H, PIN, ORDER>::solid(0, 35, 80),      // 3: Orb Outer Rim (Dark Navy)
    LEDMatrix<W, H, PIN, ORDER>::solid(0, 100, 210),    // 4: Orb Body (Deep Blue)
    LEDMatrix<W, H, PIN, ORDER>::solid(0, 200, 255),    // 5: Orb Inner Glow (Cyan)
    LEDMatrix<W, H, PIN, ORDER>::solid(240, 250, 255),  // 6: Core Highlight (White)
    LEDMatrix<W, H, PIN, ORDER>::solid(60, 220, 255)    // 7: Fairy Dust Sparkles (Light Cyan)
  };

  // 2. 16x16 Pixel Art Map
  static const uint8_t PROGMEM naviSprite[16][16] = {
    {0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 1, 1, 2, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2},
    {0, 0, 0, 1, 1, 2, 0, 0, 0, 2, 2, 1, 1, 1, 2, 0},
    {0, 0, 0, 0, 3, 3, 3, 3, 2, 1, 1, 1, 2, 2, 0, 0},
    {0, 0, 0, 3, 4, 4, 4, 4, 3, 1, 1, 2, 2, 0, 0, 0},
    {0, 0, 0, 3, 4, 5, 6, 4, 3, 2, 2, 2, 0, 0, 0, 0},
    {0, 0, 0, 3, 4, 6, 6, 4, 3, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 2, 2, 3, 4, 5, 4, 3, 0, 0, 7, 0, 0, 0, 0},
    {0, 2, 1, 1, 2, 3, 3, 3, 2, 0, 7, 7, 7, 0, 0, 0},
    {0, 0, 2, 2, 2, 0, 0, 2, 1, 2, 0, 7, 0, 0, 7, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 7, 7, 7, 0, 0, 7, 7, 7, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 7, 0, 0, 7, 0, 0}
  };

  // 3. Render Sprite to Matrix
  for (uint8_t y = 0; y < 16; y++) {
    for (uint8_t x = 0; x < 16; x++) {
      uint8_t colorIdx = pgm_read_byte(&naviSprite[y][x]);
      if (colorIdx != 0) { // Skip transparent background pixels
        // Invert Y coordinate so row 0 prints at the top (Y = 15)
        int targetY = (15 - y) + offsetY;
        int targetX = x + offsetX;
        
        matrix.setPixel(targetX, targetY, palette[colorIdx]);
      }
    }
  }
}