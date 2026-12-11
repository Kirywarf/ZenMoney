#pragma once

// Модели предметной области (сущности, которые хранятся в базе и участвуют в расчетах).
// Иерархия наследования: Record (1 ур.) -> Transaction (2 ур.) -> Income / Expense (3 ур.).

#include <iostream>
#include <memory>
#include <string>

namespace ZenMoneyApp {

    // Базовый АБСТРАКТНЫЙ класс для любой записи в системе (1-й уровень наследования).
    // Содержит общий ID, глобальный генератор ID и чисто виртуальный интерфейс для чтения/записи.
    class Record {
    protected:
        int id;

        static int nextId;              // следующий свободный ID для автоинкремента
        static int totalRecordsCreated; // общий счетчик созданных за сессию объектов (для статистики админа)

    public:
        Record();
        Record(int recordId);
        virtual ~Record();

        // Статические методы для работы со сквозной нумерацией записей
        static int generateId();
        static void updateNextId(int loadedId);
        static int getTotalRecordsCreated() noexcept;

        // Чисто виртуальные методы (= 0) — именно они делают класс абстрактным
        virtual void serialize(std::ostream& os) const = 0;
        virtual void deserialize(std::istream& is) = 0;
        virtual int getId() const = 0;
        virtual std::string getRecordType() const = 0;

        void setId(int newId) { id = newId; }

        bool operator==(const Record& other) const noexcept;
        bool operator<(const Record& other) const;

        // Дружественные операторы: полиморфно вызывают serialize/deserialize у нужного наследника
        friend std::ostream& operator<<(std::ostream& os, const Record& record);
        friend std::istream& operator>>(std::istream& is, Record& record);
    };

    // Модель пользователя (логин, хеш пароля, роль и заметки).
    // Здесь специально используется сырой указатель char* notes с ручным выделением памяти (правило пяти).
    class User : public Record {
    private:
        std::string login;
        std::string passwordHash;
        std::string fullName;
        std::string phone;
        std::string role; // "Администратор" или "Пользователь"
        char* notes;      // динамически выделяемая C-строка под заметки

    public:
        User();
        User(int userId, const std::string& userLogin, const std::string& pwdHash,
             const std::string& name, const std::string& userPhone,
             const std::string& userRole, const std::string& userNotes);

        // Правило пяти (копирование, перемещение и деструктор) для безопасной работы с char* notes
        User(const User& other);
        User& operator=(const User& other);
        User(User&& other) noexcept;
        User& operator=(User&& other) noexcept;
        ~User() override;

        int getUserId() const { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "User"; }

        const std::string& getLogin() const { return login; }
        void setLogin(const std::string& newLogin) { login = newLogin; }

        const std::string& getPasswordHash() const { return passwordHash; }
        void setPasswordHash(const std::string& newHash) { passwordHash = newHash; }

        const std::string& getFullName() const { return fullName; }
        void setFullName(const std::string& name) { fullName = name; }

        const std::string& getPhone() const { return phone; }
        void setPhone(const std::string& newPhone) { phone = newPhone; }

        const std::string& getRole() const { return role; }
        void setRole(const std::string& newRole);
        bool isAdmin() const { return role == "Администратор" || role == "Admin"; }
        std::string getRoleDisplayName() const { return isAdmin() ? "Администратор" : "Пользователь"; }

        std::string getNotes() const;
        void setNotes(const std::string& newNotes);

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // Финансовый счет/кошелек пользователя (наличные, карта, вклад и т.д.).
    // Поддерживает пополнение и списание как через методы, так и через перегруженные операторы +, -, +=, -=.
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
        Account(int accId, int uId, const std::string& name, const std::string& type,
                double initBalance, const std::string& curr, const std::string& date,
                const std::string& accNotes);

