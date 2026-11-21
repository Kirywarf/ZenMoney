#include "Models.h"
#include "Common.h"
#include <cstring>
#include <sstream>
#include <utility>

namespace ZenMoneyApp {

    // ========================================================================
    // 1. Record
    // ========================================================================

    // [ТЗ 4.10]: Инициализация статических полей класса
    int Record::nextId = 1;
    int Record::totalRecordsCreated = 0;

    Record::Record() : id(0) {
        totalRecordsCreated++;
    }

    Record::Record(int recordId) : id(recordId) {
        if (recordId >= nextId) {
            nextId = recordId + 1;
        }
        totalRecordsCreated++;
    }

    Record::~Record() {
        // Виртуальный деструктор для полиморфного удаления
    }

    int Record::generateId() {
        return nextId++;
    }

    void Record::updateNextId(int loadedId) {
        if (loadedId >= nextId) {
            nextId = loadedId + 1;
        }
    }

    int Record::getTotalRecordsCreated() noexcept {
        return totalRecordsCreated;
    }

    // [ТЗ 4.8]: Перегрузка операторов сравнения
    bool Record::operator==(const Record& other) const noexcept {
        return this->id == other.id;
    }

    bool Record::operator<(const Record& other) const noexcept {
        return this->id < other.id;
    }

    // [ТЗ 4.5, 4.13]: Дружественные функции для операторов потокового ввода-вывода
    std::ostream& operator<<(std::ostream& os, const Record& record) {
        record.serialize(os);
        return os;
    }

    std::istream& operator>>(std::istream& is, Record& record) {
        record.deserialize(is);
        return is;
    }

    // ========================================================================
    // 2. User
    // ========================================================================

    User::User()
        : Record(), login(""), passwordHash(""), fullName(""), phone(""), role("User"), notes(nullptr) {
        setNotes("");
    }

    User::User(int userId, const std::string& userLogin, const std::string& pwdHash,
               const std::string& name, const std::string& userPhone,
               const std::string& userRole, const std::string& userNotes)
        : Record(userId), login(userLogin), passwordHash(pwdHash), fullName(name),
          phone(userPhone), role(userRole), notes(nullptr) {
        setNotes(userNotes);
    }

    // [ТЗ 4.11]: Конструктор копирования
    User::User(const User& other)
        : Record(other.id), login(other.login), passwordHash(other.passwordHash),
          fullName(other.fullName), phone(other.phone), role(other.role), notes(nullptr) {
        setNotes(other.getNotes());
    }

    // [ТЗ 4.11]: Оператор копирующего присваивания
    User& User::operator=(const User& other) {
        if (this != &other) {
            id = other.id;
            login = other.login;
            passwordHash = other.passwordHash;
            fullName = other.fullName;
            phone = other.phone;
            role = other.role;
            setNotes(other.getNotes());
        }
        return *this;
    }

    // [ТЗ 4.11]: Перемещающий конструктор
    User::User(User&& other) noexcept
        : Record(other.id), login(std::move(other.login)), passwordHash(std::move(other.passwordHash)),
          fullName(std::move(other.fullName)), phone(std::move(other.phone)), role(std::move(other.role)),
          notes(other.notes) {
        other.notes = nullptr;
    }

    // [ТЗ 4.11]: Перемещающий оператор присваивания
    User& User::operator=(User&& other) noexcept {
        if (this != &other) {
            delete[] notes;
            id = other.id;
            login = std::move(other.login);
            passwordHash = std::move(other.passwordHash);
            fullName = std::move(other.fullName);
            phone = std::move(other.phone);
            role = std::move(other.role);
            notes = other.notes;
            other.notes = nullptr;
        }
        return *this;
    }

    // [ТЗ 4.11]: Деструктор
    User::~User() {
        delete[] notes;
        notes = nullptr;
    }

    std::string User::getNotes() const {
        return notes ? std::string(notes) : std::string("");
    }

    void User::setNotes(const std::string& newNotes) {
        delete[] notes;
        size_t len = newNotes.length();
        notes = new char[len + 1];
        std::memcpy(notes, newNotes.c_str(), len + 1);
    }

