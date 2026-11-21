#define _CRT_SECURE_NO_WARNINGS
#include "Common.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

namespace ZenMoneyApp {

    // ========================================================================
    // 1. СОБСТВЕННЫЕ КЛАССЫ ИСКЛЮЧЕНИЙ
    // ========================================================================

    FinanceException::FinanceException(const std::string& msg)
        : message(msg) {}

    const char* FinanceException::what() const noexcept {
        return message.c_str();
    }

    InsufficientFundsException::InsufficientFundsException(double currentBalance, double requiredAmount)
        : FinanceException("") {
        std::ostringstream oss;
        oss << "Ошибка: Недостаточно средств на счете! Текущий баланс: "
            << std::fixed << std::setprecision(2) << currentBalance
            << ", требуется для списания: " << requiredAmount
            << " (дефицит: " << (requiredAmount - currentBalance) << ")";
        message = oss.str();
    }

    ValidationException::ValidationException(const std::string& msg)
        : FinanceException("Ошибка валидации данных: " + msg) {}

    NotFoundException::NotFoundException(const std::string& entityName, int id)
        : FinanceException("") {
        std::ostringstream oss;
        oss << "Ошибка: Запись типа \"" << entityName << "\" с идентификатором ID=" << id << " не найдена!";
        message = oss.str();
    }

    NotFoundException::NotFoundException(const std::string& msg)
        : FinanceException("Ошибка: " + msg) {}

    FileException::FileException(const std::string& fileName, const std::string& details)
        : FinanceException("Ошибка файловой подсистемы [" + fileName + "]: " + details) {}

    LimitExceededException::LimitExceededException(const std::string& categoryName, double currentSpent, double limitAmount, double attemptAmount)
        : FinanceException("") {
        std::ostringstream oss;
        oss << "Внимание: Превышение бюджетного лимита по категории \"" << categoryName << "\"!"
            << " Лимит: " << std::fixed << std::setprecision(2) << limitAmount
            << ", уже израсходовано: " << currentSpent
            << ", попытка списания: " << attemptAmount
            << " (итоговая сумма " << (currentSpent + attemptAmount) << " превысит лимит на "
            << (currentSpent + attemptAmount - limitAmount) << ")";
        message = oss.str();
    }

    // ========================================================================
    // 2. ВАЛИДАЦИЯ ВВОДА, ДАТЫ И ШИФРОВАНИЕ (InputValidator)
    // ========================================================================

    bool InputValidator::isValidDate(const std::string& dateStr) {
        // Формат: ДД.ММ.ГГГГ (строго 10 символов)
        if (dateStr.length() != 10) return false;
        if (dateStr[2] != '.' || dateStr[5] != '.') return false;

        for (size_t i = 0; i < 10; ++i) {
            if (i == 2 || i == 5) continue;
            if (!std::isdigit(static_cast<unsigned char>(dateStr[i]))) return false;
        }

        int day = std::stoi(dateStr.substr(0, 2));
        int month = std::stoi(dateStr.substr(3, 2));
        int year = std::stoi(dateStr.substr(6, 4));

        if (year < 1970 || year > 2100) return false;
        if (month < 1 || month > 12) return false;

        int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        // Проверка високосного года
        if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
            daysInMonth[1] = 29;
        }

        if (day < 1 || day > daysInMonth[month - 1]) return false;

