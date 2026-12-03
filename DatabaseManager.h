#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <iostream>
#include <vector>
#include <string>
#include <sqlite3.h>

struct Employee {
    int id;
    std::string name;
};

struct Log {
    int id;
    int employee_id;
    std::string entry_time;
    std::string exit_time;
};

struct ShiftInfo {
    int type; // 1: Day (08-16), 2: Night (22-04)
    int start_hour; // HHMM
    int end_hour;   // HHMM
};

class DatabaseManager {
public:
    DatabaseManager(const std::string& dbPath);
    ~DatabaseManager();

    bool initDatabase();
    bool addEmployee(const std::string& name);
    bool employeeExists(int employee_id);
    bool logEntry(int employee_id);
    bool logExit(int employee_id);
    
    // Explicit Assignment
    bool assignShift(int employee_id, int shift_type, const std::string& date);
    ShiftInfo getShiftForUser(int employee_id, const std::string& date);
    
    std::vector<Employee> getAllEmployees();
    std::vector<Log> getLogsByEmployee(int employee_id);

private:
    sqlite3* db;
    std::string dbPath;

    bool executeQuery(const std::string& query);
};

#endif // DATABASE_MANAGER_H
