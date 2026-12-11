#pragma once

// Базовые утилиты проекта: своя иерархия исключений, валидация ввода и отрисовка таблиц в консоли

#include <exception>
#include <iostream>
#include <string>
#include <vector>

namespace ZenMoneyApp {

    // Базовое исключение для всех ошибок бизнес-логики и работы с файлами.
    // Наследуемся от std::exception (это 2-й уровень наследования, дальше идут конкретные ошибки).
    class FinanceException : public std::exception {
    protected:
        std::string message;

    public:
        explicit FinanceException(const std::string& msg);
        virtual ~FinanceException() noexcept = default;

        const char* what() const noexcept override;
    };

    // Конкретные классы исключений под разные ситуации (3-й уровень наследования)
    // Не хватает денег на счете для списания или перевода
    class InsufficientFundsException : public FinanceException {
    public:
        InsufficientFundsException(double currentBalance, double requiredAmount);
    };

    // Некорректные данные от пользователя (пустой логин, кривая дата, отрицательная сумма и т.д.)
    class ValidationException : public FinanceException {
    public:
        explicit ValidationException(const std::string& msg);
    };

    // Не нашли запись по ID или имени
    class NotFoundException : public FinanceException {
    public:
        explicit NotFoundException(const std::string& entityName, int id);
        explicit NotFoundException(const std::string& msg);
    };

    // Проблемы при открытии/чтении/записи файлов базы данных или отчетов
    class FileException : public FinanceException {
    public:
        explicit FileException(const std::string& fileName, const std::string& details);
    };

    // Превышен установленный лимит расходов по категории (ловим как предупреждение)
    class LimitExceededException : public FinanceException {
    public:
        LimitExceededException(const std::string& categoryName, double currentSpent, double limitAmount, double attemptAmount);
    };

    // Мелкие inline-проверки для сумм, чтобы не дублировать условия по всему коду
    inline bool isPositiveAmount(double amount) noexcept {
        return amount > 0.0;
    }

    inline bool isNonNegative(double amount) noexcept {
        return amount >= 0.0;
    }

    // Набор статических утилит для безопасного ввода с клавиатуры, работы с датами и шифрования паролей.
    // Экземпляр класса создавать не нужно — все методы вызываются напрямую через InputValidator::...
    class InputValidator {
    public:
        // Проверка и сравнение дат в формате ДД.ММ.ГГГГ
        static bool isValidDate(const std::string& dateStr);
        static std::string getCurrentDate();

        static bool isDateLessOrEqual(const std::string& date1, const std::string& date2);
        static bool isDateLess(const std::string& date1, const std::string& date2);

        // Простое хеширование/обфускация пароля перед сохранением в users.txt
        static std::string encryptPassword(const std::string& rawPassword);

        // Защищенный ввод с консоли (с очисткой буфера и повтором при ошибках)
        static int readInt(const std::string& prompt, int minVal = -2147483647, int maxVal = 2147483647);
        static double readDouble(const std::string& prompt, double minVal = 0.0, double maxVal = 1e12);
        static std::string readString(const std::string& prompt, bool allowEmpty = false);
        static std::string readDate(const std::string& prompt, bool defaultToday = true);
        static void pauseConsole();
        static void clearScreen();
    };

    // Помощник для красивой отрисовки текстовых таблиц с автоподбором ширины столбцов (с учетом кириллицы в UTF-8)
    class ConsoleTable {
    private:
        std::vector<std::string> headers;
        std::vector<int> colWidths;
        std::vector<std::vector<std::string>> rows;

    public:
        ConsoleTable(const std::vector<std::string>& columnHeaders);

        void addRow(const std::vector<std::string>& rowData);
        void print(std::ostream& os = std::cout) const;

    private:
        void printSeparator(std::ostream& os) const;
        static size_t utf8Length(const std::string& str);
    };

}
