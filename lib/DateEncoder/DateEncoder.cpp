#include "DateEncoder.h"

DateEncoder::DateEncoder() {
    // PLACEHOLDER VALUES - adjust based on physical orrery mechanics
    _degreesPerYear = 360.0;  // One full rotation per year
    _yearOffset = 2000;        // Year at angle 0
}

OrreryDate DateEncoder::angleToDate(long dialAngle, long crankAngle) {
    OrreryDate date;

    // PLACEHOLDER IMPLEMENTATION
    // This needs to be calibrated to actual orrery mechanics
    // For now: dialAngle encodes year, crankAngle encodes month/day

    // Year from dial (placeholder: 1 degree = 0.1 year)
    float years = _yearOffset + (dialAngle / 10.0);
    date.year = (uint16_t)years;

    // Month/day from crank (placeholder: divide 360 degrees into 12 months)
    float monthFraction = (crankAngle % 360) / 360.0 * 12.0;
    date.month = ((uint8_t)monthFraction % 12) + 1;

    // Day within month (placeholder)
    float dayFraction = (monthFraction - (int)monthFraction) * 30.0;
    date.day = (uint8_t)dayFraction + 1;

    return date;
}

void DateEncoder::dateToAngle(const OrreryDate& date, long& dialAngle, long& crankAngle) {
    // PLACEHOLDER - reverse of angleToDate

    // Dial angle from year
    dialAngle = (long)((date.year - _yearOffset) * 10.0);

    // Crank angle from month/day
    float monthFraction = (date.month - 1) + (date.day - 1) / 30.0;
    crankAngle = (long)(monthFraction / 12.0 * 360.0);
}

bool DateEncoder::matchesDate(long dialAngle, long crankAngle, const OrreryDate& target, float tolerance) {
    long targetDial, targetCrank;
    dateToAngle(target, targetDial, targetCrank);

    bool dialMatch = abs(dialAngle - targetDial) <= tolerance;
    bool crankMatch = abs(crankAngle - targetCrank) <= tolerance;

    return dialMatch && crankMatch;
}

String DateEncoder::formatDate(const OrreryDate& date) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", date.month, date.day, date.year);
    return String(buf);
}
