#ifndef OVERTIME_CALCULATOR_H
#define OVERTIME_CALCULATOR_H

#include <string>
#include "DatabaseManager.h"

struct WorkResult {
    double totalWorkedHours;
    double overtimeHours;
};

class OvertimeCalculator {
public:
    // Calculates worked hours and overtime hours based on shift Duration
    static WorkResult calculateHours(const Log& log, const ShiftInfo& shift);
    static int parseTime(const std::string& timeStr); 
};

#endif // OVERTIME_CALCULATOR_H
