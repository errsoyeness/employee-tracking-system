#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <cstdlib>
#include <limits>
#include <regex>
#include "DatabaseManager.h"
#include "OvertimeCalculator.h"

void printMenu() {
    std::cout << "\n=== PERSONEL TAKIP SISTEMI (SAAT ODAKLI) ===\n";
    std::cout << "1. Personel Ekle\n";
    std::cout << "2. Personel Listele\n";
    std::cout << "3. Giris Yap\n";
    std::cout << "4. Cikis Yap\n";
    std::cout << "5. Calisma Raporu Al (Saat ve Mesai)\n";
    std::cout << "6. Personele Vardiya Ata\n";
    std::cout << "0. Cikis\n";
    std::cout << "Seciminiz: ";
}

std::string getCurrentDate() {
    auto now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d");
    return oss.str();
}

// Reads an integer from stdin; on invalid input clears the stream and returns false.
bool readInt(int& out) {
    if (std::cin >> out) return true;
    if (std::cin.eof()) std::exit(0);
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return false;
}

bool isValidDate(const std::string& date) {
    static const std::regex pattern(R"(^\d{4}-(0[1-9]|1[0-2])-(0[1-9]|[12]\d|3[01])$)");
    return std::regex_match(date, pattern);
}

int main() {
    DatabaseManager db("pdks.db");
    
    if (!db.initDatabase()) {
        std::cerr << "Veritabani baslatilamadi!" << std::endl;
        return 1;
    }

    int choice;
    while (true) {
        printMenu();
        if (!readInt(choice)) {
            std::cout << "Gecersiz secim.\n";
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
            case 1: {
                std::string name;
                std::cout << "Ad Soyad: ";
                std::cin.ignore();
                std::getline(std::cin, name);
                if (db.addEmployee(name)) std::cout << "Personel eklendi.\n";
                else std::cout << "Hata: isim bos olamaz.\n";
                break;
            }
            case 2: {
                auto employees = db.getAllEmployees();
                std::cout << "\n--- Personel Listesi ---\n";
                for (const auto& emp : employees) {
                    std::cout << "ID: " << emp.id << " | Isim: " << emp.name << "\n";
                }
                break;
            }
            case 3: {
                int id;
                std::cout << "Personel ID: ";
                if (!readInt(id) || !db.logEntry(id)) {
                    std::cout << "Hata: gecersiz personel ID.\n";
                    break;
                }
                std::cout << "Giris kayit edildi.\n";
                break;
            }
            case 4: {
                int id;
                std::cout << "Personel ID: ";
                if (!readInt(id) || !db.logExit(id)) {
                    std::cout << "Hata: gecersiz ID veya acik giris kaydi yok.\n";
                    break;
                }
                std::cout << "Cikis kayit edildi.\n";
                break;
            }
            case 5: {
                int id;
                std::cout << "Hangi Personel ID icin Rapor? ";
                if (!readInt(id)) {
                    std::cout << "Gecersiz ID.\n";
                    break;
                }
                auto logs = db.getLogsByEmployee(id);
                
                double cumTotal = 0;
                double cumOvertime = 0;

                std::cout << "\n--- Calisma Sureleri Raporu ---\n";
                std::cout << std::left << std::setw(12) << "Tarih" 
                          << std::setw(20) << "Vardiya" 
                          << std::setw(15) << "Calisma (Sat)" 
                          << std::setw(15) << "Mesai (Sat)" << "\n";
                std::cout << "------------------------------------------------------------\n";

                for (const auto& log : logs) {
                    if (log.entry_time.length() < 10) continue;
                    
                    std::string date = log.entry_time.substr(0, 10);
                    ShiftInfo shift = db.getShiftForUser(id, date);
                    
                    WorkResult res = OvertimeCalculator::calculateHours(log, shift);
                    
                    std::string shiftName = (shift.type == 1) ? "Gunduz (08-16)" : "Gece (22-04)";
                    if (shift.type != 1 && shift.type != 2) shiftName = "Belirsiz";

                    std::cout << std::left << std::setw(12) << date 
                              << std::setw(20) << shiftName 
                              << std::setw(15) << std::fixed << std::setprecision(2) << res.totalWorkedHours 
                              << std::setw(15) << res.overtimeHours << "\n";
                    
                    cumTotal += res.totalWorkedHours;
                    cumOvertime += res.overtimeHours;
                }
                std::cout << "------------------------------------------------------------\n";
                std::cout << "TOPLAM CALISMA: " << cumTotal << " saat\n";
                std::cout << "TOPLAM MESAI:   " << cumOvertime << " saat\n";
                break;
            }
            case 6: {
                int empId, shiftType;
                std::string date;
                std::cout << "Personel ID: ";
                if (!readInt(empId)) {
                    std::cout << "Gecersiz ID.\n";
                    break;
                }
                std::cout << "Vardiya Tipi:\n1: Gunduz (08-16)\n2: Gece (22-04)\nSecim (1/2): ";
                if (!readInt(shiftType) || (shiftType != 1 && shiftType != 2)) {
                    std::cout << "Gecersiz vardiya tipi.\n";
                    break;
                }
                std::cout << "Tarih (YYYY-AA-GG) [Bos birakirsan bugun]: ";
                std::cin.ignore();
                std::getline(std::cin, date);
                
                if (date.empty()) date = getCurrentDate();
                if (!isValidDate(date)) {
                    std::cout << "Gecersiz tarih formati.\n";
                    break;
                }
                
                if (db.assignShift(empId, shiftType, date)) {
                    std::cout << "Vardiya atandi.\n";
                } else {
                    std::cout << "Hata: personel bulunamadi.\n";
                }
                break;
            }
            default:
                std::cout << "Gecersiz secim.\n";
        }
    }

    return 0;
}
