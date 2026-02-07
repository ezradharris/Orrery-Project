#ifndef HIGHPOWERDRIVER_H
#define HIGHPOWERDRIVER_H

#include <Arduino.h>

class HighPowerDriver {
  private:
    uint8_t _pin;
    bool _inverted;

  public:
    HighPowerDriver(uint8_t pin, bool inverted = false);

    void begin();
    void on();
    void off();
    void toggle();
    void set(bool state);
    void pulse(unsigned long duration);
    void pwm(uint8_t dutyCycle);  // 0-255

    bool getState();
};

#endif