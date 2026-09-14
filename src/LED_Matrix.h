#pragma once
#include <Arduino.h>
#include <FastLED.h>

/*
 * LEDMatrix
 * ---------
 * A reusable wrapper around FastLED for driving a rectangular WS2812B
 * matrix wired in a serpentine pattern.
 */

template <uint8_t WIDTH, uint8_t HEIGHT, uint8_t DATA_PIN, EOrder COLOR_ORDER = GRB>
class LEDMatrix {
public:
  static constexpr uint16_t NUM_LEDS = uint16_t(WIDTH) * uint16_t(HEIGHT);

  // A pixel is either a flat RGB color or a procedurally-animated "rainbow" pattern.
  struct Color {
    bool isRainbow = false;

    // Flat color fields (used when isRainbow == false)
    uint8_t r = 0, g = 0, b = 0;

    // Rainbow pattern fields (used when isRainbow == true)
    int pattern   = 1;   // 1-4, selects which animation formula to use
    int offset    = 0;   // shifts the starting hue
    int rate      = 15;  // how fast the pattern animates over time
    int intensity = 25;  // how much hue changes between neighboring pixels
  };

  LEDMatrix() = default;

  // Solid RGB color, e.g. matrix.solid(255, 0, 0) for red.
  static Color solid(uint8_t r, uint8_t g, uint8_t b) {
    Color c;
    c.isRainbow = false;
    c.r = r;
    c.g = g;
    c.b = b;
    return c;
  }

  // Animated color. `pattern` selects the formula (1-4), `offset` shifts hue,
  // `rate` controls animation speed, `intensity` controls hue change between pixels.
  static Color rainbow(int pattern, int offset = 0, int rate = 15, int intensity = 25) {
    Color c;
    c.isRainbow = true;
    c.pattern = pattern;
    c.offset = offset;
    c.rate = rate;
    c.intensity = intensity;
    return c;
  }

  // Call once from setup(). Registers the LEDs with FastLED and blanks the display.
  void begin(uint8_t brightness = 12) {
    FastLED.addLeds<WS2812B, DATA_PIN, COLOR_ORDER>(_leds, NUM_LEDS);
    FastLED.setBrightness(brightness);
    clear();
    show();
  }

  // Change brightness at runtime (0-255).
  void setBrightness(uint8_t brightness) {
    FastLED.setBrightness(brightness);
  }

