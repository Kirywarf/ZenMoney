#pragma once

#include <exception>
#include <iostream>
#include <string>
#include <vector>

namespace ZenMoneyApp {

    class FinanceException : public std::exception {
    protected:
        std::string message;

    public:
        explicit FinanceException(const std::string& msg);
        virtual ~FinanceException() noexcept = default;

        const char* what() const noexcept override;
    };

    class InsufficientFundsException : public FinanceException {
    public:
        InsufficientFundsException(double currentBalance, double requiredAmount);
    };

    class ValidationException : public FinanceException {
    public:
        explicit ValidationException(const std::string& msg);
    };

    class NotFoundException : public FinanceException {
    public:
        explicit NotFoundException(const std::string& entityName, int id);
        explicit NotFoundException(const std::string& msg);
    };

    class FileException : public FinanceException {
    public:
        explicit FileException(const std::string& fileName, const std::string& details);
    };

    class LimitExceededException : public FinanceException {
    public:
        LimitExceededException(const std::string& categoryName, double currentSpent, double limitAmount, double attemptAmount);
    };

    inline bool isPositiveAmount(double amount) noexcept {
        return amount > 0.0;
    }

    inline bool isNonNegative(double amount) noexcept {
        return amount >= 0.0;
    }

    class InputValidator {
    public:
        static bool isValidDate(const std::string& dateStr);
        static std::string getCurrentDate();

        static bool isDateLessOrEqual(const std::string& date1, const std::string& date2);
        static bool isDateLess(const std::string& date1, const std::string& date2);

        static std::string encryptPassword(const std::string& rawPassword);
        static std::string decryptPassword(const std::string& encryptedPassword);

        static int readInt(const std::string& prompt, int minVal = -2147483647, int maxVal = 2147483647);
        static double readDouble(const std::string& prompt, double minVal = 0.0, double maxVal = 1e12);
        static std::string readString(const std::string& prompt, bool allowEmpty = false);
        static std::string readDate(const std::string& prompt, bool defaultToday = true);
        static void pauseConsole();
        static void clearScreen();
    };

    class ConsoleTable {
    private:
        std::vector<std::string> headers;
        std::vector<int> colWidths;
        std::vector<std::vector<std::string>> rows;

    public:
        ConsoleTable(const std::vector<std::string>& columnHeaders);

        void addRow(const std::vector<std::string>& rowData);
        void print(std::ostream& os = std::cout) const;
        void clear();

    private:
        void printSeparator(std::ostream& os) const;
        static size_t utf8Length(const std::string& str);
    };

}
