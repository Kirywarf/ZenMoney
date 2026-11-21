#pragma once

#include "Models.h"
#include "DataStorage.h"
#include <memory>
#include <string>
#include <vector>

namespace ZenMoneyApp {

    // ========================================================================
    // 1. УПРАВЛЕНИЕ ПОЛЬЗОВАТЕЛЯМИ (UserManager)
    // ========================================================================

    // [ТЗ 2.3]: Класс-менеджер бизнес-логики UserManager
    // Авторизация, регистрация, шифрование паролей, управление пользователями
    class UserManager {
    private:
        DataStorage<User> userStorage;

    public:
        explicit UserManager(const std::string& storagePath = "data/users.txt");

        void load();
        void save();

        // Авторизация пользователя
        std::shared_ptr<User> authenticate(const std::string& login, const std::string& rawPassword);

        // Регистрация нового пользователя
        std::shared_ptr<User> registerUser(
            const std::string& login, const std::string& rawPassword,
            const std::string& fullName, const std::string& phone,
            const std::string& role = "User", const std::string& notes = "");

        // Поиск пользователя
        std::shared_ptr<User> findById(int userId) const;
        std::shared_ptr<User> findByLogin(const std::string& login) const;

        // Административные операции
        const std::vector<std::shared_ptr<User>>& getAllUsers() const;
        bool deleteUser(int userId);
        bool updateUserRole(int userId, const std::string& newRole);
        bool updateUserContacts(int userId, const std::string& newFullName,
                                const std::string& newPhone, const std::string& newNotes);

        // Инициализация стандартного администратора при первом запуске
        void initializeDefaultAdmin();
    };

    // ========================================================================
    // 2. УПРАВЛЕНИЕ СЧЕТАМИ (AccountManager)
    // ========================================================================

    // [ТЗ 2.3]: Класс-менеджер бизнес-логики AccountManager
    // CRUD счетов, автоматический пересчет остатков, межсчетные переводы и распределение средств
    class AccountManager {
    private:
        DataStorage<Account> accountStorage;

    public:
        explicit AccountManager(const std::string& storagePath = "data/accounts.txt");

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

        // Межсчетный перевод средств
        bool transfer(int fromAccountId, int toAccountId, double amount, const std::string& note = "");

        // Суммарный баланс по всем счетам пользователя (по валютам)
        double getTotalBalanceByCurrency(int userId, const std::string& currency) const;
    };

    // ========================================================================
    // 3. УПРАВЛЕНИЕ КАТЕГОРИЯМИ (CategoryManager)
    // ========================================================================

    // [ТЗ 2.3]: Класс-менеджер бизнес-логики CategoryManager
    // Управление классификатором категорий доходов и расходов
    class CategoryManager {
    private:
        DataStorage<Category> categoryStorage;

    public:
        explicit CategoryManager(const std::string& storagePath = "data/categories.txt");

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

        bool isSystemCategory(int categoryId) const noexcept;
        bool deleteCategory(int categoryId);
        bool updateCategory(int categoryId, const std::string& newName,
                            const std::string& newIcon, const std::string& newDesc);

        std::string getCategoryName(int categoryId) const;
    };

    // ========================================================================
    // 4. ФАБРИКА ТРАНЗАКЦИЙ (TransactionFactory)
    // ========================================================================

    // [ТЗ 4.14]: Паттерн проектирования ООП - Factory Method (Фабричный метод)
    // Инкапсулирует создание конкретных объектов транзакций (Income и Expense)
    class TransactionFactory {
    public:
        // Создание объекта Дохода
        static std::shared_ptr<Income> createIncome(
            int userId, int accountId, int categoryId, double amount,
            const std::string& date, const std::string& source,
            const std::string& description);

        // Создание объекта Расхода
        static std::shared_ptr<Expense> createExpense(
            int userId, int accountId, int categoryId, double amount,
            const std::string& date, const std::string& merchant,
            const std::string& paymentMethod, const std::string& description);

        // Полиморфное восстановление транзакции из строки сериализации
        static std::shared_ptr<Transaction> createFromType(
            const std::string& type, const std::string& serializedData);
    };

    // ========================================================================
    // 5. УПРАВЛЕНИЕ ТРАНЗАКЦИЯМИ (TransactionManager)
    // ========================================================================

    // [ТЗ 2.3]: Класс-менеджер бизнес-логики TransactionManager
    // Регистрация Income и Expense, проверка достаточности баланса, пересчет остатков,
    // поиск, сортировка и фильтрация операций
    class TransactionManager {
    private:
        DataStorage<Transaction> transactionStorage;

    public:
        explicit TransactionManager(const std::string& storagePath = "data/transactions.txt");

        void load();
        void save();

        // [ТЗ 4.8]: Перегрузка методов addTransaction
        void addTransaction(std::shared_ptr<Income> income, std::shared_ptr<Account> account);
        void addTransaction(std::shared_ptr<Expense> expense, std::shared_ptr<Account> account);
        void addTransaction(std::shared_ptr<Transaction> tx, std::shared_ptr<Account> account);

        // [ТЗ 4.8]: Перегрузка методов поиска find
        std::shared_ptr<Transaction> find(int transactionId) const;
        std::vector<std::shared_ptr<Transaction>> find(const std::string& description) const;

        // Удаление транзакции с автоматическим откатом баланса на счете
        bool removeTransaction(int transactionId, std::shared_ptr<Account> account);
        void deleteUserTransactions(int userId);