  // Blanks the internal pixel buffer and the physical LEDs.
  void clear() {
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        _matrix[y][x] = Color();
      }
    }
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
      _leds[i] = CRGB(0, 0, 0);
    }
  }

  // Sets a single pixel in the buffer. Out-of-range coordinates are ignored.
  void setPixel(uint8_t x, uint8_t y, Color c) {
    if (x >= WIDTH || y >= HEIGHT) return;
    _matrix[y][x] = c;
  }

  // Reads back whatever color is currently stored at (x, y). Out-of-range
  // coordinates return a default (blank) Color.
  Color getPixel(uint8_t x, uint8_t y) const {
    if (x >= WIDTH || y >= HEIGHT) return Color();
    return _matrix[y][x];
  }

  // Sets the whole buffer from an RGB array, e.g. uint8_t picture[HEIGHT][WIDTH][3].
  // Pixels that are (0,0,0) are left untouched (skipped) rather than overwritten,
  // matching the original behavior.
  void setRGB(uint8_t rgbMatrix[HEIGHT][WIDTH][3]) {
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        uint8_t r = rgbMatrix[y][x][0];
        uint8_t g = rgbMatrix[y][x][1];
        uint8_t b = rgbMatrix[y][x][2];
        if (r != 0 || g != 0 || b != 0) {
          setPixel(x, y, solid(r, g, b));
        }
      }
    }
  }

  // Applies color to every pixel where mask[y][x] is true.
  void setPixels(bool mask[HEIGHT][WIDTH], Color c) {
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        if (mask[y][x]) setPixel(x, y, c);
      }
    }
  }

  // Fills the entire buffer with a single color.
  void fill(Color c) {
    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        setPixel(x, y, c);
      }
    }
  }

  // Draws a rectangle outline with the given bottom-left corner, width, height, and color.
  void drawRect(float x, float y, float width, float height, Color c, bool fill = true) {
    for (uint8_t px = 0; px < WIDTH; px++) {
      for (uint8_t py = 0; py < HEIGHT; py++) {
        bool insideX = (px >= x) && (px < x + width);
        bool insideY = (py >= y) && (py < y + height);
        if (insideX && insideY) {
          if (fill || px == x || px == x + width - 1 || py == y || py == y + height - 1) {
            setPixel(px, py, c);
          }
        }
      }
    }
  }


  // Draws a filled circle centered at (center_x, center_y) with the given radius.
  void drawCircle(float center_x, float center_y, float radius, Color c, bool fill = true) {
    for (uint8_t x = 0; x < WIDTH; x++) {
      for (uint8_t y = 0; y < HEIGHT; y++) {
        float distance = sqrt(pow((x - center_x), 2) + pow((y - center_y), 2));
        if (distance < radius) {
          if (fill || abs(distance - radius) < 1.5f) {
            setPixel(x, y, c);
          }
        }
      }
    }
  }

  // Draws a diamond shape centered at (center_x, center_y) with the given size.
  void drawDiamond(float center_x, float center_y, float size, Color c, bool fill = true) {
    for (uint8_t x = 0; x < WIDTH; x++) {
      for (uint8_t y = 0; y < HEIGHT; y++) {
        float dx = abs(x - center_x);
        float dy = abs(y - center_y);
        if (dx + dy <= size) {
          if (fill || abs(dx + dy - size) < 1.5f) {
            setPixel(x, y, c);
          }
        }
      }
    }
  }

  // Draws a line segment from (x1,y1) to (x2,y2) with the given thickness.
  void drawLine(float x1, float y1, float x2, float y2, float thickness, Color c) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float length = sqrt(dx * dx + dy * dy);
    if (length == 0) return;

    // Unit vector along the line, and its perpendicular (for thickness testing).
    float ux = dx / length;
    float uy = dy / length;
    float px = -uy;
    float py = ux;
    float halfThick = thickness / 2.0f;

    for (uint8_t x = 0; x < WIDTH; x++) {
      for (uint8_t y = 0; y < HEIGHT; y++) {
        float vx = x - x1;
        float vy = y - y1;
        float proj = vx * ux + vy * uy;      // position along the line
        if (proj < 0 || proj > length) continue;
        float dist = fabs(vx * px + vy * py); // perpendicular distance from the line
        if (dist <= halfThick) {
          setPixel(x, y, c);
        }
      }
    }
  }

  // Draws a line starting at (x,y), going at angle_deg degrees, for `length` pixels.
  void drawLineAngle(float x, float y, float angle_deg, float length, float thickness, Color c) {
    float rad = angle_deg * PI / 180.0f;
    float x2 = x + length * cos(rad);
    float y2 = y + length * sin(rad);
    drawLine(x, y, x2, y2, thickness, c);
  }

  // Renders the pixel buffer to the physical LEDs (resolving rainbow animation
  // and serpentine wiring) and pushes it out via FastLED. Call this every loop().
  void update() {
    unsigned long t = millis() / 10;

    for (uint8_t y = 0; y < HEIGHT; y++) {
      for (uint8_t x = 0; x < WIDTH; x++) {
        uint16_t idx = ledIndex(x, y);
        const Color &c = _matrix[y][x];

        if (c.isRainbow) {
          _leds[idx] = renderRainbow(x, y, t, c);
        } else {
          _leds[idx] = CRGB(c.r, c.g, c.b);
        }
      }
    }
    show();
  }

private:
  CRGB _leds[NUM_LEDS];
  Color _matrix[HEIGHT][WIDTH];

  // Pushes the current LED buffer to the hardware.
  void show() {
    FastLED.show();
  }

  // Maps (x, y) matrix coordinates to a physical LED index, accounting for
  // serpentine wiring (every other row runs right-to-left).
  static uint16_t ledIndex(uint8_t x, uint8_t y) {
    return (y % 2 == 0) ? (y * WIDTH + x) : (y * WIDTH + (WIDTH - 1 - x));
  }

  // Computes the animated color for a rainbow pixel at time `t`.
  static CRGB renderRainbow(uint8_t x, uint8_t y, unsigned long t, const Color &c) {
    int off = c.offset + int(t * c.rate / 10);

    switch (c.pattern) {
      case 1:
        return CHSV((x * c.intensity + off) % 256, 255, 255);
      case 2:
        return CHSV(((x + y) * c.intensity + off) % 256, 255, 255);
      case 3: {
        float dx = x - (WIDTH - 1) / 2.0f;
        float dy = y - (HEIGHT - 1) / 2.0f;
        int hue = int(sqrt(dx * dx + dy * dy) * c.intensity * 2) + off;
        return CHSV(hue % 256, 255, 255);
      }
      default:
        return CHSV(off % 256, 255, 255);
    }
  }
};