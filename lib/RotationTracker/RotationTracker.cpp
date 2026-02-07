#include "RotationTracker.h"

RotationTracker::RotationTracker(AS5600* encoder, FRAM* memory, uint16_t framAddress) {
  _encoder = encoder;
  _memory = memory;
  _framAddress = framAddress;
  _rotations = 0;
  _lastAngle = 0;
  _lastSave = 0;
  _saveInterval = 5000;  // Save every 5 seconds
}

void RotationTracker::begin() {
  _encoder->begin();

  // Load saved rotation count from FRAM
  uint8_t high = _memory->read(_framAddress);
  uint8_t low = _memory->read(_framAddress + 1);
  _rotations = (int16_t)((high << 8) | low);

  // Initialize last angle
  _lastAngle = _encoder->readDegrees();
}

void RotationTracker::update() {
  float currentAngle = _encoder->readDegrees();
  float diff = currentAngle - _lastAngle;

  // Detect rotation crossover
  if (diff < -180) {
    _rotations++;  // Crossed 0 going forward (359 -> 0)
  } else if (diff > 180) {
    _rotations--;  // Crossed 0 going backward (0 -> 359)
  }

  _lastAngle = currentAngle;

  // Periodic save to FRAM
  if (millis() - _lastSave > _saveInterval) {
    save();
    _lastSave = millis();
  }
}

long RotationTracker::getTotalAngle() {
  return (_rotations * 360L) + (long)_lastAngle;
}

int RotationTracker::getRotations() {
  return _rotations;
}

float RotationTracker::getCurrentAngle() {
  return _lastAngle;
}

void RotationTracker::setRotations(int rotations) {
  _rotations = rotations;
  save();
}

void RotationTracker::save() {
  _memory->write(_framAddress, (_rotations >> 8) & 0xFF);
  _memory->write(_framAddress + 1, _rotations & 0xFF);
}
