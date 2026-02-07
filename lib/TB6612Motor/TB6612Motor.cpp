#include "TB6612Motor.h"

// Static instance pointer for ISR
TB6612Motor* TB6612Motor::_instance = nullptr;

TB6612Motor::TB6612Motor(uint8_t pwmPin, uint8_t in1Pin, uint8_t in2Pin, uint8_t encoderPin) {
    _pwmPin = pwmPin;
    _in1Pin = in1Pin;
    _in2Pin = in2Pin;
    _encoderPin = encoderPin;
    _hasEncoder = (encoderPin != 255);
    _currentSpeed = 0;
    _encoderCount = 0;
    _lastEncoderCount = 0;
    _lastRpmTime = 0;
    _rpm = 0;
}

void TB6612Motor::begin() {
    pinMode(_pwmPin, OUTPUT);
    pinMode(_in1Pin, OUTPUT);
    pinMode(_in2Pin, OUTPUT);

    // Start in coast/stopped state
    coast();

    // Set up encoder interrupt if pin specified
    if (_hasEncoder) {
        _instance = this;
        pinMode(_encoderPin, INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(_encoderPin), encoderISR, RISING);
        _lastRpmTime = millis();
    }
}

void TB6612Motor::update() {
    if (!_hasEncoder) return;

    unsigned long now = millis();
    unsigned long elapsed = now - _lastRpmTime;

    // Calculate RPM every 100ms
    if (elapsed >= 100) {
        long count = _encoderCount;
        long delta = count - _lastEncoderCount;

        // RPM = (pulses / PPR) * (60000ms / elapsed_ms)
        _rpm = (float)delta / PULSES_PER_REV * 60000.0f / elapsed;

        // Direction based on motor command
        if (_currentSpeed < 0) {
            _rpm = -_rpm;
        }

        _lastEncoderCount = count;
        _lastRpmTime = now;
    }
}

void TB6612Motor::forward(uint8_t speed) {
    _currentSpeed = speed;
    digitalWrite(_in1Pin, HIGH);
    digitalWrite(_in2Pin, LOW);
    analogWrite(_pwmPin, speed);
}

void TB6612Motor::reverse(uint8_t speed) {
    _currentSpeed = -speed;
    digitalWrite(_in1Pin, LOW);
    digitalWrite(_in2Pin, HIGH);
    analogWrite(_pwmPin, speed);
}

void TB6612Motor::brake() {
    _currentSpeed = 0;
    digitalWrite(_in1Pin, HIGH);
    digitalWrite(_in2Pin, HIGH);
    analogWrite(_pwmPin, 0);
}

void TB6612Motor::coast() {
    _currentSpeed = 0;
    digitalWrite(_in1Pin, LOW);
    digitalWrite(_in2Pin, LOW);
    analogWrite(_pwmPin, 0);
}

void TB6612Motor::setSpeed(int16_t speed) {
    speed = constrain(speed, -255, 255);

    if (speed > 0) {
        forward(speed);
    } else if (speed < 0) {
        reverse(-speed);
    } else {
        coast();
    }
}

// HighPowerDriver-compatible interface
void TB6612Motor::on() {
    forward(255);
}

void TB6612Motor::off() {
    coast();
}

void TB6612Motor::pwm(uint8_t dutyCycle) {
    forward(dutyCycle);
}

// Encoder methods
long TB6612Motor::getEncoderCount() {
    return _encoderCount;
}

void TB6612Motor::resetEncoder() {
    noInterrupts();
    _encoderCount = 0;
    interrupts();
    _lastEncoderCount = 0;
}

float TB6612Motor::getRPM() {
    return _rpm;
}

bool TB6612Motor::isRunning() {
    return _currentSpeed != 0;
}

int16_t TB6612Motor::getCurrentSpeed() {
    return _currentSpeed;
}

// Static ISR
void TB6612Motor::encoderISR() {
    if (_instance) {
        if (_instance->_currentSpeed >= 0) {
            _instance->_encoderCount++;
        } else {
            _instance->_encoderCount--;
        }
    }
}
