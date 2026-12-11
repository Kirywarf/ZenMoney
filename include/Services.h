#pragma once

// Сервисный слой (бизнес-логика).
// Каждый менеджер отвечает за свой набор данных, валидацию, расчеты и сохранение через DataStorage.

#include "Models.h"
#include "DataStorage.h"
#include <memory>
#include <string>
#include <vector>

namespace ZenMoneyApp {

    // Управление пользователями: вход, регистрация, смена ролей и создание дефолтного админа
    class UserManager {
    private:
        DataStorage<User> userStorage;

    public:
        UserManager(const std::string& storagePath = "data/users.txt");

        void load();
        void save();

        std::shared_ptr<User> authenticate(const std::string& login, const std::string& rawPassword);

        std::shared_ptr<User> registerUser(
            const std::string& login, const std::string& rawPassword,
            const std::string& fullName, const std::string& phone,
            const std::string& role = "Пользователь", const std::string& notes = "");

        std::shared_ptr<User> findById(int userId) const;
        std::shared_ptr<User> findByLogin(const std::string& login) const;

        const std::vector<std::shared_ptr<User>>& getAllUsers() const;
        bool deleteUser(int userId);
        bool updateUserRole(int userId, const std::string& newRole);
        bool updateUserContacts(int userId, const std::string& newFullName,
                                const std::string& newPhone, const std::string& newNotes);

        void initializeDefaultAdmin();
    };

    // Управление счетами пользователей, подсчет остатков по валютам и переводы между счетами
    class AccountManager {
    private:
        DataStorage<Account> accountStorage;

    public:
        AccountManager(const std::string& storagePath = "data/accounts.txt");

        void load();
        void save();

        std::shared_ptr<Account> createAccount(
            int userId, const std::string& accountName, const std::string& accountType,
            double initBalance, const std::string& currency, const std::string& notes = "");

        std::shared_ptr<Account> findById(int accountId) const;

        std::vector<std::shared_ptr<Account>> getUserAccounts(int userId) const;
        const std::vector<std::shared_ptr<Account>>& getAllAccounts() const;

        bool deleteAccount(int accountId);
        void deleteUserAccounts(int userId);
        bool updateAccount(int accountId, const std::string& newName,
                           const std::string& newType, const std::string& newNotes);

        bool transfer(int fromAccountId, int toAccountId, double amount, const std::string& note = "");

        double getTotalBalanceByCurrency(int userId, const std::string& currency) const;
    };

    // Управление справочником категорий + защита системных категорий (ID 1..12) от удаления
    class CategoryManager {
    private:
        DataStorage<Category> categoryStorage;

    public:
        CategoryManager(const std::string& storagePath = "data/categories.txt");

        void load();
        void save();

        void initializeDefaultCategories();

        std::shared_ptr<Category> createCategory(
            const std::string& name, const std::string& type,
            const std::string& icon, const std::string& description);

        std::shared_ptr<Category> findById(int categoryId) const;
        std::shared_ptr<Category> findByName(const std::string& name) const;

        const std::vector<std::shared_ptr<Category>>& getAllCategories() const;
        std::vector<std::shared_ptr<Category>> getExpenseCategories() const;
        std::vector<std::shared_ptr<Category>> getIncomeCategories() const;

        bool isSystemCategory(int categoryId) const;
        bool deleteCategory(int categoryId);
        bool updateCategory(int categoryId, const std::string& newName,
                            const std::string& newIcon, const std::string& newDesc);

        std::string getCategoryName(int categoryId) const;
    };

    // Фабрика транзакций (паттерн Factory).
    // Нужна, чтобы централизованно создавать Income/Expense и восстанавливать нужный тип при чтении файла.
    class TransactionFactory {
    public:
        static std::shared_ptr<Income> createIncome(
            int userId, int accountId, int categoryId, double amount,
            const std::string& date, const std::string& source,
            const std::string& description);

        static std::shared_ptr<Expense> createExpense(
            int userId, int accountId, int categoryId, double amount,
            const std::string& date, const std::string& merchant,
            const std::string& paymentMethod, const std::string& description);

        static std::shared_ptr<Transaction> createFromType(
            const std::string& type, const std::string& serializedData);
    };

    // Управление всеми доходами и расходами: добавление, откат баланса, фильтры, сортировка и агрегация сумм
    class TransactionManager {
    private:
        DataStorage<Transaction> transactionStorage;

    public:
        explicit TransactionManager(const std::string& storagePath = "data/transactions.txt");

        void load();
        void save();

        // Перегруженные методы добавления: для дохода, расхода и обобщенного указателя Transaction
        void addTransaction(std::shared_ptr<Income> income, std::shared_ptr<Account> account);
        void addTransaction(std::shared_ptr<Expense> expense, std::shared_ptr<Account> account);
        void addTransaction(std::shared_ptr<Transaction> tx, std::shared_ptr<Account> account);

        // Перегрузка поиска: по точному ID или по подстроке в описании
        std::shared_ptr<Transaction> find(int transactionId) const;
        std::vector<std::shared_ptr<Transaction>> find(const std::string& description) const;

