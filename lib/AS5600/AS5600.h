#ifndef AS5600_H
#define AS5600_H

#include <Arduino.h>
#include <Wire.h>

class AS5600 {
  protected:
    uint8_t _address;
    TwoWire* _wire;

  public:
    AS5600(TwoWire* wire, uint8_t address = 0x36);
    AS5600(uint8_t address = 0x36);  // Legacy constructor
    virtual ~AS5600() {}

    virtual void begin();
    virtual int readRaw();
    virtual float readDegrees();
    uint8_t getStatus();
    uint8_t getAGC();
    uint16_t getMagnitude();
};

#endif
