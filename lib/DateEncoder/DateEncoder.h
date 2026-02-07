#ifndef DATE_ENCODER_H
#define DATE_ENCODER_H

#include <Arduino.h>

struct OrreryDate {
    uint8_t month;   // 1-12
    uint8_t day;     // 1-31
    uint16_t year;   // e.g., 2005

    bool operator==(const OrreryDate& other) const {
        return month == other.month &&
               day == other.day &&
               year == other.year;
    }
};

class DateEncoder {
  private:
    // Placeholder conversion factors - TBD based on physical orrery
    float _degreesPerYear;
    float _yearOffset;

  public:
    DateEncoder();

    // Convert dial angles to date (placeholder implementation)
    OrreryDate angleToDate(long dialAngle, long crankAngle);

    // Convert date to expected angles
    void dateToAngle(const OrreryDate& date, long& dialAngle, long& crankAngle);

    // Check if current angles match a target date (with tolerance)
    bool matchesDate(long dialAngle, long crankAngle, const OrreryDate& target, float tolerance = 10.0);

    // Format date as string for debug
    static String formatDate(const OrreryDate& date);
};

#endif