        int getAccountId() const { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Account"; }

        int getUserId() const { return userId; }
        void setUserId(int uId) { userId = uId; }

        const std::string& getAccountName() const { return accountName; }
        void setAccountName(const std::string& name) { accountName = name; }

        const std::string& getAccountType() const { return accountType; }
        void setAccountType(const std::string& type) { accountType = type; }

        double getBalance() const { return balance; }
        void setBalance(double b) { balance = b; }

        const std::string& getCurrency() const { return currency; }
        void setCurrency(const std::string& curr) { currency = curr; }

        const std::string& getCreatedDate() const { return createdDate; }
        void setCreatedDate(const std::string& date) { createdDate = date; }

        const std::string& getNotes() const { return notes; }
        void setNotes(const std::string& n) { notes = n; }

        // Перегруженные операторы для удобного изменения/расчета баланса с проверкой ошибок
        Account operator+(double amount) const;
        Account operator-(double amount) const;
        Account& operator+=(double amount);
        Account& operator-=(double amount);

        void deposit(double amount);
        void withdraw(double amount);

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // Справочная категория доходов или расходов (например, "Продукты", "Зарплата")
    class Category : public Record {
    private:
        std::string categoryName;
        std::string type; // "Доход" или "Расход"
        std::string icon;
        std::string description;

    public:
        Category();
        Category(int catId, const std::string& name, const std::string& catType,
                 const std::string& catIcon, const std::string& desc);

        int getCategoryId() const { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Category"; }

        const std::string& getCategoryName() const { return categoryName; }
        void setCategoryName(const std::string& name) { categoryName = name; }

        const std::string& getType() const { return type; }
        void setType(const std::string& catType);
        bool isExpense() const { return type == "Expense" || type == "Расход"; }
        bool isIncome() const { return type == "Income" || type == "Доход"; }
        std::string getTypeDisplayName() const { return isIncome() ? "Доход" : "Расход"; }

        const std::string& getIcon() const { return icon; }
        void setIcon(const std::string& catIcon) { icon = catIcon; }

        const std::string& getDescription() const { return description; }
        void setDescription(const std::string& desc) { description = desc; }

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // Бюджетный план пользователя на выбранный период дат (в BYN)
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

        int getBudgetId() const { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Budget"; }

        int getUserId() const { return userId; }
        void setUserId(int uId) { userId = uId; }

        const std::string& getStartDate() const { return startDate; }
        void setStartDate(const std::string& start) { startDate = start; }

        const std::string& getEndDate() const { return endDate; }
        void setEndDate(const std::string& end) { endDate = end; }

        double getTotalIncome() const { return totalIncome; }
        void setTotalIncome(double val) { totalIncome = val; }

        double getTotalBudget() const { return totalBudget; }
        void setTotalBudget(double val) { totalBudget = val; }

        const std::string& getStatus() const { return status; }
        void setStatus(const std::string& st) { status = st; }
        bool isActive() const { return status == "Активный"; }

        const std::string& getNotes() const { return notes; }
        void setNotes(const std::string& n) { notes = n; }

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // Лимит трат по конкретной категории внутри определенного бюджета
    class Limit : public Record {
    private:
        int budgetId;
        int categoryId;
        double limitAmount;
        std::string notes;

    public:
        Limit();
        Limit(int lId, int bId, int catId, double amount, const std::string& lNotes);

        int getLimitId() const { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Limit"; }

        int getBudgetId() const { return budgetId; }
        void setBudgetId(int bId) { budgetId = bId; }

        int getCategoryId() const { return categoryId; }
        void setCategoryId(int catId) { categoryId = catId; }

        double getLimitAmount() const { return limitAmount; }
        void setLimitAmount(double amount) { limitAmount = amount; }

        const std::string& getNotes() const { return notes; }
        void setNotes(const std::string& n) { notes = n; }

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // Промежуточный АБСТРАКТНЫЙ класс для всех денежных операций (2-й уровень наследования: Record -> Transaction).
    // Задает общие поля и чисто виртуальные методы apply/rollback для работы со счетом.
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
        Transaction(int txId, int uId, int accId, int catId, double txAmount,
                    const std::string& txDate, const std::string& desc);
        ~Transaction() override;

        int getUserId() const { return userId; }
        void setUserId(int uId) { userId = uId; }

        int getAccountId() const { return accountId; }
        void setAccountId(int accId) { accountId = accId; }

        int getCategoryId() const { return categoryId; }
        void setCategoryId(int catId) { categoryId = catId; }

        double getAmount() const { return amount; }
        void setAmount(double amt) { amount = amt; }

        const std::string& getDate() const { return date; }
        void setDate(const std::string& d) { date = d; }

        const std::string& getDescription() const { return description; }
        void setDescription(const std::string& desc) { description = desc; }

        int getId() const override { return id; }

        // Операции применения к счету и отката при удалении/редактировании (реализуются в Income и Expense)
        virtual void apply(std::shared_ptr<Account> account) = 0;
        virtual void rollback(std::shared_ptr<Account> account) = 0;
        virtual std::string getType() const = 0;
        bool isIncome() const { return getType() == "Доход" || getType() == "Income"; }
        bool isExpense() const { return getType() == "Расход" || getType() == "Expense"; }

        bool operator<(const Transaction& other) const;
    };

    // Конкретная транзакция ДОХОДА (3-й уровень наследования: Record -> Transaction -> Income).
    // Добавляет источник поступления; при применении увеличивает баланс счета.
    class Income : public Transaction {
    private:
        std::string source;

    public:
        Income();
        Income(int incId, int uId, int accId, int catId, double incAmount,
               const std::string& incDate, const std::string& incSource,
               const std::string& desc);

        int getIncomeId() const { return id; }

        const std::string& getSource() const { return source; }
        void setSource(const std::string& s) { source = s; }

        std::string getRecordType() const override { return "Income"; }
        std::string getType() const override { return "Доход"; }

        void apply(std::shared_ptr<Account> account) override;
        void rollback(std::shared_ptr<Account> account) override;

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // Конкретная транзакция РАСХОДА (3-й уровень наследования: Record -> Transaction -> Expense).
    // Добавляет магазин и способ оплаты; при применении списывает деньги со счета.
    class Expense : public Transaction {
    private:
        std::string merchant;
        std::string paymentMethod;

    public:
        Expense();
        Expense(int expId, int uId, int accId, int catId, double expAmount,
                const std::string& expDate, const std::string& expMerchant,
                const std::string& payMethod, const std::string& desc);

        int getExpenseId() const { return id; }

        const std::string& getMerchant() const { return merchant; }
        void setMerchant(const std::string& m) { merchant = m; }

        const std::string& getPaymentMethod() const { return paymentMethod; }
        void setPaymentMethod(const std::string& pm) { paymentMethod = pm; }

        std::string getRecordType() const override { return "Expense"; }
        std::string getType() const override { return "Расход"; }

        void apply(std::shared_ptr<Account> account) override;
        void rollback(std::shared_ptr<Account> account) override;

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

    // Сформированный текстовый аналитический отчет (хранит готовый текст и метаданные периода)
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

        int getReportId() const { return id; }
        int getId() const override { return id; }
        std::string getRecordType() const override { return "Report"; }

        int getUserId() const { return userId; }
        void setUserId(int uId) { userId = uId; }

        int getBudgetId() const { return budgetId; }
        void setBudgetId(int bId) { budgetId = bId; }

        const std::string& getReportType() const { return reportType; }
        void setReportType(const std::string& type) { reportType = type; }

        const std::string& getGeneratedDate() const { return generatedDate; }
        void setGeneratedDate(const std::string& date) { generatedDate = date; }

        const std::string& getPeriodAnalyzed() const { return periodAnalyzed; }
        void setPeriodAnalyzed(const std::string& period) { periodAnalyzed = period; }

        const std::string& getReportData() const { return reportData; }
        void setReportData(const std::string& data) { reportData = data; }

        void serialize(std::ostream& os) const override;
        void deserialize(std::istream& is) override;
    };

}