        return true;
    }

    std::string InputValidator::getCurrentDate() {
        std::time_t t = std::time(nullptr);
        std::tm tm = *std::localtime(&t);
        std::ostringstream oss;
        oss << std::setfill('0')
            << std::setw(2) << tm.tm_mday << "."
            << std::setw(2) << (tm.tm_mon + 1) << "."
            << std::setw(4) << (tm.tm_year + 1900);
        return oss.str();
    }

    bool InputValidator::isDateLessOrEqual(const std::string& date1, const std::string& date2) {
        if (!isValidDate(date1) || !isValidDate(date2)) return false;

        int d1 = std::stoi(date1.substr(0, 2));
        int m1 = std::stoi(date1.substr(3, 2));
        int y1 = std::stoi(date1.substr(6, 4));

        int d2 = std::stoi(date2.substr(0, 2));
        int m2 = std::stoi(date2.substr(3, 2));
        int y2 = std::stoi(date2.substr(6, 4));

        if (y1 != y2) return y1 < y2;
        if (m1 != m2) return m1 < m2;
        return d1 <= d2;
    }

    bool InputValidator::isDateLess(const std::string& date1, const std::string& date2) {
        if (!isValidDate(date1) || !isValidDate(date2)) return date1 < date2;

        int d1 = std::stoi(date1.substr(0, 2));
        int m1 = std::stoi(date1.substr(3, 2));
        int y1 = std::stoi(date1.substr(6, 4));

        int d2 = std::stoi(date2.substr(0, 2));
        int m2 = std::stoi(date2.substr(3, 2));
        int y2 = std::stoi(date2.substr(6, 4));

        if (y1 != y2) return y1 < y2;
        if (m1 != m2) return m1 < m2;
        return d1 < d2;
    }

    // [ТЗ 3]: Шифрование пароля методом XOR с маской и шестнадцатеричным представлением
    std::string InputValidator::encryptPassword(const std::string& rawPassword) {
        static const std::string salt = "ZenMoney_Secret_Key_2026";
        std::string hexResult = "";
        for (size_t i = 0; i < rawPassword.length(); ++i) {
            unsigned char c = rawPassword[i] ^ salt[i % salt.length()];
            char buf[3];
            std::snprintf(buf, sizeof(buf), "%02X", c);
            hexResult += buf;
        }
        return hexResult;
    }

    std::string InputValidator::decryptPassword(const std::string& encryptedPassword) {
        static const std::string salt = "ZenMoney_Secret_Key_2026";
        std::string rawResult = "";
        for (size_t i = 0; i + 1 < encryptedPassword.length(); i += 2) {
            std::string byteString = encryptedPassword.substr(i, 2);
            unsigned int byteVal;
            std::stringstream ss;
            ss << std::hex << byteString;
            ss >> byteVal;
            char c = static_cast<char>(byteVal ^ salt[(i / 2) % salt.length()]);
            rawResult += c;
        }
        return rawResult;
    }

    int InputValidator::readInt(const std::string& prompt, int minVal, int maxVal) {
        int value;
        while (true) {
            std::cout << prompt;
            if (std::cin >> value) {
                if (value >= minVal && value <= maxVal) {
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    return value;
                }
                std::cout << " [!] Число должно быть в диапазоне от " << minVal << " до " << maxVal << ". Повторите ввод.\n";
            } else {
                if (std::cin.eof()) {
                    throw ValidationException("Поток ввода завершен!");
                }
                std::cout << " [!] Некорректный ввод! Ожидается целое число.\n";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    }

    double InputValidator::readDouble(const std::string& prompt, double minVal, double maxVal) {
        double value;
        while (true) {
            std::cout << prompt;
            if (std::cin >> value) {
                if (value >= minVal && value <= maxVal) {
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    return value;
                }
                std::cout << " [!] Сумма должна быть от " << minVal << " до " << maxVal << ". Повторите ввод.\n";
            } else {
                if (std::cin.eof()) {
                    throw ValidationException("Поток ввода завершен!");
                }
                std::cout << " [!] Некорректный ввод! Ожидается вещественное число.\n";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
        }
    }

    std::string InputValidator::readString(const std::string& prompt, bool allowEmpty) {
        std::string s;
        while (true) {
            std::cout << prompt;
            if (!std::getline(std::cin, s)) {
                throw ValidationException("Поток ввода завершен!");
            }
            // Удаление пробелов по краям
            size_t start = s.find_first_not_of(" \t\r\n");
            size_t end = s.find_last_not_of(" \t\r\n");
            if (start == std::string::npos) {
                s = "";
            } else {
                s = s.substr(start, end - start + 1);
            }

            // Символ '|' - разделитель полей в файлах данных
            std::replace(s.begin(), s.end(), '|', '/');

            if (!s.empty() || allowEmpty) {
                return s;
            }
            std::cout << " [!] Поле не может быть пустым. Повторите ввод.\n";
        }
    }

    std::string InputValidator::readDate(const std::string& prompt, bool defaultToday) {
        while (true) {
            std::string defaultHint = defaultToday ? " (Enter для сегодня " + getCurrentDate() + "): " : ": ";
            std::cout << prompt << defaultHint;
            std::string input;
            if (!std::getline(std::cin, input)) {
                throw ValidationException("Поток ввода завершен!");
            }

            // Удаление пробелов
            size_t start = input.find_first_not_of(" \t\r\n");
            size_t end = input.find_last_not_of(" \t\r\n");
            if (start == std::string::npos) {
                input = "";
            } else {
                input = input.substr(start, end - start + 1);
            }

            if (input.empty() && defaultToday) {
                return getCurrentDate();
            }

            if (isValidDate(input)) {
                return input;
            }

            std::cout << " [!] Неверный календарный формат даты! Ожидается ДД.ММ.ГГГГ (например, 15.10.2026).\n";
        }
    }

    void InputValidator::pauseConsole() {
        std::cout << "\nНажмите [Enter] для продолжения...";
        std::string dummy;
        std::getline(std::cin, dummy);
        clearScreen();
    }

    void InputValidator::clearScreen() {
#ifdef _WIN32
        std::system("cls");
#else
        std::system("clear");
#endif
    }

    // ========================================================================
    // 3. ФОРМАТИРОВАННЫЙ ВЫВОД ТАБЛИЦ (ConsoleTable)
    // ========================================================================

    size_t ConsoleTable::utf8Length(const std::string& str) {
        size_t len = 0;
        for (size_t i = 0; i < str.length(); ++i) {
            unsigned char c = static_cast<unsigned char>(str[i]);
            // Не считаем continuation bytes в UTF-8 (10xxxxxx)
            if ((c & 0xC0) != 0x80) {
                len++;
            }
        }
        return len;
    }

    ConsoleTable::ConsoleTable(const std::vector<std::string>& columnHeaders)
        : headers(columnHeaders) {
        for (const auto& h : headers) {
            colWidths.push_back(static_cast<int>(utf8Length(h)));
        }
    }

    void ConsoleTable::addRow(const std::vector<std::string>& rowData) {
        rows.push_back(rowData);
        for (size_t i = 0; i < rowData.size() && i < colWidths.size(); ++i) {
            int len = static_cast<int>(utf8Length(rowData[i]));
            if (len > colWidths[i]) {
                colWidths[i] = len;
            }
        }
    }

    void ConsoleTable::printSeparator(std::ostream& os) const {
        os << "+";
        for (int w : colWidths) {
            os << std::string(w + 2, '-') << "+";
        }
        os << "\n";
    }

    void ConsoleTable::print(std::ostream& os) const {
        if (headers.empty()) return;

        printSeparator(os);

        // Заголовок
        os << "|";
        for (size_t i = 0; i < headers.size(); ++i) {
            int pad = colWidths[i] - static_cast<int>(utf8Length(headers[i]));
            os << " " << headers[i] << std::string(std::max(0, pad), ' ') << " |";
        }
        os << "\n";

        printSeparator(os);

        // Строки
        for (const auto& row : rows) {
            os << "|";
            for (size_t i = 0; i < colWidths.size(); ++i) {
                std::string cell = (i < row.size()) ? row[i] : "";
                int pad = colWidths[i] - static_cast<int>(utf8Length(cell));
                os << " " << cell << std::string(std::max(0, pad), ' ') << " |";
            }
            os << "\n";
        }

        printSeparator(os);
    }

    void ConsoleTable::clear() {
        rows.clear();
        for (size_t i = 0; i < headers.size(); ++i) {
            colWidths[i] = static_cast<int>(utf8Length(headers[i]));
        }
    }

} // namespace ZenMoneyApp
