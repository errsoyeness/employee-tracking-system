cmake_minimum_required(VERSION 3.10)
project(PDKS)

set(CMAKE_CXX_STANDARD 17)

# Include local SQLite3
include_directories(libs)

add_executable(pdks 
    main.cpp 
    DatabaseManager.cpp 
    OvertimeCalculator.cpp
    libs/sqlite3.c
)

# No need to link against system sqlite3 since we compile it directly
# target_link_libraries(pdks PRIVATE SQLite3::SQLite3)
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_link_libraries(pdks PRIVATE ws2_32) # SQLite sometimes needs this on Windows
endif()

