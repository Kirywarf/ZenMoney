#pragma once

#include <exception>
#include <iostream>
#include <string>
#include <vector>

namespace ZenMoneyApp {

    // ========================================================================
    // 1. СОБСТВЕННЫЕ КЛАССЫ ИСКЛЮЧЕНИЙ (Exceptions)
    // ========================================================================

    // [ТЗ 4.7]: Собственный базовый класс исключений, наследуемый от std::exception
    class FinanceException : public std::exception {
    protected:
        std::string message;

    public:
        explicit FinanceException(const std::string& msg);
        virtual ~FinanceException() noexcept = default;

        const char* what() const noexcept override;
    };

    // [ТЗ 4.7]: Исключение при недостатке средств на счете (предотвращение овердрафта)
    class InsufficientFundsException : public FinanceException {
    public:
        InsufficientFundsException(double currentBalance, double requiredAmount);
    };

    // [ТЗ 4.7]: Исключение при ошибках валидации данных (формат даты, отрицательная сумма и др.)
    class ValidationException : public FinanceException {
    public:
        explicit ValidationException(const std::string& msg);
    };

    // [ТЗ 4.7]: Исключение при отсутствии искомого объекта (пользователь, счет, категория и т.д.)
    class NotFoundException : public FinanceException {
    public:
        explicit NotFoundException(const std::string& entityName, int id);
        explicit NotFoundException(const std::string& msg);
    };

    // [ТЗ 4.7]: Исключение при операциях ввода-вывода файлов
    class FileException : public FinanceException {
    public:
        explicit FileException(const std::string& fileName, const std::string& details);
    };

    // [ТЗ 4.7]: Исключение при превышении бюджетного лимита
    class LimitExceededException : public FinanceException {
    public:
        LimitExceededException(const std::string& categoryName, double currentSpent, double limitAmount, double attemptAmount);
    };

    // ========================================================================
    // 2. ВАЛИДАЦИЯ ВВОДА, ДАТЫ И ШИФРОВАНИЕ (InputValidator)
    // ========================================================================

    // [ТЗ 4.5]: Встроенные (inline) функции проверки данных
    inline bool isPositiveAmount(double amount) noexcept {
        return amount > 0.0;
    }

    inline bool isNonNegative(double amount) noexcept {
        return amount >= 0.0;
    }

    class InputValidator {
    public:
        // [ТЗ 3 (A1.2)]: Проверка формата даты ДД.ММ.ГГГГ
        static bool isValidDate(const std::string& dateStr);

        // Получение текущей даты в формате ДД.ММ.ГГГГ
        static std::string getCurrentDate();

        // Сравнение дат в формате ДД.ММ.ГГГГ (возвращает true если date1 <= date2)
        static bool isDateLessOrEqual(const std::string& date1, const std::string& date2);

        // Строгое сравнение дат в формате ДД.ММ.ГГГГ (возвращает true если date1 < date2)
        static bool isDateLess(const std::string& date1, const std::string& date2);

        // [ТЗ 3]: Шифрование / хэширование паролей (XOR + соль)
        static std::string encryptPassword(const std::string& rawPassword);
        static std::string decryptPassword(const std::string& encryptedPassword);

        // [ТЗ 4.13]: Безопасный ввод данных с контролем состояния потока cin
        static int readInt(const std::string& prompt, int minVal = -2147483647, int maxVal = 2147483647);
        static double readDouble(const std::string& prompt, double minVal = 0.0, double maxVal = 1e12);
        static std::string readString(const std::string& prompt, bool allowEmpty = false);
        static std::string readDate(const std::string& prompt, bool defaultToday = true);
        static void pauseConsole();
        static void clearScreen();
    };

    // ========================================================================
    // 3. ФОРМАТИРОВАННЫЙ ВЫВОД ТАБЛИЦ (ConsoleTable)
    // ========================================================================

    // Вспомогательный класс для форматированного вывода таблиц в консоль (iomanip)
    class ConsoleTable {
    private:
        std::vector<std::string> headers;
        std::vector<int> colWidths;
        std::vector<std::vector<std::string>> rows;

    public:
        explicit ConsoleTable(const std::vector<std::string>& columnHeaders);

        void addRow(const std::vector<std::string>& rowData);
        void print(std::ostream& os = std::cout) const;
        void clear();

    private:
        void printSeparator(std::ostream& os) const;
        static size_t utf8Length(const std::string& str);
    };

} // namespace ZenMoneyApp
