#include "HighPowerDriver.h"

HighPowerDriver::HighPowerDriver(uint8_t pin, bool inverted) {
  _pin = pin;
  _inverted = inverted;
}

void HighPowerDriver::begin() {
  pinMode(_pin, OUTPUT);
  off();  // Start in safe state
}

void HighPowerDriver::on() {
  digitalWrite(_pin, _inverted ? LOW : HIGH);
}

void HighPowerDriver::off() {
  digitalWrite(_pin, _inverted ? HIGH : LOW);
}

void HighPowerDriver::toggle() {
  digitalWrite(_pin, !digitalRead(_pin));
}

void HighPowerDriver::set(bool state) {
  if (state) {
    on();
  } else {
    off();
  }
}

void HighPowerDriver::pulse(unsigned long duration) {
  on();
  delay(duration);
  off();
}

void HighPowerDriver::pwm(uint8_t dutyCycle) {
  analogWrite(_pin, _inverted ? 255 - dutyCycle : dutyCycle);
}

bool HighPowerDriver::getState() {
  bool pinState = digitalRead(_pin);
  return _inverted ? !pinState : pinState;
}