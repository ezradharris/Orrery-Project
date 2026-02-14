#include "DateEncoder.h"

DateEncoder::DateEncoder() {}

// Crank angle → total days from epoch
// 1 full crank rotation (360°) = 45.625 days
long DateEncoder::anglesToDays(long crankAngle) {
    return (long)((crankAngle / 360.0f) * DAYS_PER_CRANK);
}

// Dial angle → day within 20-day month (0-19)
// 1 full dial rotation (360°) = 20 days
int DateEncoder::getDayInMonth(long dialAngle) {
    int raw = (int)((dialAngle % 360) / 360.0f * DAYS_PER_MONTH);
    if (raw < 0) raw += DAYS_PER_MONTH;
    return raw;
}

// Mayan month (0-18) from total days
int DateEncoder::getMayanMonth(long totalDays) {
    long dayInYear = totalDays % DAYS_PER_YEAR;
    if (dayInYear < 0) dayInYear += DAYS_PER_YEAR;
    return dayInYear / DAYS_PER_MONTH;
}

// Mayan year from total days
int DateEncoder::getMayanYear(long totalDays) {
    return (int)(totalDays / DAYS_PER_YEAR);
}

// Convert Gregorian date to days from Jan 1, 2000
long DateEncoder::gregorianToDays(uint8_t month, uint8_t day, uint16_t year) {
    long totalDays = 0;

    // Add full years
    for (uint16_t y = EPOCH_YEAR; y < year; y++) {
        bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
        totalDays += leap ? 366 : 365;
    }

    // Add full months in target year
    const uint8_t daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);

    for (uint8_t m = 1; m < month; m++) {
        totalDays += daysInMonth[m - 1];
        if (m == 2 && leapYear) totalDays++;
    }

    totalDays += day - 1;  // day 1 = 0 offset
    return totalDays;
}

// Legacy wrapper
long DateEncoder::dateToDays(const OrreryDate& date) {
    return gregorianToDays(date.month, date.day, date.year);
}

// Check if crank angle matches a target day count
bool DateEncoder::matchesDays(long crankAngle, long targetDays, long toleranceDays) {
    long currentDays = anglesToDays(crankAngle);
    return abs(currentDays - targetDays) <= toleranceDays;
}

// Debug format: "Day 2000 (M10 D5 Y5)"
String DateEncoder::formatDays(long totalDays) {
    int year = (int)(totalDays / DAYS_PER_YEAR);
    long dayInYear = totalDays % DAYS_PER_YEAR;
    if (dayInYear < 0) dayInYear += DAYS_PER_YEAR;
    int month = dayInYear / DAYS_PER_MONTH;
    int day = dayInYear % DAYS_PER_MONTH;

    char buf[32];
    snprintf(buf, sizeof(buf), "Day %ld (M%d D%d Y%d)", totalDays, month, day, year);
    return String(buf);
}
