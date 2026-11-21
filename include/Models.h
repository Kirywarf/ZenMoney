#pragma once

#include <iostream>
#include <memory>
#include <string>

namespace ZenMoneyApp {

    // ========================================================================
    // 1. АБСТРАКТНЫЙ БАЗОВЫЙ КЛАСС Record (Уровень 1)
    // ========================================================================

    // [ТЗ 2.1 - Уровень 1]: Абстрактный базовый класс Record
    // [ТЗ 4.1]: Инкапсуляция, наследование, полиморфизм
    // [ТЗ 4.3]: Минимум один абстрактный класс
    class Record {
    protected:
        int id; // [ТЗ 4.1]: Защищенное поле (инкапсуляция)

        // [ТЗ 4.10]: Статические поля (счетчик созданных объектов и генератор ID)
        static int nextId;
        static int totalRecordsCreated;

    public:
        Record();
        explicit Record(int recordId);
        virtual ~Record();

        // [ТЗ 4.10]: Статические методы
        static int generateId();
        static void updateNextId(int loadedId);
        static int getTotalRecordsCreated() noexcept;

        // [ТЗ 2.1, 4.3]: Чисто виртуальные методы интерфейса сериализации и работы с записями
        virtual void serialize(std::ostream& os) const = 0;
        virtual void deserialize(std::istream& is) = 0;
        virtual int getId() const = 0;
        virtual std::string getRecordType() const = 0;

        // Сеттер ID
        void setId(int newId) noexcept { id = newId; }

        // [ТЗ 4.8]: Перегрузка операторов сравнения
        bool operator==(const Record& other) const noexcept;
        bool operator<(const Record& other) const noexcept;

        // [ТЗ 4.5, 4.13]: Дружественные функции для потокового ввода-вывода
        friend std::ostream& operator<<(std::ostream& os, const Record& record);
        friend std::istream& operator>>(std::istream& is, Record& record);
    };

    // ========================================================================
    // 2. ПОЛЬЗОВАТЕЛЬ СИСТЕМЫ (User : public Record)
    // ========================================================================

    // [ТЗ 2.2]: Сущность User (наследник Record)
    // Атрибуты по ER-диаграмме: UserID (PK), Login, PasswordHash, FullName, Phone, Role, Notes
    // [ТЗ 4.11]: Динамическое выделение памяти (char* notes, new[], delete[], правило трех/пяти)
    class User : public Record {
    private:
        std::string login;
        std::string passwordHash;
        std::string fullName;
        std::string phone;
        std::string role; // "Admin" или "User"
        char* notes;      // [ТЗ 4.11]: Динамический буфер для заметок

    public:
        User();
        // [ТЗ 4.4]: Передача параметров по значению (id) и по константной ссылке (строки)
        User(int userId, const std::string& userLogin, const std::string& pwdHash,
             const std::string& name, const std::string& userPhone,
             const std::string& userRole, const std::string& userNotes);

        // [ТЗ 4.11]: Конструктор копирования (глубокое копирование динамической памяти)
        User(const User& other);

        // [ТЗ 4.11]: Оператор присваивания (глубокое копирование)
        User& operator=(const User& other);

        // [ТЗ 4.11]: Перемещающий конструктор и оператор перемещения
        User(User&& other) noexcept;
        User& operator=(User&& other) noexcept;

        // [ТЗ 4.11]: Деструктор с освобождением динамической памяти delete[]
        ~User() override;

        // Геттеры и сеттеры
        int getUserId() const noexcept { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "User"; }

        const std::string& getLogin() const noexcept { return login; }
        void setLogin(const std::string& newLogin) { login = newLogin; }

        const std::string& getPasswordHash() const noexcept { return passwordHash; }
        void setPasswordHash(const std::string& newHash) { passwordHash = newHash; }

        const std::string& getFullName() const noexcept { return fullName; }
        void setFullName(const std::string& name) { fullName = name; }

        const std::string& getPhone() const noexcept { return phone; }
        void setPhone(const std::string& newPhone) { phone = newPhone; }

        const std::string& getRole() const noexcept { return role; }
        void setRole(const std::string& newRole) { role = newRole; }
        bool isAdmin() const noexcept { return role == "Admin"; }
        std::string getRoleDisplayName() const { return isAdmin() ? "Администратор" : "Пользователь"; }

        std::string getNotes() const;
        void setNotes(const std::string& newNotes);

