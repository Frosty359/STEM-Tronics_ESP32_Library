#pragma once

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

class ChristmasLights {
public:
  enum Mode : uint8_t {
    MODE_CLASSIC,      // red / green / warm white chase
    MODE_CANDY_CANE,   // red / white chase
    MODE_ICY,          // blue / white chase
    MODE_GOLDEN,       // gold / green chase
    MODE_TWINKLE,      // random sparkles that fade out
    MODE_ALTERNATE,    // red and green blocks that fade back and forth
    MODE_COUNT         // keep last: number of modes
  };

  // dataPin and ledCount are required, the rest are optional.
  ChristmasLights(uint8_t dataPin,
                  uint16_t ledCount,
                  uint8_t brightness = 60,
                  uint16_t stepDelayMs = 150,
                  uint8_t blockSize = 3,
                  bool moveForward = true)
    : _strip(ledCount, dataPin, NEO_GRB + NEO_KHZ800),
      _ledCount(ledCount),
      _brightness(brightness),
      _stepDelay(stepDelayMs),
      _blockSize(blockSize == 0 ? 1 : blockSize),
      _forward(moveForward) {}

  // Call once in setup()
  void begin() {
    _strip.begin();
    _strip.setBrightness(_brightness);
    _strip.clear();
    _strip.show();
  }

  // Optional: use a button (active LOW, e.g. the BOOT button on GPIO 0)
  // to cycle through the modes. update() takes care of the debouncing.
  void attachButton(uint8_t buttonPin) {
    _buttonPin = buttonPin;
    _hasButton = true;
    pinMode(_buttonPin, INPUT_PULLUP);
    _lastButtonState = digitalRead(_buttonPin);
  }

  // Call as often as possible in loop(). Never blocks.
  void update() {
    if (_hasButton) handleButton();

    unsigned long now = millis();
    if (now - _lastStep < intervalForMode()) return;
    _lastStep = now;

    switch (_mode) {
      case MODE_CLASSIC:
      case MODE_CANDY_CANE:
      case MODE_ICY:
      case MODE_GOLDEN:    stepChase();     break;
      case MODE_TWINKLE:   stepTwinkle();   break;
      case MODE_ALTERNATE: stepAlternate(); break;
      default: break;
    }
  }

  // ----- Mode control -----
  void nextMode()          { setMode((Mode)((_mode + 1) % MODE_COUNT)); }
  void setMode(Mode mode)  { _mode = mode; _offset = 0; _phase = 0; _strip.clear(); _strip.show(); }
  Mode getMode() const     { return _mode; }

  // ----- Runtime setters -----
  void setBrightness(uint8_t b)   { _brightness = b; _strip.setBrightness(b); }
  void setStepDelay(uint16_t ms)  { _stepDelay = ms; }
  void setBlockSize(uint8_t size) { _blockSize = size == 0 ? 1 : size; }
  void setDirection(bool forward) { _forward = forward; }

  const char* modeName() const {
    static const char* names[MODE_COUNT] = {
      "Classic", "Candy Cane", "Icy", "Golden", "Twinkle", "Alternate"
    };
    return names[_mode];
  }

private:
  Adafruit_NeoPixel _strip;
  uint16_t _ledCount;
  uint8_t  _brightness;
  uint16_t _stepDelay;
  uint8_t  _blockSize;
  bool     _forward;

  Mode          _mode = MODE_CLASSIC;
  uint16_t      _offset = 0;
  uint16_t      _phase = 0;
  unsigned long _lastStep = 0;

  // Button state
  uint8_t       _buttonPin = 0;
  bool          _hasButton = false;
  bool          _lastButtonState = HIGH;
  bool          _stableState = HIGH;
  unsigned long _lastDebounce = 0;
  static const unsigned long DEBOUNCE_MS = 40;

  // ---------- Helpers ----------
  static uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return Adafruit_NeoPixel::Color(r, g, b);
  }

  static uint32_t scaleColor(uint32_t c, uint8_t amount) {  // amount 0-255
    uint8_t r = ((c >> 16) & 0xFF) * amount / 255;
    uint8_t g = ((c >> 8)  & 0xFF) * amount / 255;
    uint8_t b = ( c        & 0xFF) * amount / 255;
    return rgb(r, g, b);
  }

  // Returns the palette for the current mode
  const uint32_t* palette(uint8_t &size) const {
    static const uint32_t classic[] = { rgb(255, 0, 0), rgb(0, 255, 0), rgb(255, 180, 60) };
    static const uint32_t candy[]   = { rgb(255, 0, 0), rgb(255, 255, 255) };
    static const uint32_t icy[]     = { rgb(0, 80, 255), rgb(180, 220, 255), rgb(0, 200, 255) };
    static const uint32_t golden[]  = { rgb(255, 170, 0), rgb(0, 200, 40) };

    switch (_mode) {
      case MODE_CANDY_CANE: size = 2; return candy;
      case MODE_ICY:        size = 3; return icy;
      case MODE_GOLDEN:     size = 2; return golden;
      case MODE_CLASSIC:
      default:              size = 3; return classic;
    }
  }

  unsigned long intervalForMode() const {
    switch (_mode) {
      case MODE_TWINKLE:   return max<unsigned long>(15, _stepDelay / 3);
      case MODE_ALTERNATE: return max<unsigned long>(10, _stepDelay / 5);
      default:             return _stepDelay;
    }
  }

  // ---------- Button ----------
  void handleButton() {
    bool reading = digitalRead(_buttonPin);
    if (reading != _lastButtonState) _lastDebounce = millis();
    _lastButtonState = reading;

    if (millis() - _lastDebounce > DEBOUNCE_MS && reading != _stableState) {
      _stableState = reading;
      if (_stableState == LOW) nextMode();   // pressed
    }
  }

  // ---------- Patterns ----------
  void stepChase() {
    uint8_t size;
    const uint32_t* pal = palette(size);
    const uint16_t cycleLen = _blockSize * size;

    for (uint16_t i = 0; i < _ledCount; i++) {
      uint16_t block = ((i + _offset) / _blockSize) % size;
      _strip.setPixelColor(i, pal[block]);
    }
    _strip.show();

    _offset = _forward ? (_offset + cycleLen - 1) % cycleLen
                       : (_offset + 1) % cycleLen;
  }

  void stepTwinkle() {
    static const uint32_t colors[] = {
      rgb(255, 0, 0), rgb(0, 255, 0), rgb(255, 180, 60), rgb(255, 255, 255)
    };

    // Fade everything a little
    for (uint16_t i = 0; i < _ledCount; i++) {
      _strip.setPixelColor(i, scaleColor(_strip.getPixelColor(i), 215));
    }
    // Light up a random pixel now and then
    if (random(100) < 60) {
      _strip.setPixelColor(random(_ledCount), colors[random(4)]);
    }
    _strip.show();
  }

  void stepAlternate() {
    // Triangle wave 0..255..0
    uint8_t wave = _phase < 256 ? _phase : 511 - _phase;
    const uint32_t red = rgb(255, 0, 0);
    const uint32_t green = rgb(0, 255, 0);

    for (uint16_t i = 0; i < _ledCount; i++) {
      bool even = ((i / _blockSize) % 2) == 0;
      _strip.setPixelColor(i, scaleColor(even ? red : green, even ? wave : 255 - wave));
    }
    _strip.show();

    _phase = (_phase + 4) % 512;
  }
};