    void User::serialize(std::ostream& os) const {
        os << id << "|"
           << login << "|"
           << passwordHash << "|"
           << fullName << "|"
           << phone << "|"
           << role << "|"
           << getNotes() << "\n";
    }

    void User::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, userNotes;

        std::getline(ss, idStr, '|');
        std::getline(ss, login, '|');
        std::getline(ss, passwordHash, '|');
        std::getline(ss, fullName, '|');
        std::getline(ss, phone, '|');
        std::getline(ss, role, '|');
        std::getline(ss, userNotes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        setNotes(userNotes);
    }

    // ========================================================================
    // 3. Account
    // ========================================================================

    Account::Account()
        : Record(), userId(0), accountName(""), accountType("Наличные"),
          balance(0.0), currency("BYN"), createdDate(""), notes("") {}

    Account::Account(int accId, int uId, const std::string& name, const std::string& type,
                     double initBalance, const std::string& curr, const std::string& date,
                     const std::string& accNotes)
        : Record(accId), userId(uId), accountName(name), accountType(type),
          balance(initBalance), currency(curr), createdDate(date), notes(accNotes) {}

    // [ТЗ 4.8]: Перегрузка операторов
    Account Account::operator+(double amount) const {
        Account result = *this;
        result.balance += amount;
        return result;
    }

    Account Account::operator-(double amount) const {
        if (amount > balance) {
            throw InsufficientFundsException(balance, amount);
        }
        Account result = *this;
        result.balance -= amount;
        return result;
    }

    Account& Account::operator+=(double amount) {
        this->balance += amount;
        return *this;
    }

    Account& Account::operator-=(double amount) {
        if (amount > this->balance) {
            throw InsufficientFundsException(this->balance, amount);
        }
        this->balance -= amount;
        return *this;
    }

    void Account::deposit(double amount) {
        *this += amount;
    }

    void Account::withdraw(double amount) {
        *this -= amount;
    }

