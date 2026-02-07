#include "AS5600.h"

AS5600::AS5600(TwoWire* wire, uint8_t address) {
  _wire = wire;
  _address = address;
}

AS5600::AS5600(uint8_t address) {
  _wire = &Wire;
  _address = address;
}

void AS5600::begin() {
  // AS5600 doesn't need initialization
}

int AS5600::readRaw() {
  _wire->beginTransmission(_address);
  _wire->write(0x0E);  // Raw angle register
  _wire->endTransmission();
  _wire->requestFrom(_address, (uint8_t)2);

  if (_wire->available() == 2) {
    uint8_t high = _wire->read();
    uint8_t low = _wire->read();
    return (high << 8) | low;
  }
  return 0;
}

float AS5600::readDegrees() {
  int raw = readRaw();
  return raw * 360.0 / 4096.0;
}

uint8_t AS5600::getStatus() {
  _wire->beginTransmission(_address);
  _wire->write(0x0B);  // Status register
  _wire->endTransmission();
  _wire->requestFrom(_address, (uint8_t)1);
  return _wire->read();
}

uint8_t AS5600::getAGC() {
  _wire->beginTransmission(_address);
  _wire->write(0x1A);  // AGC register
  _wire->endTransmission();
  _wire->requestFrom(_address, (uint8_t)1);
  return _wire->read();
}

uint16_t AS5600::getMagnitude() {
  _wire->beginTransmission(_address);
  _wire->write(0x1B);  // Magnitude register
  _wire->endTransmission();
  _wire->requestFrom(_address, (uint8_t)2);

  if (_wire->available() == 2) {
    uint8_t high = _wire->read();
    uint8_t low = _wire->read();
    return (high << 8) | low;
  }
  return 0;
}
