#ifndef AS5600_H
#define AS5600_H

#include <Arduino.h>
#include <Wire.h>

class AS5600 {
  private:
    uint8_t _address;
    TwoWire* _wire;

  public:
    AS5600(TwoWire* wire, uint8_t address = 0x36);
    AS5600(uint8_t address = 0x36);  // Legacy constructor

    void begin();
    int readRaw();
    float readDegrees();
    uint8_t getStatus();
    uint8_t getAGC();
    uint16_t getMagnitude();
};

#endif