        // Редактирование транзакций с пересчетом баланса счета
        bool updateIncome(int transactionId, double newAmount, const std::string& newDate,
                          int newCatId, const std::string& newSource, const std::string& newDesc,
                          std::shared_ptr<Account> account);
        bool updateExpense(int transactionId, double newAmount, const std::string& newDate,
                           int newCatId, const std::string& newMerchant, const std::string& newPayMethod,
                           const std::string& newDesc, std::shared_ptr<Account> account);

        // Получение списка транзакций
        const std::vector<std::shared_ptr<Transaction>>& getAllTransactions() const;
        std::vector<std::shared_ptr<Transaction>> getUserTransactions(int userId) const;

        // [ТЗ 3]: Фильтрация транзакций
        std::vector<std::shared_ptr<Transaction>> filterByDateRange(
            int userId, const std::string& startDate, const std::string& endDate) const;

        std::vector<std::shared_ptr<Transaction>> filterByCategory(
            int userId, int categoryId) const;

        std::vector<std::shared_ptr<Transaction>> filterByAmountRange(
            int userId, double minAmount, double maxAmount) const;

        // [ТЗ 3]: Сортировка транзакций
        void sortByDate(bool ascending = false);
        void sortByAmount(bool ascending = false);
        void sortByDescription(bool ascending = true);

        // Расчет общей суммы расходов пользователя по конкретной категории за период
        double getCategoryExpenseSum(int userId, int categoryId,
                                     const std::string& startDate = "",
                                     const std::string& endDate = "") const;

        // Расчет общих сумм
        double getTotalIncome(int userId, const std::string& startDate = "", const std::string& endDate = "") const;
        double getTotalExpense(int userId, const std::string& startDate = "", const std::string& endDate = "") const;
    };

    // ========================================================================
    // 6. УПРАВЛЕНИЕ БЮДЖЕТОМ И ЛИМИТАМИ (BudgetManager)
    // ========================================================================

    // [ТЗ 2.3]: Класс-менеджер бизнес-логики BudgetManager
    // Формирование и утверждение бюджетного плана Budget, установка лимитов Limit по категориям,
    // автоматический мониторинг соблюдения лимитов при добавлении расхода (блок IDEF0 A3.2.1)
    class BudgetManager {
    private:
        DataStorage<Budget> budgetStorage;
        DataStorage<Limit> limitStorage;

    public:
        BudgetManager(const std::string& budgetPath = "data/budgets.txt",
                      const std::string& limitPath = "data/limits.txt");

        void load();
        void save();

        // Создание и утверждение бюджета
        std::shared_ptr<Budget> createBudget(
            int userId, const std::string& startDate, const std::string& endDate,
            double plannedIncome, double plannedBudget,
            const std::string& status = "Активный", const std::string& notes = "");

        std::shared_ptr<Budget> findBudgetById(int budgetId) const;
        std::shared_ptr<Budget> getActiveBudget(int userId) const;
        std::vector<std::shared_ptr<Budget>> getUserBudgets(int userId) const;

        // Установка лимита по категории в рамках бюджета
        std::shared_ptr<Limit> setCategoryLimit(
            int budgetId, int categoryId, double limitAmount, const std::string& notes = "");

        std::shared_ptr<Limit> findLimit(int budgetId, int categoryId) const;
        std::vector<std::shared_ptr<Limit>> getBudgetLimits(int budgetId) const;

        // [ТЗ 3 (A3.2.1)]: Мониторинг соблюдения лимитов категорий
        // Возвращает true если лимит не превышен, либо выставляет предупреждение в outWarning
        bool checkLimit(int userId, int categoryId, double expenseAmount,
                        double currentCategorySpent, std::string& outWarning,
                        const std::string& categoryName = "") const;

        bool deleteBudget(int budgetId);
        void deleteUserBudgets(int userId);
    };

    // ========================================================================
    // 7. УПРАВЛЕНИЕ ОТЧЕТАМИ (ReportManager)
    // ========================================================================

    // [ТЗ 2.3]: Класс-менеджер бизнес-логики ReportManager
    // Генерация аналитических отчетов Report: расчет суммарных доходов, расходов,
    // чистого денежного потока, структуры затрат в % и вывод на экран и в файл (блоки IDEF0 A2.1 и A3.2.3)
    class ReportManager {
    private:
        DataStorage<Report> reportStorage;

    public:
        explicit ReportManager(const std::string& storagePath = "data/reports.txt");

        void load();
        void save();

        // Генерация сводного финансового отчета
        std::shared_ptr<Report> generateSummaryReport(
            int userId, int budgetId,
            const std::string& startDate, const std::string& endDate,
            const TransactionManager& txMgr,
            const CategoryManager& catMgr,
            const BudgetManager& budgetMgr);

        // Генерация отчета по структуре расходов
        std::shared_ptr<Report> generateExpenseStructureReport(
            int userId, const std::string& startDate, const std::string& endDate,
            const TransactionManager& txMgr, const CategoryManager& catMgr);

        std::vector<std::shared_ptr<Report>> getUserReports(int userId) const;
        std::shared_ptr<Report> findById(int reportId) const;

        // Экспорт отчета в произвольный текстовый файл
        bool exportReportToFile(int reportId, const std::string& exportPath) const;
        void deleteUserReports(int userId);
    };

} // namespace ZenMoneyApp
