#ifndef FRAM_H
#define FRAM_H

#include <Arduino.h>
#include <Wire.h>

class FRAM {
  private:
    uint8_t _address;
    TwoWire* _wire;

  public:
    FRAM(TwoWire* wire, uint8_t address = 0x50);
    FRAM(uint8_t address = 0x50);  // Legacy constructor

    void begin();
    void write(uint16_t addr, uint8_t data);
    uint8_t read(uint16_t addr);
    void writeInt(uint16_t addr, int16_t data);
    int16_t readInt(uint16_t addr);
    void writeLong(uint16_t addr, int32_t data);
    int32_t readLong(uint16_t addr);
};

#endif
