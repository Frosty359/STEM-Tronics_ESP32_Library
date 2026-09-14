#pragma once
#include <Arduino.h>

// Joystick class for reading analog joystick input and button state
class Joystick {
public:
  Joystick(uint8_t xPin, uint8_t yPin, uint8_t btnPin)
    : _xPin(xPin), _yPin(yPin), _btnPin(btnPin) {}

  void begin() {
    pinMode(_btnPin, INPUT_PULLUP);

    // Average a few readings at rest to find the true center,
    // instead of assuming it's exactly 2048.
    long sumX = 0, sumY = 0;
    const int samples = 20;
    for (int i = 0; i < samples; i++) {
      sumX += analogRead(_xPin);
      sumY += analogRead(_yPin);
      delay(2);
    }
    _centerX = sumX / samples;
    _centerY = sumY / samples;
  }

  void update() {
    _x = analogRead(_xPin);
    _y = analogRead(_yPin);
    bool pressing = digitalRead(_btnPin) == LOW;
    if (pressing && !_pressing) {
    _pressed = !_pressed; // Flip the toggle state
    }
    _pressing = pressing;
  }

  // Normalized -1.0 .. 1.0, with dead zone handling
  float xNorm() const { return normalize(_x, _centerX); }
  float yNorm() const { return -(normalize(_y, _centerY)); }
  float getX() const { return _x; }
  float getY() const { return _y; }
  bool pressing() const { return _pressing; }
  bool pressed() const { return _pressed; }

private:
  uint8_t _xPin, _yPin, _btnPin;
  int _x = 512, _y = 512;
  int _centerX = 2048, _centerY = 2048; // fallback until begin() runs
  bool _pressing = false;
  bool _pressed = false;

  static float normalize(int raw, int center) {
    // Scale by the larger side of the range so +1/-1 are both reachable
    // even though center isn't exactly in the middle of 0..4095.
    float range = (raw >= center) ? (4095 - center) : center;
    float v = (raw - center) / range;

    if (fabs(v) < 0.1f) return 0.0f; // dead zone
    return constrain(v, -1.0f, 1.0f);
  }
};