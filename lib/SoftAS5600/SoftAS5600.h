#ifndef SOFT_AS5600_H
#define SOFT_AS5600_H

#include "AS5600.h"

class SoftAS5600 : public AS5600 {
  private:
    uint8_t _sdaPin;
    uint8_t _sclPin;
    uint8_t _delayUs;

    void i2cDelay();
    void sdaHigh();
    void sdaLow();
    void sclHigh();
    void sclLow();
    bool sdaRead();
    void i2cStart();
    void i2cStop();
    bool i2cWriteByte(uint8_t data);
    uint8_t i2cReadByte(bool ack);

  public:
    SoftAS5600(uint8_t sdaPin, uint8_t sclPin, uint8_t address = 0x36);

    void begin() override;
    int readRaw() override;
    float readDegrees() override;
};

#endif