        bool removeTransaction(int transactionId, std::shared_ptr<Account> account);
        bool hasAccountTransactions(int accountId) const;
        void deleteAccountTransactions(int accountId);
        void deleteUserTransactions(int userId);

        bool updateIncome(int transactionId, double newAmount, const std::string& newDate,
                          int newCatId, const std::string& newSource, const std::string& newDesc,
                          std::shared_ptr<Account> account);
        bool updateExpense(int transactionId, double newAmount, const std::string& newDate,
                           int newCatId, const std::string& newMerchant, const std::string& newPayMethod,
                           const std::string& newDesc, std::shared_ptr<Account> account);

        const std::vector<std::shared_ptr<Transaction>>& getAllTransactions() const;
        std::vector<std::shared_ptr<Transaction>> getUserTransactions(int userId) const;

        std::vector<std::shared_ptr<Transaction>> filterByDateRange(
            int userId, const std::string& startDate, const std::string& endDate) const;

        std::vector<std::shared_ptr<Transaction>> filterByCategory(
            int userId, int categoryId) const;

        std::vector<std::shared_ptr<Transaction>> filterByAmountRange(
            int userId, double minAmount, double maxAmount) const;

        void sortByDate(bool ascending = false);
        void sortByAmount(bool ascending = false);

        // Аналитические подсчеты (есть перегрузки с фильтром по конкретной валюте счета)
        double getCategoryExpenseSum(int userId, int categoryId,
                                     const std::string& startDate = "",
                                     const std::string& endDate = "") const;
        // Аналитические подсчеты (есть перегрузки с фильтром по конкретной валюте счета)
        double getCategoryExpenseSum(int userId, int categoryId,
                                     const std::string& startDate,
                                     const std::string& endDate,
                                     const AccountManager& accMgr,
                                     const std::string& currency) const;

        double getTotalIncome(int userId, const std::string& startDate = "", const std::string& endDate = "") const;
        double getTotalIncome(int userId, const std::string& startDate,
                              const std::string& endDate,
                              const AccountManager& accMgr,
                              const std::string& currency) const;
        double getTotalExpense(int userId, const std::string& startDate = "", const std::string& endDate = "") const;
        double getTotalExpense(int userId, const std::string& startDate,
                               const std::string& endDate,
                               const AccountManager& accMgr,
                               const std::string& currency) const;
        std::vector<std::string> getUsedCurrencies(int userId,
                                                   const std::string& startDate,
                                                   const std::string& endDate,
                                                   const AccountManager& accMgr) const;
    };

    // Управление бюджетами на период и лимитами по отдельным категориям
    class BudgetManager {
    private:
        DataStorage<Budget> budgetStorage;
        DataStorage<Limit> limitStorage;

    public:
        BudgetManager(const std::string& budgetPath = "data/budgets.txt",
                      const std::string& limitPath = "data/limits.txt");

        void load();
        void save();

        std::shared_ptr<Budget> createBudget(
            int userId, const std::string& startDate, const std::string& endDate,
            double plannedIncome, double plannedBudget,
            const std::string& status = "Активный", const std::string& notes = "");

        std::shared_ptr<Budget> findBudgetById(int budgetId) const;
        std::shared_ptr<Budget> getActiveBudget(int userId) const;
        std::vector<std::shared_ptr<Budget>> getUserBudgets(int userId) const;

        std::shared_ptr<Limit> setCategoryLimit(
            int budgetId, int categoryId, double limitAmount, const std::string& notes = "");

        std::shared_ptr<Limit> findLimit(int budgetId, int categoryId) const;
        std::vector<std::shared_ptr<Limit>> getBudgetLimits(int budgetId) const;

        bool checkLimit(int userId, int categoryId, double expenseAmount,
                        double currentCategorySpent, std::string& outWarning,
                        const std::string& categoryName = "") const;

        bool deleteBudget(int budgetId);
        void deleteUserBudgets(int userId);
    };

    // Генерация сводных финансовых отчетов и экспорт в текстовый файл
    class ReportManager {
    private:
        DataStorage<Report> reportStorage;

    public:
        ReportManager(const std::string& storagePath = "data/reports.txt");

        void load();
        void save();

        std::shared_ptr<Report> generateSummaryReport(
            int userId, int budgetId,
            const std::string& startDate, const std::string& endDate,
            const TransactionManager& txMgr,
            const CategoryManager& catMgr,
            const BudgetManager& budgetMgr,
            const AccountManager* accMgr = nullptr);

        std::shared_ptr<Report> generateExpenseStructureReport(
            int userId, const std::string& startDate, const std::string& endDate,
            const TransactionManager& txMgr, const CategoryManager& catMgr,
            const AccountManager* accMgr = nullptr);

        std::vector<std::shared_ptr<Report>> getUserReports(int userId) const;
        std::shared_ptr<Report> findById(int reportId) const;

        bool exportReportToFile(int reportId, const std::string& exportPath) const;
        void deleteUserReports(int userId);
    };

}
