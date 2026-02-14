#ifndef DATE_ENCODER_H
#define DATE_ENCODER_H

#include <Arduino.h>

// Mayan-style calendar constants
#define DAYS_PER_CRANK    45.625f  // 1 crank rotation = 45.625 days
#define DAYS_PER_MONTH    20       // 20 days per month (uinal)
#define MONTHS_PER_YEAR   19       // 19 months per year
#define DAYS_PER_YEAR     380      // 19 * 20
#define EPOCH_YEAR        2000     // Day 0 = Jan 1, 2000

struct OrreryDate {
    uint8_t month;   // 1-12 (Gregorian, for target dates)
    uint8_t day;     // 1-31
    uint16_t year;   // e.g., 2005

    bool operator==(const OrreryDate& other) const {
        return month == other.month &&
               day == other.day &&
               year == other.year;
    }
};

class DateEncoder {
  public:
    DateEncoder();

    // Convert encoder angles to total days from epoch
    long anglesToDays(long crankAngle);

    // Get the day within current 20-day month from dial angle (0-19)
    int getDayInMonth(long dialAngle);

    // Get Mayan month (0-18) from total days
    int getMayanMonth(long totalDays);

    // Get Mayan year from total days
    int getMayanYear(long totalDays);

    // Convert Gregorian date to total days from Jan 1, 2000
    static long gregorianToDays(uint8_t month, uint8_t day, uint16_t year);

    // Check if current angles match a target day count (within tolerance)
    bool matchesDays(long crankAngle, long targetDays, long toleranceDays = 2);

    // Legacy: convert OrreryDate to days
    static long dateToDays(const OrreryDate& date);

    // Format for debug
    static String formatDays(long totalDays);
};

#endif
