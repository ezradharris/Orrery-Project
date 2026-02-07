#ifndef ROTATION_TRACKER_H
#define ROTATION_TRACKER_H

#include <Arduino.h>
#include "AS5600.h"
#include "FRAM.h"

class RotationTracker {
  private:
    AS5600* _encoder;
    FRAM* _memory;
    uint16_t _framAddress;

    int _rotations;
    float _lastAngle;
    unsigned long _lastSave;
    unsigned long _saveInterval;

  public:
    RotationTracker(AS5600* encoder, FRAM* memory, uint16_t framAddress = 0);

    void begin();
    void update();
    long getTotalAngle();
    int getRotations();
    float getCurrentAngle();
    void setRotations(int rotations);
    void save();
};

#endif
