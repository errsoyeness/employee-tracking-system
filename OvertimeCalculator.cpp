#include "OvertimeCalculator.h"
#include <sstream>
#include <iostream>
#include <iomanip>

int parseHM(const std::string& hm) {
    int h, m;
    char sep;
    std::stringstream ss(hm);
    ss >> h >> sep >> m;
    return h * 60 + m;
}

std::string extractTime(const std::string& dateTime) {
    if (dateTime.length() < 16) return "00:00";
    return dateTime.substr(11, 5);
}

int OvertimeCalculator::parseTime(const std::string& timeStr) {
    return parseHM(extractTime(timeStr));
}

WorkResult OvertimeCalculator::calculateHours(const Log& log, const ShiftInfo& shift) {
    WorkResult result = {0.0, 0.0};
    if (log.exit_time.empty()) return result;

    int entryMin = parseTime(log.entry_time);
    int exitMin = parseTime(log.exit_time);
    
    // 1. Calculate Shift Target Duration
    int shiftStart = (shift.start_hour / 100) * 60 + (shift.start_hour % 100);
    int shiftEnd = (shift.end_hour / 100) * 60 + (shift.end_hour % 100);
    
    int targetDurationMinutes = 0;
    if (shiftEnd >= shiftStart) targetDurationMinutes = shiftEnd - shiftStart;
    else targetDurationMinutes = (1440 - shiftStart) + shiftEnd; // Cross-midnight
    
    double targetHours = targetDurationMinutes / 60.0;

    // 2. Calculate Actual Worked Duration
    int workedDurationMinutes = 0;
    if (exitMin >= entryMin) workedDurationMinutes = exitMin - entryMin;
    else workedDurationMinutes = (1440 - entryMin) + exitMin; // Cross-midnight work
    
    result.totalWorkedHours = workedDurationMinutes / 60.0;
    
    // 3. Calculate Overtime
    if (result.totalWorkedHours > targetHours) {
        result.overtimeHours = result.totalWorkedHours - targetHours;
    } else {
        result.overtimeHours = 0.0;
    }
    
    return result;
}
