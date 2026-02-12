#include "SoftAS5600.h"

SoftAS5600::SoftAS5600(uint8_t sdaPin, uint8_t sclPin, uint8_t address)
    : AS5600(address) {
    _sdaPin = sdaPin;
    _sclPin = sclPin;
    _delayUs = 5;  // ~100kHz
}

void SoftAS5600::begin() {
    pinMode(_sdaPin, INPUT_PULLUP);
    pinMode(_sclPin, INPUT_PULLUP);
}

// Bit-bang I2C primitives
void SoftAS5600::i2cDelay() { delayMicroseconds(_delayUs); }
void SoftAS5600::sdaHigh() { pinMode(_sdaPin, INPUT_PULLUP); }
void SoftAS5600::sdaLow()  { pinMode(_sdaPin, OUTPUT); digitalWrite(_sdaPin, LOW); }
void SoftAS5600::sclHigh() { pinMode(_sclPin, INPUT_PULLUP); i2cDelay(); }
void SoftAS5600::sclLow()  { pinMode(_sclPin, OUTPUT); digitalWrite(_sclPin, LOW); i2cDelay(); }
bool SoftAS5600::sdaRead() { return digitalRead(_sdaPin); }

void SoftAS5600::i2cStart() {
    sdaHigh(); sclHigh();
    sdaLow();  i2cDelay();
    sclLow();
}

void SoftAS5600::i2cStop() {
    sdaLow();  sclHigh();
    sdaHigh(); i2cDelay();
}

bool SoftAS5600::i2cWriteByte(uint8_t data) {
    for (int i = 7; i >= 0; i--) {
        if (data & (1 << i)) sdaHigh(); else sdaLow();
        sclHigh();
        sclLow();
    }
    // Read ACK
    sdaHigh();
    sclHigh();
    bool ack = !sdaRead();
    sclLow();
    return ack;
}

uint8_t SoftAS5600::i2cReadByte(bool ack) {
    uint8_t data = 0;
    sdaHigh();
    for (int i = 7; i >= 0; i--) {
        sclHigh();
        if (sdaRead()) data |= (1 << i);
        sclLow();
    }
    // Send ACK/NACK
    if (ack) sdaLow(); else sdaHigh();
    sclHigh();
    sclLow();
    sdaHigh();
    return data;
}

int SoftAS5600::readRaw() {
    i2cStart();
    if (!i2cWriteByte((_address << 1) | 0)) { i2cStop(); return 0; }  // Write addr
    if (!i2cWriteByte(0x0E)) { i2cStop(); return 0; }                  // Raw angle reg

    i2cStart();  // Repeated start
    if (!i2cWriteByte((_address << 1) | 1)) { i2cStop(); return 0; }  // Read addr

    uint8_t high = i2cReadByte(true);   // ACK
    uint8_t low  = i2cReadByte(false);  // NACK
    i2cStop();

    return ((high << 8) | low) & 0x0FFF;
}

float SoftAS5600::readDegrees() {
    int raw = readRaw();
    return raw * 360.0 / 4096.0;
}
