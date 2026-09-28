#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "MPU9250.h"

/*
 * IMU
 * ---
 * Thin wrapper around hideakitai/MPU9250 (^0.4.8) that mirrors Joystick.h's
 * interface -- begin(), update(), xNorm()/yNorm() in -1.0..1.0 -- so
 * anything written to take tilt input the way it takes joystick input can
 * be handed an IMU instead with no other changes (see MatrixMaze's PLAY
 * mode, which uses this for exactly that).
 *
 * xNorm()/yNorm() are derived from ROLL (tilt left/right) and PITCH (tilt
 * forward/back) -- the two axes that make sense for "tilt the board to
 * move a cursor." Yaw (compass heading) isn't used for movement, but is
 * exposed below along with the raw accel/gyro/mag axes in case you want
 * this for something other than tilt control (shake detection, step
 * counting, etc. -- hence a standalone wrapper rather than something
 * maze-specific).
 *
 */
class IMU {
public:
  // i2cAddress   - MPU9250 I2C address (0x68 with AD0 grounded, 0x69 if pulled high)
  // maxTiltDeg   - roll/pitch beyond this many degrees reads as full +-1.0
  // deadZoneDeg  - roll/pitch within this many degrees of level reads as 0
  // invertX/Y    - flip a normalized axis, if "tilt right" (or forward)
  //                ends up reading backwards for how you've mounted the board
  // sdaPin/sclPin- the I2C pins the IMU is actually wired to. Leave at -1
  //                (default) to use the board's default I2C pins instead --
  //                only pass these if you're using non-default pins, e.g.
  //                IMU imu(0x68, 25.0f, 4.0f, false, false, 19, 21) for
  //                SDA on GPIO19, SCL on GPIO21.
  explicit IMU(int sdaPin = -1, int sclPin = -1, bool invertX = false, bool invertY = false, float deadZoneDeg = 4.0f,
            float maxTiltDeg = 25.0f, uint8_t i2cAddress = 0x68)
    : _address(i2cAddress), _maxTilt(maxTiltDeg), _deadZone(deadZoneDeg),
      _invertX(invertX), _invertY(invertY), _sdaPin(sdaPin), _sclPin(sclPin) {}

  // Call once in setup(). If initWire is true (default) this calls
  // Wire.begin() for you -- using the sdaPin/sclPin passed to the
  // constructor if you gave any, otherwise the board's default I2C pins.
  // Pass initWire=false if you're calling Wire.begin() yourself elsewhere
  // (e.g. sharing the bus with another I2C device that already set it up).
  //
  // Runs accel/gyro calibration, which needs the board held still and
  // level right now -- this will pause briefly during begin() while that
  // runs. Returns false if the sensor wasn't found on the bus.
  bool begin(bool initWire = true) {
    if (initWire) {
      if (_sdaPin >= 0 && _sclPin >= 0) {
        Wire.begin(_sdaPin, _sclPin);
      } else {
        Wire.begin();
      }
    }

    if (!_mpu.setup(_address)) return false;

    _mpu.calibrateAccelGyro(); // board must be still & level at this moment
    //_mpu.calibrateMag();
    return true;
  }

  // Call once per loop(). Returns true when a fresh sample was read (the
  // sensor samples far faster than a typical loop, so this is normally
  // true every call) -- mirrors the underlying library's own convention.
  bool update() {
    return _mpu.update();
  }

  bool isConnected() { return _mpu.isConnected(); }

  // Re-runs accel/gyro calibration on demand (e.g. bound to a button).
  // Board must be held still and level while this runs.
  void calibrate() {
    _mpu.calibrateAccelGyro();
  }

  // Normalized -1.0 .. 1.0 tilt, with dead zone handling -- same shape as
  // Joystick::xNorm()/yNorm(), so anything driving a cursor from a stick
  // can be handed this instead.
  float xNorm() {
    float v = normalize(_mpu.getRoll());
    return _invertX ? -v : v;
  }
  float yNorm() {
    float v = normalize(_mpu.getPitch());
    return _invertY ? -v : v;
  }

  // Raw fused orientation, in degrees (airplane coordinates: X-forward,
  // Z-down). Roll = tilt left/right, pitch = tilt forward/back.
  float getRoll() { return _mpu.getRoll(); }
  float getPitch() { return _mpu.getPitch(); }
  float getYaw() { return _mpu.getYaw(); }

  // Raw sensor axes, for anything beyond tilt-as-a-stick.
  float getAccX() { return _mpu.getAccX(); }
  float getAccY() { return _mpu.getAccY(); }
  float getAccZ() { return _mpu.getAccZ(); }
  float getGyroX() { return _mpu.getGyroX(); }
  float getGyroY() { return _mpu.getGyroY(); }
  float getGyroZ() { return _mpu.getGyroZ(); }
  float getMagX() { return _mpu.getMagX(); }
  float getMagY() { return _mpu.getMagY(); }
  float getMagZ() { return _mpu.getMagZ(); }

private:
  MPU9250 _mpu;
  uint8_t _address;
  float _maxTilt;
  float _deadZone;
  bool _invertX, _invertY;
  int _sdaPin, _sclPin;

  // No _mpu access here, so this one's safely const.
  float normalize(float deg) const {
    if (fabs(deg) < _deadZone) return 0.0f;
    float v = deg / _maxTilt;
    return constrain(v, -1.0f, 1.0f);
  }
};