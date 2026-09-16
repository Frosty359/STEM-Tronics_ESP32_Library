#pragma once
#include <Arduino.h>
#include "LED_Matrix.h"

// 16x16 Fairy Sprite Template stored in Flash memory
static const uint8_t PROGMEM NAVI_SPRITE[16][16] = {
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

enum FairyColor {
  COLOR_NAVI_BLUE,   // Classic Navi (Cyan / Blue)
  COLOR_TATL_GOLD,   // Tatl (Yellow / Gold)
  COLOR_TAEL_PURPLE, // Tael (Purple / Violet)
  COLOR_FAIRY_GREEN  // Healing Fairy (Emerald)
};

template <uint8_t W, uint8_t H, uint8_t PIN, EOrder ORDER = GRB>
class Navi {
public:
  Navi(int startX = 0, int startY = 0)
    : _x(startX), _y(startY), _colorScheme(COLOR_NAVI_BLUE),
      _flapSpeed(0.008f), _glowSpeed(0.005f), _hoverSpeed(0.0025f),
      _prevPixelCount(0) {}

  // Positioning & Color Controls
  void setPosition(int x, int y) { _x = x; _y = y; }
  void setColorScheme(FairyColor scheme) { _colorScheme = scheme; }
  void nextColor() {
    _colorScheme = static_cast<FairyColor>((_colorScheme + 1) % 4);
  }

  // Render & Update an animated frame inside Arduino loop
  void update(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    unsigned long ms = millis();

    // Hover uses two sine waves (vertical + a slower/smaller horizontal
    // one) so she drifts in a gentle figure-8 instead of a straight
    // up/down line - reads much more like an idling fairy.
    float hoverY = sin(ms * _hoverSpeed) * 1.2f;
    float hoverX = sin(ms * _hoverSpeed * 0.5f) * 0.6f;

    float flapVal  = sin(ms * _flapSpeed);                 // Wing flap cycle [-1 .. 1]
    float coreGlow = 0.80f + 0.20f * sin(ms * _glowSpeed);  // Breathing pulse

    renderFrame(matrix, flapVal, hoverX, hoverY, coreGlow, true, ms);
  }

  // Renders a single static frame: wings neutral, no hover offset, no
  // shimmer/twinkle animation. Useful for menus, a "resting" pose, or
  // anywhere you just want Navi drawn once without the idle animation.
  void drawStill(LEDMatrix<W, H, PIN, ORDER> &matrix) {
    renderFrame(matrix, 0.0f, 0.0f, 0.0f, 1.0f, false, 0);
  }

private:
  int _x;
  int _y;
  FairyColor _colorScheme;
  float _flapSpeed;
  float _glowSpeed;
  float _hoverSpeed;

  // The sprite has 99 non-transparent pixels; 100 gives a little headroom.
  static const uint8_t MAX_SPRITE_PIXELS = 100;
  int _prevPixelX[MAX_SPRITE_PIXELS];
  int _prevPixelY[MAX_SPRITE_PIXELS];
  uint8_t _prevPixelCount;

  // Wing pixels near their hinge (where they meet the orb) barely move;
  // wing pixels far from the hinge move the most - exactly like a real
  // wing swinging on a joint instead of the whole shape sliding around.
  static constexpr float WING_HINGE_X    = 6.0f; // roughly where wings meet the body, left-right
  static constexpr float UPPER_HINGE_Y   = 5.0f; // row where the upper wings attach to the orb
  static constexpr float LOWER_HINGE_Y   = 9.0f; // row where the lower wings attach to the orb
  static constexpr float WING_FLAP_AMOUNT = 0.3f; // how far the wing scales in/out around its hinge

  // Shared rendering path for both update() (animated) and drawStill()
  // (static). flapVal/hoverX/hoverY/coreGlow drive the pose; when
  // `animated` is false the time-based shimmer/twinkle effects are
  // skipped in favor of flat values, since ms is meaningless then.
  void renderFrame(LEDMatrix<W, H, PIN, ORDER> &matrix, float flapVal,
                    float hoverX, float hoverY, float coreGlow,
                    bool animated, unsigned long ms) {
    // Erase exactly the pixels we drew last frame before drawing the new
    // ones. This is what stops the sprite leaving a "trail" behind it as
    // it floats/flaps - without this, old pixel positions never get
    // turned back off.
    for (uint8_t i = 0; i < _prevPixelCount; i++) {
      matrix.setPixel(_prevPixelX[i], _prevPixelY[i],
        LEDMatrix<W, H, PIN, ORDER>::solid(0, 0, 0));
    }
    uint8_t newPixelCount = 0;

    int xShift = (int)round(hoverX);
    int yShift = (int)round(hoverY);

    // Upper and lower wing pairs scale in opposite phase (one pair
    // spreading while the other folds), like real wing pairs alternating.
    float upperScale = 1.0f + flapVal * WING_FLAP_AMOUNT;
    float lowerScale = 1.0f - flapVal * WING_FLAP_AMOUNT;

    // Palette lookup
    CRGB rimColor, coreColor, glowColor;
    getSchemeColors(_colorScheme, rimColor, coreColor, glowColor);

    for (uint8_t y = 0; y < 16; y++) {
      for (uint8_t x = 0; x < 16; x++) {
        uint8_t pixelType = pgm_read_byte(&NAVI_SPRITE[y][x]);
        if (pixelType == 0) continue; // Skip transparent pixel

        // Sprite-space position, in floating point so wing pixels can be
        // scaled toward/away from their hinge before rounding to a pixel.
        float sx = x;
        float sy = y;

        CRGB finalColor;

        switch (pixelType) {
          // --- WINGS (Highlights & Shadows) ---
          case 1:
          case 2: {
            // Scale this pixel's position around its wing's hinge point
            // instead of translating the whole wing - the hinge (closest
            // to the body) barely moves, the tip swings the most, so it
            // reads as a wing flapping on a joint and never separates
            // from the orb it's attached to.
            float hingeY = UPPER_HINGE_Y;
            float scale  = upperScale;
            if (y >= 9) {
              hingeY = LOWER_HINGE_Y;
              scale  = lowerScale;
            }
            sx = WING_HINGE_X + (x - WING_HINGE_X) * scale;
            sy = hingeY + (y - hingeY) * scale;

            // Wing sparkle / translucent shimmer
            float shimmer = animated
              ? (0.75f + 0.25f * sin(ms * 0.01f + x * 0.4f + y * 0.3f))
              : 1.0f;
            finalColor = (pixelType == 1) ? CRGB(210, 230, 255) : CRGB(130, 155, 195);
            finalColor.nscale8_video((uint8_t)(shimmer * 255));
            break;
          }

          // --- ORB RIM ---
          case 3:
            finalColor = rimColor;
            finalColor.nscale8_video((uint8_t)(coreGlow * 255));
            break;

          // --- ORB CORE BODY ---
          case 4:
            finalColor = coreColor;
            finalColor.nscale8_video((uint8_t)(coreGlow * 255));
            break;

          // --- INNER GLOW ---
          case 5:
            finalColor = glowColor;
            finalColor.nscale8_video((uint8_t)(coreGlow * 255));
            break;

          // --- CORE HIGHLIGHT ---
          case 6:
            finalColor = CRGB(245, 252, 255);
            break;

          // --- SPARKLES / FAIRY DUST ---
          case 7: {
            float brightness;
            if (animated) {
              // Independent twinkle using spatial phase offsets
              float twinkle = sin(ms * 0.008f + (x * 3.1f + y * 4.7f));
              brightness = (twinkle > 0.0f) ? (0.25f + 0.75f * twinkle) : 0.05f;
            } else {
              brightness = 0.6f; // fixed, non-twinkling brightness for a still frame
            }
            finalColor = glowColor;
            finalColor.nscale8_video((uint8_t)(brightness * 255));
            break;
          }
        }

        int targetX = (int)round(sx) + _x + xShift;
        int targetY = (int)round(15.0f - sy) + _y + yShift;

        matrix.setPixel(targetX, targetY,
          LEDMatrix<W, H, PIN, ORDER>::solid(finalColor.r, finalColor.g, finalColor.b)
        );

        // Remember exactly what we drew so next frame can erase just this,
        // but only if it actually landed on the matrix (otherwise we'd risk
        // "erasing" an unrelated pixel that happens to share coordinates
        // after wrap-around).
        if (targetX >= 0 && targetX < W && targetY >= 0 && targetY < H &&
            newPixelCount < MAX_SPRITE_PIXELS) {
          _prevPixelX[newPixelCount] = targetX;
          _prevPixelY[newPixelCount] = targetY;
          newPixelCount++;
        }
      }
    }

    _prevPixelCount = newPixelCount;
  }

  static void getSchemeColors(FairyColor scheme, CRGB &rim, CRGB &core, CRGB &glow) {
    switch (scheme) {
      case COLOR_TATL_GOLD:
        rim  = CRGB(110, 75, 0);
        core = CRGB(255, 175, 0);
        glow = CRGB(255, 230, 110);
        break;
      case COLOR_TAEL_PURPLE:
        rim  = CRGB(55, 0, 90);
        core = CRGB(170, 0, 230);
        glow = CRGB(225, 110, 255);
        break;
      case COLOR_FAIRY_GREEN:
        rim  = CRGB(0, 75, 25);
        core = CRGB(0, 210, 85);
        glow = CRGB(125, 255, 165);
        break;
      case COLOR_NAVI_BLUE:
      default:
        rim  = CRGB(0, 35, 80);
        core = CRGB(0, 100, 210);
        glow = CRGB(0, 200, 255);
        break;
    }
  }
};