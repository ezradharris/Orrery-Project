#include "FRAM.h"

FRAM::FRAM(TwoWire* wire, uint8_t address) {
  _wire = wire;
  _address = address;
}

FRAM::FRAM(uint8_t address) {
  _wire = &Wire;
  _address = address;
}

void FRAM::begin() {
  // FRAM doesn't need initialization
}

void FRAM::write(uint16_t addr, uint8_t data) {
  _wire->beginTransmission(_address);
  _wire->write(addr >> 8);
  _wire->write(addr & 0xFF);
  _wire->write(data);
  _wire->endTransmission();
}

uint8_t FRAM::read(uint16_t addr) {
  _wire->beginTransmission(_address);
  _wire->write(addr >> 8);
  _wire->write(addr & 0xFF);
  _wire->endTransmission();
  _wire->requestFrom(_address, (uint8_t)1);
  return _wire->read();
}

void FRAM::writeInt(uint16_t addr, int16_t data) {
  write(addr, (data >> 8) & 0xFF);
  write(addr + 1, data & 0xFF);
}

int16_t FRAM::readInt(uint16_t addr) {
  int16_t high = read(addr);
  int16_t low = read(addr + 1);
  return (high << 8) | low;
}

void FRAM::writeLong(uint16_t addr, int32_t data) {
  write(addr, (data >> 24) & 0xFF);
  write(addr + 1, (data >> 16) & 0xFF);
  write(addr + 2, (data >> 8) & 0xFF);
  write(addr + 3, data & 0xFF);
}

int32_t FRAM::readLong(uint16_t addr) {
  int32_t b0 = read(addr);
  int32_t b1 = read(addr + 1);
  int32_t b2 = read(addr + 2);
  int32_t b3 = read(addr + 3);
  return (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
}
