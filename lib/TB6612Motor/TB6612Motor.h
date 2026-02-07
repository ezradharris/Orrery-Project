#ifndef TB6612MOTOR_H
#define TB6612MOTOR_H

#include <Arduino.h>

class TB6612Motor {
  public:
    TB6612Motor(uint8_t pwmPin, uint8_t in1Pin, uint8_t in2Pin, uint8_t encoderPin = 255);

    void begin();
    void update();  // Call in loop for encoder tracking

    // Basic control
    void forward(uint8_t speed = 255);
    void reverse(uint8_t speed = 255);
    void brake();
    void coast();
    void setSpeed(int16_t speed);  // -255 to 255 (negative = reverse)

    // Convenience methods (compatible with HighPowerDriver interface)
    void on();
    void off();
    void pwm(uint8_t dutyCycle);

    // Encoder feedback
    long getEncoderCount();
    void resetEncoder();
    float getRPM();

    // State
    bool isRunning();
    int16_t getCurrentSpeed();

  private:
    uint8_t _pwmPin;
    uint8_t _in1Pin;
    uint8_t _in2Pin;
    uint8_t _encoderPin;
    int16_t _currentSpeed;
    bool _hasEncoder;

    // Encoder tracking
    volatile long _encoderCount;
    long _lastEncoderCount;
    unsigned long _lastRpmTime;
    float _rpm;

    // PPR for GA12-N20 encoder (typically 7 PPR motor side * gear ratio)
    // Common gear ratios: 10:1, 30:1, 50:1, 100:1, 150:1, 200:1, 298:1
    // 1000 RPM at 6V with encoder suggests ~30:1 ratio
    // PPR = 7 * 30 = 210 pulses per output shaft revolution (single channel)
    static const uint16_t PULSES_PER_REV = 210;

    static void encoderISR();
    static TB6612Motor* _instance;  // For ISR callback
};

#endif
