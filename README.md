# Employee Tracking System

> **Work in progress.** This project was started during an internship and is not finished yet. It is a console prototype of the core logic; features such as a GUI, authentication and card-reader integration were planned but not implemented.

A small C++ console application for tracking employee attendance (check-in / check-out), assigning shifts and calculating worked hours and overtime. Data is stored in a local SQLite database.

## Features

- Add and list employees
- Record check-in and check-out times (timestamped automatically)
- Assign a shift to an employee for a given date
  - Day shift: 08:00 – 16:00
  - Night shift: 22:00 – 04:00 (crosses midnight)
- Work report per employee: worked hours and overtime per day, plus totals
- Overtime is calculated against the assigned shift's duration and handles shifts that cross midnight

## Tech Stack

- C++17
- SQLite 3 (amalgamation bundled in `libs/`, no system install required)
- CMake

## Project Structure

```
├── main.cpp                 # Console menu and user interaction
├── DatabaseManager.h/.cpp   # SQLite access (prepared statements)
├── OvertimeCalculator.h/.cpp# Worked-hours / overtime calculation
├── libs/sqlite3.c/.h        # Bundled SQLite amalgamation
├── CMakeLists.txt
└── build.bat                # Windows build helper
```

## Database Schema

| Table               | Columns                                                   |
|---------------------|-----------------------------------------------------------|
| `employees`         | `id`, `name`                                              |
| `shift_assignments` | `id`, `employee_id`, `shift_type` (1/2), `date` (unique per employee/day) |
| `attendance`        | `id`, `employee_id`, `entry_time`, `exit_time`            |

The database file (`pdks.db`) is created automatically in the working directory on first run.

## Building

**Linux / macOS**

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/pdks
```

**Windows** (Visual Studio + CMake)

```bat
build.bat
build\Release\pdks.exe
```

## Usage

The menu is in Turkish:

| Option | Meaning                    |
|--------|----------------------------|
| 1      | Add employee               |
| 2      | List employees             |
| 3      | Check in                   |
| 4      | Check out                  |
| 5      | Work report (hours & overtime) |
| 6      | Assign shift               |
| 0      | Exit                       |

## Security Notes

- All queries that use user input are executed with **prepared statements and bound parameters**, preventing SQL injection.
- User input (IDs, shift type, dates) is validated before it reaches the database.
- No credentials or real personal data are included in this repository.

## Roadmap

- [ ] GUI or web interface
- [ ] User authentication / roles
- [ ] Card reader / badge integration
- [ ] Monthly and exportable reports (CSV / Excel)
- [ ] Configurable shift definitions instead of hard-coded hours
- [ ] Unit tests for the overtime calculator