        // [ТЗ 2.1, 4.8]: Переопределение чисто виртуальных методов сериализации
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // ========================================================================
    // 3. ФИНАНСОВЫЙ СЧЕТ (Account : public Record)
    // ========================================================================

    // [ТЗ 2.2]: Сущность Account (наследник Record)
    // Атрибуты по ER-диаграмме: AccountID (PK), UserID (FK), AccountName, AccountType, Balance, Currency, CreatedDate, Notes
    // [ТЗ 4.8]: Перегрузка операторов (+, -, +=, -=)
    class Account : public Record {
    private:
        int userId;
        std::string accountName;
        std::string accountType;
        double balance;
        std::string currency;
        std::string createdDate;
        std::string notes;

    public:
        Account();
        // [ТЗ 4.4]: Передача по значению (id, userId, balance) и по ссылке (строки)
        Account(int accId, int uId, const std::string& name, const std::string& type,
                double initBalance, const std::string& curr, const std::string& date,
                const std::string& accNotes);

        int getAccountId() const noexcept { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Account"; }

        int getUserId() const noexcept { return userId; }
        void setUserId(int uId) noexcept { userId = uId; }

        const std::string& getAccountName() const noexcept { return accountName; }
        void setAccountName(const std::string& name) { accountName = name; }

        const std::string& getAccountType() const noexcept { return accountType; }
        void setAccountType(const std::string& type) { accountType = type; }

        double getBalance() const noexcept { return balance; }
        void setBalance(double b) noexcept { balance = b; }

        const std::string& getCurrency() const noexcept { return currency; }
        void setCurrency(const std::string& curr) { currency = curr; }

        const std::string& getCreatedDate() const noexcept { return createdDate; }
        void setCreatedDate(const std::string& date) { createdDate = date; }

        const std::string& getNotes() const noexcept { return notes; }
        void setNotes(const std::string& n) { notes = n; }

        // [ТЗ 4.8]: Перегрузка бинарных операторов для изменения баланса счета
        Account operator+(double amount) const;
        Account operator-(double amount) const;
        Account& operator+=(double amount);
        Account& operator-=(double amount);

        // Методы пополнения и списания
        void deposit(double amount);
        void withdraw(double amount);

        // [ТЗ 2.1, 4.8]: Сериализация
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // ========================================================================
    // 4. КАТЕГОРИЯ (Category : public Record)
    // ========================================================================

    // [ТЗ 2.2]: Сущность Category (наследник Record)
    // Атрибуты по ER-диаграмме: CategoryID (PK), CategoryName, Type ("Income"/"Expense"), Icon, Description
    class Category : public Record {
    private:
        std::string categoryName;
        std::string type; // "Income" или "Expense"
        std::string icon;
        std::string description;

    public:
        Category();
        Category(int catId, const std::string& name, const std::string& catType,
                 const std::string& catIcon, const std::string& desc);

        int getCategoryId() const noexcept { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Category"; }

        const std::string& getCategoryName() const noexcept { return categoryName; }
        void setCategoryName(const std::string& name) { categoryName = name; }

        const std::string& getType() const noexcept { return type; }
        void setType(const std::string& catType) { type = catType; }
        bool isExpense() const noexcept { return type == "Expense" || type == "Расход"; }
        bool isIncome() const noexcept { return type == "Income" || type == "Доход"; }
        std::string getTypeDisplayName() const { return isIncome() ? "Доход" : "Расход"; }

        const std::string& getIcon() const noexcept { return icon; }
        void setIcon(const std::string& catIcon) { icon = catIcon; }

        const std::string& getDescription() const noexcept { return description; }
        void setDescription(const std::string& desc) { description = desc; }

        // [ТЗ 2.1, 4.8]: Сериализация
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // ========================================================================
    // 5. БЮДЖЕТ (Budget : public Record)
    // ========================================================================

    // [ТЗ 2.2]: Сущность Budget (наследник Record)
    // Атрибуты по ER-диаграмме: BudgetID (PK), UserID (FK), StartDate, EndDate, TotalIncome, TotalBudget, Status, Notes
    class Budget : public Record {
    private:
        int userId;
        std::string startDate;
        std::string endDate;
        double totalIncome;
        double totalBudget;
        std::string status; // "Активный" или "Завершенный"
        std::string notes;

    public:
        Budget();
        Budget(int bId, int uId, const std::string& start, const std::string& end,
               double incomePlan, double budgetPlan, const std::string& bStatus,
               const std::string& bNotes);

        int getBudgetId() const noexcept { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Budget"; }

        int getUserId() const noexcept { return userId; }
        void setUserId(int uId) noexcept { userId = uId; }

        const std::string& getStartDate() const noexcept { return startDate; }
        void setStartDate(const std::string& start) { startDate = start; }

        const std::string& getEndDate() const noexcept { return endDate; }
        void setEndDate(const std::string& end) { endDate = end; }

        double getTotalIncome() const noexcept { return totalIncome; }
        void setTotalIncome(double val) noexcept { totalIncome = val; }

        double getTotalBudget() const noexcept { return totalBudget; }
        void setTotalBudget(double val) noexcept { totalBudget = val; }

        const std::string& getStatus() const noexcept { return status; }
        void setStatus(const std::string& st) { status = st; }
        bool isActive() const noexcept { return status == "Активный"; }

        const std::string& getNotes() const noexcept { return notes; }
        void setNotes(const std::string& n) { notes = n; }

        // [ТЗ 2.1, 4.8]: Сериализация
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // ========================================================================
    // 6. ЛИМИТ КАТЕГОРИИ (Limit : public Record)
    // ========================================================================

    // [ТЗ 2.2]: Сущность Limit (наследник Record)
    // Атрибуты по ER-диаграмме: LimitID (PK), BudgetID (FK), CategoryID (FK), LimitAmount, Notes
    class Limit : public Record {
    private:
        int budgetId;
        int categoryId;
        double limitAmount;
        std::string notes;

    public:
        Limit();
        Limit(int lId, int bId, int catId, double amount, const std::string& lNotes);

        int getLimitId() const noexcept { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Limit"; }

        int getBudgetId() const noexcept { return budgetId; }
        void setBudgetId(int bId) noexcept { budgetId = bId; }

        int getCategoryId() const noexcept { return categoryId; }
        void setCategoryId(int catId) noexcept { categoryId = catId; }

        double getLimitAmount() const noexcept { return limitAmount; }
        void setLimitAmount(double amount) noexcept { limitAmount = amount; }

        const std::string& getNotes() const noexcept { return notes; }
        void setNotes(const std::string& n) { notes = n; }

        // [ТЗ 2.1, 4.8]: Сериализация
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // ========================================================================
    // 7. ТРАНЗАКЦИЯ (Transaction : public Record, Уровень 2)
    // ========================================================================

    // [ТЗ 2.1 - Уровень 2]: Промежуточный базовый класс Transaction : public Record
    // [ТЗ 4.2]: Иерархия из 3 уровней: Record -> Transaction -> Income / Expense
    class Transaction : public Record {
    protected:
        int userId;
        int accountId;
        int categoryId;
        double amount;
        std::string date;
        std::string description;

    public:
        Transaction();
        // [ТЗ 4.4]: Передача по значению и по константной ссылке
        Transaction(int txId, int uId, int accId, int catId, double txAmount,
                    const std::string& txDate, const std::string& desc);
        ~Transaction() override;

        int getUserId() const noexcept { return userId; }
        void setUserId(int uId) noexcept { userId = uId; }

        int getAccountId() const noexcept { return accountId; }
        void setAccountId(int accId) noexcept { accountId = accId; }

        int getCategoryId() const noexcept { return categoryId; }
        void setCategoryId(int catId) noexcept { categoryId = catId; }

        double getAmount() const noexcept { return amount; }
        void setAmount(double amt) noexcept { amount = amt; }

        const std::string& getDate() const noexcept { return date; }
        void setDate(const std::string& d) { date = d; }

        const std::string& getDescription() const noexcept { return description; }
        void setDescription(const std::string& desc) { description = desc; }

        int getId() const override { return id; }

        // [ТЗ 2.1, 4.3]: Чисто виртуальные методы проведения операций
        virtual void apply(std::shared_ptr<Account> account) = 0;
        virtual void rollback(std::shared_ptr<Account> account) = 0;
        virtual std::string getType() const = 0;

        // [ТЗ 4.8]: Перегрузка операторов сравнения
        bool operator<(const Transaction& other) const noexcept;
    };

    // ========================================================================
    // 8. ДОХОД (Income : public Transaction, Уровень 3)
    // ========================================================================

    // [ТЗ 2.1 - Уровень 3]: Конкретный класс Income : public Transaction
    // Атрибуты по ER-диаграмме: IncomeID (PK), UserID (FK), AccountID (FK), CategoryID (FK), Amount, IncomeDate, Source, Description
    class Income : public Transaction {
    private:
        std::string source;

    public:
        Income();
        Income(int incId, int uId, int accId, int catId, double incAmount,
               const std::string& incDate, const std::string& incSource,
               const std::string& desc);

        int getIncomeId() const noexcept { return id; }
        const std::string& getIncomeDate() const noexcept { return date; }
        void setIncomeDate(const std::string& d) { date = d; }

        const std::string& getSource() const noexcept { return source; }
        void setSource(const std::string& s) { source = s; }

        std::string getRecordType() const override { return "Income"; }
        std::string getType() const override { return "Income"; }

        // [ТЗ 2.1, 4.8]: Проведение операции дохода (пополнение баланса)
        void apply(std::shared_ptr<Account> account) override;

        // [ТЗ 2.1, 4.8]: Откат операции дохода (списание с баланса)
        void rollback(std::shared_ptr<Account> account) override;

        // [ТЗ 2.1, 4.8]: Сериализация
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // ========================================================================
    // 9. РАСХОД (Expense : public Transaction, Уровень 3)
    // ========================================================================

    // [ТЗ 2.1 - Уровень 3]: Конкретный класс Expense : public Transaction
    // Атрибуты по ER-диаграмме: ExpenseID (PK), UserID (FK), AccountID (FK), CategoryID (FK), Amount, ExpenseDate, Merchant, PaymentMethod, Description
    class Expense : public Transaction {
    private:
        std::string merchant;
        std::string paymentMethod;

    public:
        Expense();
        Expense(int expId, int uId, int accId, int catId, double expAmount,
                const std::string& expDate, const std::string& expMerchant,
                const std::string& payMethod, const std::string& desc);

        int getExpenseId() const noexcept { return id; }
        const std::string& getExpenseDate() const noexcept { return date; }
        void setExpenseDate(const std::string& d) { date = d; }

        const std::string& getMerchant() const noexcept { return merchant; }
        void setMerchant(const std::string& m) { merchant = m; }

        const std::string& getPaymentMethod() const noexcept { return paymentMethod; }
        void setPaymentMethod(const std::string& pm) { paymentMethod = pm; }

        std::string getRecordType() const override { return "Expense"; }
        std::string getType() const override { return "Expense"; }

        // [ТЗ 2.1, 4.8]: Проведение операции расхода (списание с баланса)
        void apply(std::shared_ptr<Account> account) override;

        // [ТЗ 2.1, 4.8]: Откат операции расхода (возврат на баланс)
        void rollback(std::shared_ptr<Account> account) override;

        // [ТЗ 2.1, 4.8]: Сериализация
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // ========================================================================
    // 10. ОТЧЕТ (Report : public Record)
    // ========================================================================

    // [ТЗ 2.2]: Сущность Report (наследник Record)
    // Атрибуты по ER-диаграмме: ReportID (PK), UserID (FK), BudgetID (FK), ReportType, GeneratedDate, PeriodAnalyzed, ReportData
    class Report : public Record {
    private:
        int userId;
        int budgetId;
        std::string reportType;
        std::string generatedDate;
        std::string periodAnalyzed;
        std::string reportData;

    public:
        Report();
        Report(int rId, int uId, int bId, const std::string& type,
               const std::string& genDate, const std::string& period,
               const std::string& data);

        int getReportId() const noexcept { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Report"; }

        int getUserId() const noexcept { return userId; }
        void setUserId(int uId) noexcept { userId = uId; }

        int getBudgetId() const noexcept { return budgetId; }
        void setBudgetId(int bId) noexcept { budgetId = bId; }

        const std::string& getReportType() const noexcept { return reportType; }
        void setReportType(const std::string& type) { reportType = type; }

        const std::string& getGeneratedDate() const noexcept { return generatedDate; }
        void setGeneratedDate(const std::string& date) { generatedDate = date; }

        const std::string& getPeriodAnalyzed() const noexcept { return periodAnalyzed; }
        void setPeriodAnalyzed(const std::string& period) { periodAnalyzed = period; }

        const std::string& getReportData() const noexcept { return reportData; }
        void setReportData(const std::string& data) { reportData = data; }

        // [ТЗ 2.1, 4.8]: Сериализация
        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

} // namespace ZenMoneyApp