    void Account::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << accountName << "|"
           << accountType << "|"
           << balance << "|"
           << currency << "|"
           << createdDate << "|"
           << notes << "\n";
    }

    void Account::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, balStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, accountName, '|');
        std::getline(ss, accountType, '|');
        std::getline(ss, balStr, '|');
        std::getline(ss, currency, '|');
        std::getline(ss, createdDate, '|');
        std::getline(ss, notes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) {
            userId = std::stoi(uIdStr);
        }
        if (!balStr.empty()) {
            balance = std::stod(balStr);
        }
    }

    // ========================================================================
    // 4. Category
    // ========================================================================

    Category::Category()
        : Record(), categoryName(""), type("Expense"), icon("🏷️"), description("") {}

    Category::Category(int catId, const std::string& name, const std::string& catType,
                       const std::string& catIcon, const std::string& desc)
        : Record(catId), categoryName(name), type(catType), icon(catIcon), description(desc) {}

    void Category::serialize(std::ostream& os) const {
        os << id << "|"
           << categoryName << "|"
           << type << "|"
           << icon << "|"
           << description << "\n";
    }

    void Category::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, categoryName, '|');
        std::getline(ss, type, '|');
        std::getline(ss, icon, '|');
        std::getline(ss, description);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
    }

    // ========================================================================
    // 5. Budget
    // ========================================================================

    Budget::Budget()
        : Record(), userId(0), startDate(""), endDate(""),
          totalIncome(0.0), totalBudget(0.0), status("Активный"), notes("") {}

    Budget::Budget(int bId, int uId, const std::string& start, const std::string& end,
                   double incomePlan, double budgetPlan, const std::string& bStatus,
                   const std::string& bNotes)
        : Record(bId), userId(uId), startDate(start), endDate(end),
          totalIncome(incomePlan), totalBudget(budgetPlan), status(bStatus), notes(bNotes) {}

    void Budget::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << startDate << "|"
           << endDate << "|"
           << totalIncome << "|"
           << totalBudget << "|"
           << status << "|"
           << notes << "\n";
    }

    void Budget::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, incStr, budStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, startDate, '|');
        std::getline(ss, endDate, '|');
        std::getline(ss, incStr, '|');
        std::getline(ss, budStr, '|');
        std::getline(ss, status, '|');
        std::getline(ss, notes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) {
            userId = std::stoi(uIdStr);
        }
        if (!incStr.empty()) {
            totalIncome = std::stod(incStr);
        }
        if (!budStr.empty()) {
            totalBudget = std::stod(budStr);
        }
    }

    // ========================================================================
    // 6. Limit
    // ========================================================================

    Limit::Limit()
        : Record(), budgetId(0), categoryId(0), limitAmount(0.0), notes("") {}

    Limit::Limit(int lId, int bId, int catId, double amount, const std::string& lNotes)
        : Record(lId), budgetId(bId), categoryId(catId), limitAmount(amount), notes(lNotes) {}

    void Limit::serialize(std::ostream& os) const {
        os << id << "|"
           << budgetId << "|"
           << categoryId << "|"
           << limitAmount << "|"
           << notes << "\n";
    }

    void Limit::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, bIdStr, catIdStr, amtStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, bIdStr, '|');
        std::getline(ss, catIdStr, '|');
        std::getline(ss, amtStr, '|');
        std::getline(ss, notes);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!bIdStr.empty()) {
            budgetId = std::stoi(bIdStr);
        }
        if (!catIdStr.empty()) {
            categoryId = std::stoi(catIdStr);
        }
        if (!amtStr.empty()) {
            limitAmount = std::stod(amtStr);
        }
    }

    // ========================================================================
    // 7. Transaction
    // ========================================================================

    Transaction::Transaction()
        : Record(), userId(0), accountId(0), categoryId(0), amount(0.0),
          date(""), description("") {}

    Transaction::Transaction(int txId, int uId, int accId, int catId, double txAmount,
                             const std::string& txDate, const std::string& desc)
        : Record(txId), userId(uId), accountId(accId), categoryId(catId),
          amount(txAmount), date(txDate), description(desc) {}

    Transaction::~Transaction() {}

    // [ТЗ 4.8]: Сравнение транзакций (по дате или сумме)
    bool Transaction::operator<(const Transaction& other) const noexcept {
        if (this->date != other.date) {
            return InputValidator::isDateLess(this->date, other.date);
        }
        return this->amount < other.amount;
    }

    // ========================================================================
    // 8. Income
    // ========================================================================

    Income::Income()
        : Transaction(), source("") {}

    Income::Income(int incId, int uId, int accId, int catId, double incAmount,
                   const std::string& incDate, const std::string& incSource,
                   const std::string& desc)
        : Transaction(incId, uId, accId, catId, incAmount, incDate, desc), source(incSource) {}

    void Income::apply(std::shared_ptr<Account> account) {
        if (account) {
            *account += amount;
        }
    }

    void Income::rollback(std::shared_ptr<Account> account) {
        if (account) {
            *account -= amount;
        }
    }

    void Income::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << accountId << "|"
           << categoryId << "|"
           << amount << "|"
           << date << "|"
           << source << "|"
           << description << "\n";
    }

    void Income::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, accIdStr, catIdStr, amtStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, accIdStr, '|');
        std::getline(ss, catIdStr, '|');
        std::getline(ss, amtStr, '|');
        std::getline(ss, date, '|');
        std::getline(ss, source, '|');
        std::getline(ss, description);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) userId = std::stoi(uIdStr);
        if (!accIdStr.empty()) accountId = std::stoi(accIdStr);
        if (!catIdStr.empty()) categoryId = std::stoi(catIdStr);
        if (!amtStr.empty()) amount = std::stod(amtStr);
    }

    // ========================================================================
    // 9. Expense
    // ========================================================================

    Expense::Expense()
        : Transaction(), merchant(""), paymentMethod("Карта") {}

    Expense::Expense(int expId, int uId, int accId, int catId, double expAmount,
                     const std::string& expDate, const std::string& expMerchant,
                     const std::string& payMethod, const std::string& desc)
        : Transaction(expId, uId, accId, catId, expAmount, expDate, desc),
          merchant(expMerchant), paymentMethod(payMethod) {}

    void Expense::apply(std::shared_ptr<Account> account) {
        if (account) {
            *account -= amount;
        }
    }

    void Expense::rollback(std::shared_ptr<Account> account) {
        if (account) {
            *account += amount;
        }
    }

    void Expense::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << accountId << "|"
           << categoryId << "|"
           << amount << "|"
           << date << "|"
           << merchant << "|"
           << paymentMethod << "|"
           << description << "\n";
    }

    void Expense::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, accIdStr, catIdStr, amtStr;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, accIdStr, '|');
        std::getline(ss, catIdStr, '|');
        std::getline(ss, amtStr, '|');
        std::getline(ss, date, '|');
        std::getline(ss, merchant, '|');
        std::getline(ss, paymentMethod, '|');
        std::getline(ss, description);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) userId = std::stoi(uIdStr);
        if (!accIdStr.empty()) accountId = std::stoi(accIdStr);
        if (!catIdStr.empty()) categoryId = std::stoi(catIdStr);
        if (!amtStr.empty()) amount = std::stod(amtStr);
    }

    // ========================================================================
    // 10. Report
    // ========================================================================

    Report::Report()
        : Record(), userId(0), budgetId(0), reportType("сводный баланс"),
          generatedDate(""), periodAnalyzed(""), reportData("") {}

    Report::Report(int rId, int uId, int bId, const std::string& type,
                   const std::string& genDate, const std::string& period,
                   const std::string& data)
        : Record(rId), userId(uId), budgetId(bId), reportType(type),
          generatedDate(genDate), periodAnalyzed(period), reportData(data) {}

    static std::string escapeReportText(const std::string& raw) {
        std::string escaped;
        escaped.reserve(raw.size());
        for (char c : raw) {
            if (c == '\\') {
                escaped += "\\\\";
            } else if (c == '\n') {
                escaped += "\\n";
            } else if (c == '\r') {
                escaped += "\\r";
            } else {
                escaped += c;
            }
        }
        return escaped;
    }

    static std::string unescapeReportText(const std::string& escaped) {
        std::string raw;
        raw.reserve(escaped.size());
        for (size_t i = 0; i < escaped.size(); ++i) {
            if (escaped[i] == '\\' && i + 1 < escaped.size()) {
                char next = escaped[i + 1];
                if (next == 'n') {
                    raw += '\n';
                    ++i;
                } else if (next == 'r') {
                    raw += '\r';
                    ++i;
                } else if (next == '\\') {
                    raw += '\\';
                    ++i;
                } else {
                    raw += escaped[i];
                }
            } else {
                raw += escaped[i];
            }
        }
        return raw;
    }

    void Report::serialize(std::ostream& os) const {
        os << id << "|"
           << userId << "|"
           << budgetId << "|"
           << reportType << "|"
           << generatedDate << "|"
           << periodAnalyzed << "|"
           << escapeReportText(reportData) << "\n";
    }

    void Report::deserialize(std::istream& is) {
        std::string line;
        if (!std::getline(is, line) || line.empty()) return;

        std::stringstream ss(line);
        std::string idStr, uIdStr, bIdStr, escapedData;

        std::getline(ss, idStr, '|');
        std::getline(ss, uIdStr, '|');
        std::getline(ss, bIdStr, '|');
        std::getline(ss, reportType, '|');
        std::getline(ss, generatedDate, '|');
        std::getline(ss, periodAnalyzed, '|');
        std::getline(ss, escapedData);

        reportData = unescapeReportText(escapedData);

        if (!idStr.empty()) {
            id = std::stoi(idStr);
            Record::updateNextId(id);
        }
        if (!uIdStr.empty()) userId = std::stoi(uIdStr);
        if (!bIdStr.empty()) budgetId = std::stoi(bIdStr);
    }

} // namespace ZenMoneyApp
