#include "DatabaseManager.h"
#include <iostream>
#include <ctime>
#include <iomanip>
#include <sstream>

// All queries that take user-supplied values use prepared statements with
// bound parameters, so input such as names or dates can never be interpreted
// as SQL.

namespace {

// RAII wrapper so statements are always finalized.
class Statement {
public:
    Statement(sqlite3* db, const char* sql) {
        if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK) {
            std::cerr << "SQL prepare error: " << sqlite3_errmsg(db) << std::endl;
            stmt_ = nullptr;
        }
    }
    ~Statement() { sqlite3_finalize(stmt_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    bool ok() const { return stmt_ != nullptr; }
    sqlite3_stmt* get() const { return stmt_; }

    void bind(int idx, int value) { sqlite3_bind_int(stmt_, idx, value); }
    void bind(int idx, const std::string& value) {
        sqlite3_bind_text(stmt_, idx, value.c_str(), -1, SQLITE_TRANSIENT);
    }

private:
    sqlite3_stmt* stmt_ = nullptr;
};

std::string columnText(sqlite3_stmt* stmt, int col) {
    const unsigned char* text = sqlite3_column_text(stmt, col);
    return text ? reinterpret_cast<const char*>(text) : "";
}

std::string getCurrentTimeISO() {
    std::time_t now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

} // namespace

DatabaseManager::DatabaseManager(const std::string& dbPath) : db(nullptr), dbPath(dbPath) {
    if (sqlite3_open(dbPath.c_str(), &db) != SQLITE_OK) {
        std::cerr << "Can't open database: " << sqlite3_errmsg(db) << std::endl;
        sqlite3_close(db);
        db = nullptr;
    }
}

DatabaseManager::~DatabaseManager() {
    if (db) {
        sqlite3_close(db);
    }
}

bool DatabaseManager::executeQuery(const std::string& query) {
    // Only used for fixed, internal SQL (schema creation). Never pass user input here.
    if (!db) return false;
    char* zErrMsg = nullptr;
    int rc = sqlite3_exec(db, query.c_str(), nullptr, nullptr, &zErrMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQL error: " << (zErrMsg ? zErrMsg : "unknown") << std::endl;
        sqlite3_free(zErrMsg);
        return false;
    }
    return true;
}

bool DatabaseManager::initDatabase() {
    if (!db) return false;

    const std::string pragmas = "PRAGMA foreign_keys = ON;";

    const std::string createEmployees =
        "CREATE TABLE IF NOT EXISTS employees ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL);";

    // Stores which shift an employee is assigned to on a specific date
    const std::string createAssignments =
        "CREATE TABLE IF NOT EXISTS shift_assignments ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "employee_id INTEGER NOT NULL,"
        "shift_type INTEGER NOT NULL CHECK (shift_type IN (1, 2)),"  // 1: 08-16, 2: 22-04
        "date TEXT NOT NULL,"                                        // YYYY-MM-DD
        "UNIQUE(employee_id, date),"                                 // One shift per day per user
        "FOREIGN KEY(employee_id) REFERENCES employees(id));";

    const std::string createLogs =
        "CREATE TABLE IF NOT EXISTS attendance ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "employee_id INTEGER NOT NULL,"
        "entry_time TEXT NOT NULL,"
        "exit_time TEXT,"
        "FOREIGN KEY(employee_id) REFERENCES employees(id));";

    return executeQuery(pragmas) && executeQuery(createEmployees) &&
           executeQuery(createAssignments) && executeQuery(createLogs);
}

bool DatabaseManager::employeeExists(int employee_id) {
    if (!db) return false;
    Statement st(db, "SELECT 1 FROM employees WHERE id = ?1 LIMIT 1;");
    if (!st.ok()) return false;
    st.bind(1, employee_id);
    return sqlite3_step(st.get()) == SQLITE_ROW;
}

bool DatabaseManager::addEmployee(const std::string& name) {
    if (!db || name.empty()) return false;
    Statement st(db, "INSERT INTO employees (name) VALUES (?1);");
    if (!st.ok()) return false;
    st.bind(1, name);
    return sqlite3_step(st.get()) == SQLITE_DONE;
}

bool DatabaseManager::logEntry(int employee_id) {
    if (!employeeExists(employee_id)) return false;
    Statement st(db, "INSERT INTO attendance (employee_id, entry_time) VALUES (?1, ?2);");
    if (!st.ok()) return false;
    st.bind(1, employee_id);
    st.bind(2, getCurrentTimeISO());
    return sqlite3_step(st.get()) == SQLITE_DONE;
}

bool DatabaseManager::logExit(int employee_id) {
    if (!employeeExists(employee_id)) return false;
    Statement st(db,
        "UPDATE attendance SET exit_time = ?1 "
        "WHERE id = (SELECT id FROM attendance WHERE employee_id = ?2 "
        "AND exit_time IS NULL ORDER BY id DESC LIMIT 1);");
    if (!st.ok()) return false;
    st.bind(1, getCurrentTimeISO());
    st.bind(2, employee_id);
    if (sqlite3_step(st.get()) != SQLITE_DONE) return false;
    return sqlite3_changes(db) > 0;  // false if there was no open entry
}

bool DatabaseManager::assignShift(int employee_id, int shift_type, const std::string& date) {
    if (!employeeExists(employee_id)) return false;
    if (shift_type != 1 && shift_type != 2) return false;

    // Upsert: replaces any existing assignment for that employee and date
    Statement st(db,
        "INSERT INTO shift_assignments (employee_id, shift_type, date) VALUES (?1, ?2, ?3) "
        "ON CONFLICT(employee_id, date) DO UPDATE SET shift_type = excluded.shift_type;");
    if (!st.ok()) return false;
    st.bind(1, employee_id);
    st.bind(2, shift_type);
    st.bind(3, date);
    return sqlite3_step(st.get()) == SQLITE_DONE;
}

ShiftInfo DatabaseManager::getShiftForUser(int employee_id, const std::string& date) {
    ShiftInfo info;
    info.type = 1;  // Default to Day Shift if no assignment found

    if (db) {
        Statement st(db,
            "SELECT shift_type FROM shift_assignments WHERE employee_id = ?1 AND date = ?2 LIMIT 1;");
        if (st.ok()) {
            st.bind(1, employee_id);
            st.bind(2, date);
            if (sqlite3_step(st.get()) == SQLITE_ROW) {
                info.type = sqlite3_column_int(st.get(), 0);
            }
        }
    }

    if (info.type == 1) {
        // 08:00 - 16:00
        info.start_hour = 800;
        info.end_hour = 1600;
    } else if (info.type == 2) {
        // 22:00 - 04:00 (next day)
        info.start_hour = 2200;
        info.end_hour = 400;
    } else {
        // Fallback
        info.start_hour = 800;
        info.end_hour = 1700;
    }
    return info;
}

// --- Employee & Logs Listing ---

std::vector<Employee> DatabaseManager::getAllEmployees() {
    std::vector<Employee> employees;
    if (!db) return employees;
    Statement st(db, "SELECT id, name FROM employees ORDER BY id;");
    if (!st.ok()) return employees;
    while (sqlite3_step(st.get()) == SQLITE_ROW) {
        Employee emp;
        emp.id = sqlite3_column_int(st.get(), 0);
        emp.name = columnText(st.get(), 1);
        employees.push_back(emp);
    }
    return employees;
}

std::vector<Log> DatabaseManager::getLogsByEmployee(int employee_id) {
    std::vector<Log> logs;
    if (!db) return logs;
    Statement st(db,
        "SELECT id, employee_id, entry_time, exit_time FROM attendance "
        "WHERE employee_id = ?1 ORDER BY id;");
    if (!st.ok()) return logs;
    st.bind(1, employee_id);
    while (sqlite3_step(st.get()) == SQLITE_ROW) {
        Log log;
        log.id = sqlite3_column_int(st.get(), 0);
        log.employee_id = sqlite3_column_int(st.get(), 1);
        log.entry_time = columnText(st.get(), 2);
        log.exit_time = columnText(st.get(), 3);
        logs.push_back(log);
    }
    return logs;
}
